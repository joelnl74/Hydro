#pragma once
#include <vulkan/vulkan.h>
#include <vk_mem_alloc.h>

#include "VulkanFrameContext.h"

#include <array>
#include <cstdint>
#include <vector>

namespace Hydro
{
	class VulkanImage;

	// Rows top to bottom, tightly packed.
	struct ImageReadbackResult
	{
		uint32_t Width = 0;
		uint32_t Height = 0;
		VkFormat Format = VK_FORMAT_UNDEFINED;
		uint32_t BytesPerPixel = 0;
		std::vector<uint8_t> Pixels;
	};

	// Without waiting: Record adds the copy to a frame, TakeResult hands the pixels over MAX_FRAMES_IN_FLIGHT frames later.
	class VulkanImageReadback
	{
	public:
		VulkanImageReadback() = default;
		~VulkanImageReadback();

		VulkanImageReadback(const VulkanImageReadback&) = delete;
		VulkanImageReadback& operator=(const VulkanImageReadback&) = delete;

		// `layout` is the image's current layout and is restored. Size 0 = the whole image. False when the slot is still full.
		bool Record(VkCommandBuffer commandBuffer, const VulkanImage& image, VkImageLayout layout, uint32_t frame,
			uint32_t x = 0, uint32_t y = 0, uint32_t width = 0, uint32_t height = 0);

		// Only after `frame`'s fence has signalled.
		bool TakeResult(uint32_t frame, ImageReadbackResult& out);

		bool IsPending(uint32_t frame) const { return m_Slots[frame].Pending; }
		bool IsAnyPending() const;

		// 0 for formats this can't read back.
		static uint32_t GetBytesPerPixel(VkFormat format);

	private:
		struct Slot
		{
			VkBuffer Buffer = VK_NULL_HANDLE;
			VmaAllocation Allocation = nullptr;
			VkDeviceSize Capacity = 0;
			uint32_t Width = 0;
			uint32_t Height = 0;
			VkFormat Format = VK_FORMAT_UNDEFINED;
			uint32_t BytesPerPixel = 0;
			bool Pending = false;
		};

		std::array<Slot, MAX_FRAMES_IN_FLIGHT> m_Slots;
	};
}
