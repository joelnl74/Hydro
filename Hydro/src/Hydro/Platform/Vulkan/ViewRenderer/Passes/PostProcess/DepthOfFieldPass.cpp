#include "hypch.h"
#include "DepthOfFieldPass.h"

#include "Hydro/Platform/Vulkan/ViewRenderer/ViewPipelineCache.h"
#include "Hydro/Platform/Vulkan/ViewRenderer/ViewRenderer.h"
#include "Hydro/Platform/Vulkan/VulkanDescriptors.h"
#include "Hydro/Platform/Vulkan/VulkanPipeline.h"
#include "Hydro/Platform/Vulkan/VulkanRenderTarget.h"
#include "Hydro/Platform/Vulkan/VulkanRenderViewData.h"
#include "Hydro/Platform/Vulkan/VulkanUtils.h"
#include "Hydro/Renderer/Renderer.h"

namespace Hydro
{
	// Must match MaxSamples in dof_blur.frag.
	static constexpr uint32_t DepthOfFieldMaxSamples = 128;

	// The view's depth is read through it: a depth format need not support linear filtering.
	static VkSampler s_NearestSampler = VK_NULL_HANDLE;

	void DepthOfFieldPass::Init()
	{
		VkSamplerCreateInfo samplerInfo{};
		samplerInfo.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
		samplerInfo.magFilter = VK_FILTER_NEAREST;
		samplerInfo.minFilter = VK_FILTER_NEAREST;
		samplerInfo.mipmapMode = VK_SAMPLER_MIPMAP_MODE_NEAREST;
		samplerInfo.addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
		samplerInfo.addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
		samplerInfo.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
		samplerInfo.maxLod = 0.0f;
		VK_CHECK_RESULT(vkCreateSampler(Renderer::GetVulkanDevice().GetDevice(), &samplerInfo, nullptr, &s_NearestSampler));
	}

	void DepthOfFieldPass::Shutdown()
	{
		VkDevice device = Renderer::GetVulkanDevice().GetDevice();
		Renderer::SubmitResourceFree([device, sampler = s_NearestSampler]()
		{
			vkDestroySampler(device, sampler, nullptr);
		});
		s_NearestSampler = VK_NULL_HANDLE;
	}

	void DepthOfFieldPass::Release(RenderViewData& view)
	{
		view.DofCoc.reset();
		view.DofHalf.reset();
		view.DofBlur.reset();
	}

	static VkDescriptorImageInfo GetSampledImage(const VulkanImage& image)
	{
		const VulkanImageInfo& info = image.GetVulkanImageInfo();
		return { info.Sampler, info.ImageView, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL };
	}

	static void PrepareTarget(Scope<VulkanRenderTarget>& target, uint32_t width, uint32_t height, ImageFormat format,
		const std::string& debugName)
	{
		if (target != nullptr && target->GetWidth() == width && target->GetHeight() == height)
		{
			return;
		}
		RenderTargetSpecification specification;
		specification.Width = width;
		specification.Height = height;
		specification.ColorFormats = { format };
		specification.DebugName = debugName;
		target = CreateScope<VulkanRenderTarget>(specification);
	}

	// Leaves `target` readable. False when it couldn't be recorded (no pipeline after a failed hot reload).
	static bool RecordStep(VkCommandBuffer commandBuffer, uint32_t frame, ViewPipelineKind kind, const VkDescriptorImageInfo (&sources)[2],
		VulkanRenderTarget& target, const DepthOfFieldPushConstants& constants)
	{
		VulkanPipeline* pipeline = ViewPipelineCache::Get(kind, target, false);
		VkDescriptorSet set = VulkanDescriptorAllocator::AllocateFrame(ViewPipelineCache::GetDepthOfFieldLayout());
		if (pipeline == nullptr || set == VK_NULL_HANDLE)
		{
			return false;
		}

		VkWriteDescriptorSet writes[2]{};
		for (uint32_t i = 0; i < 2; i++)
		{
			writes[i].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
			writes[i].dstSet = set;
			writes[i].dstBinding = i;
			writes[i].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
			writes[i].descriptorCount = 1;
			writes[i].pImageInfo = &sources[i];
		}
		vkUpdateDescriptorSets(Renderer::GetVulkanDevice().GetDevice(), 2, writes, 0, nullptr);

		RenderTargetBeginInfo begin = RenderTargetBeginInfo::Clear(glm::vec4(0.0f));
		// Every pixel is drawn
		begin.ColorLoad = AttachmentLoadOp::DontCare;
		target.Begin(commandBuffer, frame, begin);
		pipeline->Bind(commandBuffer, target.GetExtent());
		pipeline->BindDescriptorSet(commandBuffer, 0, set);
		pipeline->PushConstants(commandBuffer, &constants, (uint32_t)sizeof(constants));
		vkCmdDraw(commandBuffer, 3, 1, 0, 0);
		target.End(commandBuffer, frame);
		ViewRenderer::GetFrameStats().DrawCalls++;
		return true;
	}

