#pragma once
#include "Hydro/Core/Base.h"
#include "Hydro/Platform/Vulkan/VulkanBuffer.h"
#include "Hydro/Platform/Vulkan/VulkanVertexLayout.h"
#include "Hydro/Renderer/RenderFeatures.h"
#include "Hydro/Renderer/Texture2D.h"

#include <glm/glm.hpp>
#include <vulkan/vulkan.h>

#include <cstdint>
#include <vector>

namespace Hydro
{
	class VulkanDescriptorBuilder;
	struct QuadDraw;
	struct RenderViewData;

	class QuadBatcher
	{
	public:
		// Per batch (one vertex buffer each); more batches are made when a frame needs them.
		static constexpr uint32_t MaxQuads = 20000;
		static constexpr uint32_t MaxVertices = MaxQuads * 4;
		static constexpr uint32_t MaxIndices = MaxQuads * 6;

		static void Init();
		static void Shutdown();

		static void AddView(RenderViewData& view);
		static void Reset(RenderViewData& view);
		static void StartDraw(RenderViewData& view);
		static std::vector<QuadDraw>& GetCurrentDraws(RenderViewData& view);
		// Corners counter-clockwise from the bottom-left. `shadowCorners`: each corner's sun shadow lookup (null: itself).
		static void Submit(RenderViewData& view, const glm::vec3 (&corners)[4], const Ref<Texture2D>& texture,
			const TextureRect& textureRect,
			const glm::vec4& color, const glm::vec3 (*shadowCorners)[4] = nullptr);

		// Before the view's passes: a descriptor set can't change once bound.
		static void Upload(RenderViewData& view, uint32_t frame);
		static void Record(VkCommandBuffer commandBuffer, RenderViewData& view, uint32_t frame, const std::vector<QuadDraw>& draws,
			SpriteDrawMode mode, bool overlay, bool debugLines = false);
		static void BindIndexBuffer(VkCommandBuffer commandBuffer);

		static Scope<VulkanDescriptorBuilder> BuildDescriptorSet(const PerFrameBuffers& uniformBuffers,
			const PerFrameBuffers& lightingBuffers,
			const PerFrameBuffers& lightBuffers);
		static VertexBufferLayout GetVertexLayout();
		static const Ref<Texture2D>& GetWhiteTexture();
	};
}
