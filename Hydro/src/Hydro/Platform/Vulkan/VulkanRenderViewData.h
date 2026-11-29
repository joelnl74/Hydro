#pragma once
// Backend only: never include it from a Renderer/ header.
#include <vulkan/vulkan.h>

#include "Hydro/Core/Base.h"
#include "Hydro/Renderer/Image.h"
#include "Hydro/Renderer/Lighting.h"
#include "Hydro/Renderer/PostProcess.h"
#include "Hydro/Renderer/RenderFeatures.h"
#include "Hydro/Renderer/RenderGraph.h"
#include "Hydro/Renderer/Mesh.h"
#include "Hydro/Renderer/Texture2D.h"
#include "VulkanDescriptorBuilder.h"
#include "VulkanFrameContext.h"
#include "VulkanImageReadback.h"
#include "VulkanRenderTarget.h"
#include "VulkanBuffer.h"
#include "VulkanGPUData.h"

#include <glm/glm.hpp>

#include <array>
#include <cstddef>
#include <filesystem>
#include <string>
#include <vector>

namespace Hydro
{
	// Pipelines are built from these, so target and pipelines agree.
	static constexpr ImageFormat ViewColorFormat = ImageFormat::SRGB;
	static constexpr ImageFormat LightBufferFormat = ImageFormat::RGBA16F;
	// Linear; values above 1 are kept for the tonemap and bloom.
	static constexpr ImageFormat SceneColorFormat = ImageFormat::RGBA16F;

	static constexpr ImageFormat ShadowMapFormat = ImageFormat::DEPTH32F;
	// Away from the sun, so a lit surface stays in front of its own entry in the map.
	static constexpr float ShadowCasterDepthBiasConstant = 1.25f;
	static constexpr float ShadowCasterDepthBiasSlope = 1.75f;

	struct QuadVertex
	{
		glm::vec3 Position;
		glm::vec4 Color;
		glm::vec2 TexCoord;
		float TexIndex;
		// -1 = none (particles, lines, lights).
		int32_t EntityID = -1;
		// Sun shadow lookup: its own position, or the same texel of the sun-facing caster quad so a sprite doesn't shadow itself.
		glm::vec3 ShadowPosition{ 0.0f };
		// Added after the lighting, times the pixel's colour. 0 = none.
		glm::vec3 Emission{ 0.0f };
	};
	// QuadBatcher::GetVertexLayout packs the attributes in this order without padding.
	static_assert(sizeof(QuadVertex) == 68, "QuadVertex: must match GetQuadVertexLayout");
	static_assert(offsetof(QuadVertex, Color) == 12 && offsetof(QuadVertex, TexCoord) == 28
		&& offsetof(QuadVertex, TexIndex) == 36 && offsetof(QuadVertex, EntityID) == 40
		&& offsetof(QuadVertex, ShadowPosition) == 44 && offsetof(QuadVertex, Emission) == 56,
		"QuadVertex: must match GetQuadVertexLayout");

	// Must match the shader's `inTextures[32]`.
	static constexpr uint32_t MaxTextureSlots = VulkanDescriptorBuilder::MaxImageArraySize;
	static_assert(MaxTextureSlots == 32, "Change inTextures[] and SampleTexture in sprite_common.glsl too");

	// Slot 0 is always the white texture.
	struct TextureSet
	{
		std::array<Ref<Texture2D>, MaxTextureSlots> Slots;
		uint32_t SlotCount = 1;
		Scope<VulkanDescriptorBuilder> DescriptorSet;
	};

	// Global lights only add to RenderViewData::AmbientLight.
	struct LightInstance
	{
		glm::vec3 Position{ 0.0f };
		float Radius = 0.0f;
		glm::vec3 Color{ 1.0f }; // linear RGB, already multiplied by the intensity
	};

	struct ShadowInstance
	{
		glm::vec3 Position{ 0.0f };
		glm::vec2 Size{ 1.0f };
		float Strength = 0.5f;
	};

	// Per view and frame; more are dropped.
	static constexpr uint32_t MaxLightsPerView = 1024;
	static constexpr uint32_t MaxShadowsPerView = 1024;