	void DepthOfFieldPass::Validate(const RenderGraphContext& context, std::vector<RenderValidationMessage>& out) const
	{
		if (m_HDR == false)
		{
			AddMessage(out, RenderValidationSeverity::Error, "depth of field needs HDR");
		}
		else if (context.Settings.Depth != DepthMode::Shared)
		{
			AddMessage(out, RenderValidationSeverity::Error, "depth of field needs Depth = Shared");
		}
	}

	void DepthOfFieldPass::Setup(RenderGraphBuilder& builder)
	{
		// The scene pass's End leaves the depth readable.
		builder.RequireSampledDepth();
		builder.ImportResource("HDRColor");
		builder.ImportResource("Depth");
		AddRecordedPass(builder, PassName, RenderStage::PostProcess, { "HDRColor", "Depth" }, { "DepthOfFieldTexture" });
	}

	void DepthOfFieldPass::Record(RenderPassContext& context)
	{
		RenderViewData& view = context.View;
		view.DofDrawn = false;
		const ScenePostProcess& settings = view.PostProcess;
		const VulkanImage* depth = view.Target->GetDepthImage(context.Frame);
		if (view.SceneColor == nullptr || depth == nullptr || view.Target->GetSpecification().SampledDepth == false
			|| settings.DepthOfField == false)
		{
			Release(view);
			return;
		}
		if (view.HasFocus == false)
		{
			// Nothing to measure from this frame (no camera): drawn sharp
			return;
		}

		// Under a pixel: nothing to blur.
		const uint32_t width = view.SceneColor->GetWidth();
		const uint32_t height = view.SceneColor->GetHeight();
		const float maxRadius = std::clamp(settings.DofMaxRadius, 0.0f, 5.0f) * 0.01f * (float)height;
		if (maxRadius < 1.0f || width < 4 || height < 4)
		{
			Release(view);
			return;
		}
		const uint32_t halfWidth = std::max(width >> 1, 1u);
		const uint32_t halfHeight = std::max(height >> 1, 1u);
		PrepareTarget(view.DofCoc, width, height, ImageFormat::R16F, view.DebugName + " depth of field CoC");
		PrepareTarget(view.DofHalf, halfWidth, halfHeight, SceneColorFormat, view.DebugName + " depth of field half");
		PrepareTarget(view.DofBlur, halfWidth, halfHeight, SceneColorFormat, view.DebugName + " depth of field blur");

		DepthOfFieldPushConstants constants;
		constants.InverseViewProjection = glm::inverse(view.ViewProjection);
		constants.Focus = glm::vec4(view.FocusForward, glm::dot(view.FocusPoint, view.FocusForward));
		constants.Band = glm::vec4(std::max(settings.DofNearStart, 0.0f), std::max(settings.DofFarStart, 0.0f),
			1.0f / std::max(settings.DofRange, 0.01f), maxRadius);

		// As for bloom: stops at the first step that fails; the tonemap mixes the blur in only when every step ran.
		VkCommandBuffer commandBuffer = context.CommandBuffer;
		const uint32_t frame = context.Frame;

		// Binding 1 repeats the depth, unread.
		const VkDescriptorImageInfo depthInfo{ s_NearestSampler, depth->GetVulkanImageInfo().ImageView,
			VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL };
		const VkDescriptorImageInfo cocSources[2] = { depthInfo, depthInfo };
		constants.Texel = glm::vec4(1.0f / (float)width, 1.0f / (float)height, maxRadius, 0.0f);
		if (RecordStep(commandBuffer, frame, ViewPipelineKind::DofCoc, cocSources, *view.DofCoc, constants) == false)
		{
			return;
		}

		const VkDescriptorImageInfo prepareSources[2] = { GetSampledImage(view.SceneColor->GetImage(frame)),
			GetSampledImage(view.DofCoc->GetImage(frame)) };
		if (RecordStep(commandBuffer, frame, ViewPipelineKind::DofPrepare, prepareSources, *view.DofHalf, constants) == false)
		{
			return;
		}

		// The spiral takes about radius^2 / (2 step) samples: the step grows with the radius to stay under the maximum.
		const float halfRadius = maxRadius * 0.5f;
		const float step = std::max(0.5f, halfRadius * halfRadius / (2.0f * 0.9f * (float)DepthOfFieldMaxSamples));
		constants.Texel = glm::vec4(1.0f / (float)halfWidth, 1.0f / (float)halfHeight, halfRadius, step);
		const VkDescriptorImageInfo half = GetSampledImage(view.DofHalf->GetImage(frame));
		const VkDescriptorImageInfo blurSources[2] = { half, half };
		if (RecordStep(commandBuffer, frame, ViewPipelineKind::DofBlur, blurSources, *view.DofBlur, constants) == false)
		{
			return;
		}

		view.DofDrawn = true;
		Statistics& stats = ViewRenderer::GetFrameStats();
		stats.DepthOfFieldViewCount++;
		stats.DepthOfFieldWidth = halfWidth;
		stats.DepthOfFieldHeight = halfHeight;
	}
}
