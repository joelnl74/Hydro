#pragma once
#include "Hydro/Core/Base.h"

#include <vulkan/vulkan.h>

#include <cstdint>
#include <string>

namespace Hydro
{
	class VulkanDescriptorBuilder;
	class VulkanPipeline;
	class VulkanRenderTarget;

	enum class ViewPipelineKind : uint8_t
	{
		Sprite = 0,     // translucent quads: depth test (no write) when there is depth
		Decal,          // ground decals: like Sprite, with a small depth bias towards the camera
		Cutout,         // cut-out quads: depth test and write, alpha < 0.5 discarded, no blending
		FadedCutout,    // cut-out quads being faded: like Cutout, screen-door faded by the quad's alpha
		Overlay,        // overlay quads (editor outlines, HUD sprites): no depth test
		Composite,
		DebugLines,     // editor lines in the scene: depth test, no depth write, never IDs
		ShadowCaster,   // sun shadow casters: depth only, alpha tested, into a view's shadow map
		Tonemap,
		BloomPrefilter,
		BloomDown,
		BloomUp,
		DofCoc,
		DofPrepare,
		DofBlur,
		Additive        // additive quads: depth test (no write) when there is depth, colour added, unlit
	};

	static constexpr const char* SpriteShaderName = "Sprite";
	static constexpr const char* SpriteLitShaderName = "SpriteLit";
	static constexpr const char* SpriteCutoutShaderName = "SpriteCutout";
	static constexpr const char* SpriteCutoutLitShaderName = "SpriteCutoutLit";
	static constexpr const char* SpriteFadeShaderName = "SpriteFade";
	static constexpr const char* SpriteFadeLitShaderName = "SpriteFadeLit";
	static constexpr const char* SpriteShadowCasterShaderName = "SpriteShadowCaster";
	static constexpr const char* LightShaderName = "Light";
	static constexpr const char* ShadowShaderName = "Shadow";
	static constexpr const char* CompositeShaderName = "Composite";
	static constexpr const char* TonemapShaderName = "Tonemap";
	static constexpr const char* BloomPrefilterShaderName = "BloomPrefilter";
	static constexpr const char* BloomDownShaderName = "BloomDown";
	static constexpr const char* BloomUpShaderName = "BloomUp";
	static constexpr const char* DofCocShaderName = "DofCoc";
	static constexpr const char* DofPrepareShaderName = "DofPrepare";
	static constexpr const char* DofBlurShaderName = "DofBlur";

	class ViewPipelineCache
	{
	public:
		static void Init();
		static void Shutdown();

		// Null when it can't be built (logged once). `colorTarget`: the pass draws into that target's colour instead.
		static VulkanPipeline* Get(ViewPipelineKind kind, const VulkanRenderTarget& target, bool writeEntityID, bool lit = false,
			const VulkanRenderTarget* colorTarget = nullptr);

		static void ApplySettings();
		// The old one keeps drawing on failure.
		static void RebuildWithShader(Scope<VulkanPipeline>& pipeline, const char* shaderName);

		static VulkanDescriptorBuilder& GetLayoutDescriptorSet();
		static VkDescriptorSetLayout GetTonemapLayout();
		static VkDescriptorSetLayout GetBloomLayout();
		static VkDescriptorSetLayout GetDepthOfFieldLayout();

	private:
		static void Clear();
		static void Clear(const std::string& shaderName);
		static void ReloadShadersIfChanged();
		static bool RebuildQuadPipeline(bool wireframe);
	};
}