	// A run of quads in one vertex batch that use one texture set.
	struct QuadDraw
	{
		uint32_t Batch = 0;
		uint32_t FirstIndex = 0;  // 6 per quad
		uint32_t IndexCount = 0;
		uint32_t TextureSet = 0;
		bool Pickable = false;    // writes entity IDs (an entity's sprite, not a particle or line)
		bool Additive = false;    // added, not blended, among the translucent draws
	};

	struct MeshMaterial; // Renderer3D.cpp
	struct TerrainSurfaceGPU; // Renderer3D.cpp

	struct MeshDraw
	{
		Ref<Mesh> MeshRef;
		uint32_t SubMesh = 0;
		MeshMaterial* Material = nullptr; // owned by Renderer3D's material cache; a terrain's is white, for its shadow
		TerrainSurfaceGPU* TerrainSurface = nullptr; // a terrain surface, drawn with terrain.frag
		glm::mat4 Transform{ 1.0f };
		int32_t EntityID = -1;
		float SortDepth = 0.0f; // clip-space depth of the mesh's centre: front to back
		bool CastShadows = true;
		float Opacity = 1.0f; // below 1 dithered away (its shadow stays)
	};

	struct RenderViewData
	{
		std::string DebugName;

		Scope<VulkanRenderTarget> Target;
		// Applied at the start of the view's next render.
		uint32_t RequestedWidth = 0;
		uint32_t RequestedHeight = 0;
		// Made lazily; after a resize each is pointed at its new image when its frame index is recorded next.
		std::array<VkDescriptorSet, MAX_FRAMES_IN_FLIGHT> ImGuiTextures{};
		std::array<bool, MAX_FRAMES_IN_FLIGHT> ImGuiTexturesOutdated{};

		glm::mat4 ViewProjection{ 1.0f };
		// HasFocus false: no depth of field.
		glm::vec3 FocusPoint{ 0.0f };
		glm::vec3 FocusForward{ 0.0f, 0.0f, -1.0f };
		bool HasFocus = false;
		PerFrameBuffers UniformBuffers;  // the camera (UniformBufferObject)

		// Set 0 bindings 2 and 3, written every frame by SceneLightingBuffer.
		PerFrameBuffers LightingBuffers;
		PerFrameBuffers LightStorageBuffers;
		SceneLighting Lighting;        // Renderer2D::SetSceneLighting this frame
		bool LightingSubmitted = false;

		// Index i in each vector belongs to batch i. Batches are reused, never freed.
		std::vector<QuadVertex*> QuadVertexBufferBases;        // CPU staging, [batch]
		std::vector<PerFrameBuffers> QuadVertexBuffers;        // GPU,         [batch][frame]
		std::vector<uint32_t> QuadIndexCounts;                 // indices used, [batch]

		uint32_t BatchIndex = 0;                     // batch being filled
		QuadVertex* QuadVertexBufferPtr = nullptr;   // write cursor into it

		std::vector<TextureSet> TextureSets;         // reused like batches
		uint32_t TextureSetIndex = 0;                // set being filled
		// In submission order (every quad without shared depth).
		std::vector<QuadDraw> Draws;
		// Shared depth only: decals, then cut-out sprites, drawn before Draws.
		std::vector<QuadDraw> DecalDraws;
		std::vector<QuadDraw> CutoutDraws;
		std::vector<QuadDraw> FadedCutoutDraws; // drawn right after CutoutDraws
		// Drawn after the lighting, so lights and shadows don't darken them.
		std::vector<QuadDraw> OverlayDraws;
		bool InOverlay = false;
		// Corners come in screen space; ScreenToWorld (double, so pixels stay exact) takes them to the world.
		bool InScreenSpace = false;
		bool ScreenSpaceValid = false; // the view-projection could be inverted (else screen-space quads are dropped)
		glm::dmat4 ScreenToWorld{ 1.0 };
		// Depth tested, never writing depth or IDs. Editor views only.
		std::vector<QuadDraw> DebugDraws;
		bool InDebugLines = false;
		SpriteDrawMode DrawMode = SpriteDrawMode::Translucent; // the list quads go to outside the overlay
		int32_t EntityID = -1; // what the next quads carry
		glm::vec3 Emission{ 0.0f }; // what the next quads carry
		std::vector<MeshDraw> MeshDraws;
		// Drawn only into the shadow map.
		std::vector<QuadDraw> ShadowCasterDraws;
		bool InShadowCasters = false;

