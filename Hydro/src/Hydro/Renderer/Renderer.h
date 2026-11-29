#pragma once
#include "Hydro/Platform/Vulkan/VulkanRendererContext.h"
#include "Hydro/Platform/Vulkan/VulkanSwapChain.h"
#include "Hydro/Platform/Vulkan/VulkanFrameContext.h"

#include "Hydro/Core/Window.h"
#include "Hydro/Renderer/RendererSettings.h"

#include <deque>
#include <functional>

namespace Hydro
{
	class Renderer
	{
	public:
		using PresentPassCallback = std::function<void(VkCommandBuffer)>;
		using ResourceFreeFunction = std::function<void()>;

		static void Init(Window& window);
		static void Shutdown();

		static void RenderFrame();
		static void OnWindowResize(uint32_t width, uint32_t height);
		static void WaitIdle();

		// Runs once the GPU has finished every frame that may use what it frees. Capture only handles, never the object being destroyed.
		static void SubmitResourceFree(ResourceFreeFunction freeFunction);

		// May be called before Init; after it, changes apply from the next frame.
		static const RendererSettings& GetSettings() { return s_Settings; }
		static void SetSettings(const RendererSettings& settings);

		static const RendererCapabilities& GetCapabilities() { return s_Instance->m_Capabilities; }

		// Called inside the swapchain render pass every frame (the ImGui layer draws the UI here).
		static void SetPresentPassCallback(PresentPassCallback callback) { s_Instance->m_PresentPassCallback = std::move(callback); }

		// Use it to pick per-frame buffers and descriptor sets.
		static uint32_t GetRenderFrame() { return s_Instance->m_Frames.GetFrameIndex(); }
		static VkCommandBuffer GetCurrentCommandBuffer() { return s_Instance->m_Frames.GetCommandBuffer(); }

		// Valid between Init and Shutdown.
		static VulkanDevice& GetVulkanDevice() { return s_Instance->m_RendererContext->GetVulkanDevice(); }
		static VulkanRendererContext& GetRendererContext() { return *s_Instance->m_RendererContext; }
		static VulkanSwapChain& GetVulkanSwapChain() { return *s_Instance->m_SwapChain; }

	private:
		bool BeginFrame(uint32_t& outImageIndex);
		void EndFrame(uint32_t imageIndex);
		bool RecreateSwapChain();

		// `all`: only when the device is idle.
		void FlushResourceFrees(bool all);

	private:
		struct PendingResourceFree
		{
			// The last frame that may use the resource
			uint64_t Frame = 0;
			ResourceFreeFunction Free;
		};

	private:
		static Renderer* s_Instance;
		static RendererSettings s_Settings;

		Scope<VulkanRendererContext> m_RendererContext;
		Scope<VulkanSwapChain> m_SwapChain;
		VulkanFrameContext m_Frames;

		uint64_t m_FrameNumber = 0;
		// In submission order, so sorted by Frame
		std::deque<PendingResourceFree> m_ResourceFreeQueue;

		PresentPassCallback m_PresentPassCallback;
		RendererCapabilities m_Capabilities;
		char m_GPUName[256] = {};

		uint32_t m_Width = 0;
		uint32_t m_Height = 0;
		bool m_SwapChainDirty = false;
	};
}
