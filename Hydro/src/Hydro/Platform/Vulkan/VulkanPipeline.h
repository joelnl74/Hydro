#pragma once
#include <vulkan/vulkan.h>
#include "VulkanVertexLayout.h"
#include "VulkanShader.h"
#include "VulkanDescriptorBuilder.h"
#include "Hydro/Renderer/Image.h"

#include <vector>

namespace Hydro
{
	enum class PrimitiveTopology
	{
		None = 0,
		Points,
		Lines,
		Triangles,
	};

	enum class BlendMode
	{
		// opaque: source overwrites the target
		None = 0,
		// Src * a + dst * (1 - a): sprites
		Alpha,
		// Src * a + dst: glows and particles
		Additive,
		// Dst * src * 2 (0.5 keeps the target): applying a light buffer
		Multiply2x,
		// Dst * (1 - a), colour ignored: shadows
		Darken,
	};

	struct PipelineSpecification
	{
		// Not owned; only read at creation, so the shader may be destroyed or replaced afterwards.
		VulkanShader* Shader = nullptr;
		// In set-index order; empty = none. Not owned: they must outlive the pipeline when BindDescriptorSets is used.
		std::vector<VulkanDescriptorBuilder*> DescriptorSets;
		// Used when DescriptorSets is empty: set layouts in set-index order, for sets that come from elsewhere.
		std::vector<VkDescriptorSetLayout> DescriptorSetLayouts;

		VertexBufferLayout Layout;
		// Must match the target exactly, colour in attachment order. Empty with a DepthFormat: a depth-only pipeline.
		std::vector<ImageFormat> ColorFormats = { ImageFormat::SRGB };
		ImageFormat DepthFormat = ImageFormat::None;
		// 0 = none. Keep it within 128 (the guaranteed minimum).
		uint32_t PushConstantSize = 0;
		PrimitiveTopology Topology = PrimitiveTopology::Triangles;
		bool BackfaceCulling = true;
		bool DepthTest = true;
		bool DepthWrite = true;
		// Both 0 = off. Negative = towards the camera.
		float DepthBiasConstant = 0.0f;
		float DepthBiasSlope = 0.0f;
		bool Wireframe = false;
		// Other values need the wideLines feature
		float LineWidth = 1.0f;
		BlendMode Blend = BlendMode::None;
		// False: integer attachments (the entity ID) aren't written, so draws without an ID keep what earlier draws wrote.
		bool WriteIntegerAttachments = true;
	};

	class VulkanPipeline
	{
	public:
		explicit VulkanPipeline(const PipelineSpecification& spec);
		~VulkanPipeline();

		VulkanPipeline(const VulkanPipeline&) = delete;
		VulkanPipeline& operator=(const VulkanPipeline&) = delete;

		// Also sets the viewport and scissor to `extent`.
		void Bind(VkCommandBuffer commandBuffer, VkExtent2D extent);
		void BindDescriptorSets(VkCommandBuffer commandBuffer);
		// Its layout must match the specification's.
		void BindDescriptorSet(VkCommandBuffer commandBuffer, uint32_t setIndex, VulkanDescriptorBuilder& descriptorSet);
		// `set`'s layout must be the one this pipeline was built with for that index.
		void BindDescriptorSet(VkCommandBuffer commandBuffer, uint32_t setIndex, VkDescriptorSet set);
		// From offset 0, at most PipelineSpecification::PushConstantSize bytes.
		void PushConstants(VkCommandBuffer commandBuffer, const void* data, uint32_t size);

		VkPipelineLayout GetPipeLineLayout() { return m_PipelineLayout; }
		VkPipeline GetPipeLine() { return m_GraphicsPipeline;  }
		// Shader is null here; set it again before building a pipeline from a copy.
		const PipelineSpecification& GetSpecification() const { return m_PipelineSpecification; }

	private:
		VkPipelineLayout m_PipelineLayout = VK_NULL_HANDLE;
		VkPipeline m_GraphicsPipeline = VK_NULL_HANDLE;
		PipelineSpecification m_PipelineSpecification;
	};
}