		std::vector<LightInstance> Lights;
		std::vector<ShadowInstance> Shadows;
		glm::vec3 AmbientLight{ 0.0f };  // the sum of the global lights: what the light buffer is cleared to
		bool HasLights = false;          // a light of any kind was submitted this frame
		// Made the first frame the view is lit, then kept and resized with the view.
		Scope<VulkanRenderTarget> LightTarget;                    // RGBA16F, the size of Target
		VkDescriptorSet LightBufferSet = VK_NULL_HANDLE;  // the composite's input this frame (a per-frame set)
		PerFrameBuffers LightVertexBuffers;                    // 4 vertices per light, then 4 per shadow
		std::vector<QuadVertex> LightVertices;                    // CPU staging, reused every frame

		// Null without HDR.
		Scope<VulkanRenderTarget> SceneColor;
		// SceneColor while the HDR scene pass records, else null.
		VulkanRenderTarget* PassColorTarget = nullptr;
		ScenePostProcess PostProcess;     // Renderer2D::SetPostProcess this frame
		VkDescriptorSet TonemapSet = VK_NULL_HANDLE; // the Tonemap pass's input this frame
		// Level 0 at half the view's size, each next half again. After the pass level 0 holds the glow.
		std::vector<Scope<VulkanRenderTarget>> BloomLevels;
		bool BloomDrawn = false; // this frame: the Tonemap pass adds level 0
		// CoC: R16F, full size, in pixels, negative in front of the focus. Blur alpha: how far a blurred foreground reaches.
		Scope<VulkanRenderTarget> DofCoc;
		Scope<VulkanRenderTarget> DofHalf;
		Scope<VulkanRenderTarget> DofBlur;
		bool DofDrawn = false; // this frame: the Tonemap pass mixes in DofBlur by DofCoc

		// DEPTH32F, made the first frame the view draws one. Set 0 binding 4.
		Scope<VulkanRenderTarget> ShadowTarget;
		bool SunShadowsActive = false; // this frame: the pass is in the graph and the scene has a shadowing sun
		glm::mat4 ShadowMatrix{ 1.0f }; // world to the shadow map's clip space, this frame

		std::filesystem::path RequestedCapture;  // empty = none; recorded after the view's next pass
		Scope<VulkanImageReadback> Readback;
		// The file each frame index's copy goes to, written when that frame's fence has signalled.
		std::array<std::filesystem::path, MAX_FRAMES_IN_FLIGHT> CapturePaths;

		// A copy counts only for the newest request and an unchanged generation (bumped on a resize and a scene change).
		bool PickRequested = false;
		uint32_t PickX = 0;
		uint32_t PickY = 0;
		uint64_t PickRequest = 0;    // the newest request's number
		uint64_t PickGeneration = 0;
		std::array<uint64_t, MAX_FRAMES_IN_FLIGHT> PickSlotRequest{};
		std::array<uint64_t, MAX_FRAMES_IN_FLIGHT> PickSlotGeneration{};
		Scope<VulkanImageReadback> PickReadback;
		bool PickResultReady = false;
		int32_t PickResult = -1;

		// The graph is rebuilt only when this changes.
		RenderFeatureSettings Features;
		Scope<RenderGraph> Graph;
		bool EditorView = false;

		bool Queued = false; // begun this frame, so ViewRenderer records it
	};

	// Declared in RenderGraph.h; only the backend defines it.
	struct RenderPassContext
	{
		VkCommandBuffer CommandBuffer = VK_NULL_HANDLE;
		uint32_t Frame = 0;
		RenderViewData& View;
	};
}
