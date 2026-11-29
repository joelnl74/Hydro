#pragma once
#include <glm/glm.hpp>

#include "Hydro/Renderer/RenderFeatures.h"

#include <cstdint>

namespace Hydro
{
	enum class LightFalloffStyle : uint8_t
	{
		Smooth = 0, // a continuous fade
		Banded      // RendererSettings::LightBands visible steps: the retro, pixel-art look
	};

	struct RendererSettings
	{
		glm::vec4 ClearColor = { 0.0f, 0.0f, 0.0f, 1.0f };

		// Off: mailbox if available, else immediate. Recreates the swapchain.
		bool VSync = true;

		// Needs fillModeNonSolid; ignored with a warning otherwise.
		bool Wireframe = false;

		// Off: lights are ignored. Views without lights are never changed.
		bool Lighting = true;
		// LightBands is clamped to 2..32.
		LightFalloffStyle LightFalloff = LightFalloffStyle::Smooth;
		uint32_t LightBands = 8;
		// Needs Lighting.
		bool Shadows = true;

		// Texels, clamped to 512..4096. Hard edges suit pixel art.
		uint32_t SunShadowMapSize = 2048;
		bool SoftSunShadows = true;

		// Changing them rebuilds the views' render graphs. Missing from an older .hyproj: the 2D preset.
		RenderFeatureSettings Features;

		// Rebuild shaders when their source files change (checked a few times per second).
#ifdef HY_DIST
		bool ShaderHotReload = false;
#else
		bool ShaderHotReload = true;
#endif
	};

	// Optional features are true only when enabled.
	struct RendererCapabilities
	{
		const char* GPUName = "";
		uint32_t VulkanVersionMajor = 0;
		uint32_t VulkanVersionMinor = 0;
		uint32_t VulkanVersionPatch = 0;
		uint32_t FramesInFlight = 0;

		// Required (Vulkan 1.3 core), always true once the renderer runs.
		bool DynamicRendering = false;
		bool Synchronization2 = false;

		// Optional, enabled when the GPU has them.
		bool Wireframe = false;          // fillModeNonSolid
		bool WideLines = false;          // line widths other than 1
		bool IndependentBlend = false;   // a blend state per colour attachment (the entity-ID attachment needs it)
		bool SamplerAnisotropy = false;

		// Supported but not enabled yet (bindless textures, later).
		bool DescriptorIndexing = false;

		uint32_t MaxPushConstantsSize = 0;        // bytes; Vulkan guarantees 128
		uint32_t MaxSampledImagesPerStage = 0;    // maxPerStageDescriptorSampledImages
		float MaxSamplerAnisotropy = 1.0f;
		bool DepthFormat32F = false;              // DEPTH32F usable as a depth attachment
		bool DepthFormat24Stencil8 = false;       // DEPTH24STENCIL8 usable as a depth attachment
	};
}
