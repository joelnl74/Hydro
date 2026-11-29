#pragma once
#include <stdint.h>
#include <vulkan/vulkan.h>
#include <glm/glm.hpp>

#include <string>
#include <vector>

#include "Hydro/Core/Base.h"
#include "Hydro/Renderer/Camera.h"
#include "Hydro/Renderer/Lighting.h"
#include "Hydro/Renderer/PostProcess.h"
#include "Hydro/Renderer/RenderFeatures.h"
#include "Hydro/Renderer/RenderGraph.h"
#include "Hydro/Renderer/RenderView.h"
#include "Hydro/Renderer/Texture2D.h"

namespace Hydro
{
	// Summed over the views that ran it.
	struct PassTiming
	{
		std::string Name;
		float GPUMs = 0.0f;
	};

	struct Statistics
	{
		uint32_t DrawCalls = 0;
		uint32_t QuadCount = 0;
		uint32_t LineCount = 0;           // of QuadCount: lines and outlines

		uint32_t BatchCount = 0;          // vertex batches used, summed over the views
		uint32_t FullestBatchQuads = 0;   // how close one batch is to needing another
		uint32_t BatchesAllocated = 0;    // batches kept alive for reuse
		uint32_t MaxQuadsPerBatch = 0;
		uint64_t VertexBytesUploaded = 0;

		uint32_t MaxTextureSlots = 0;     // textures one draw call can sample (slot 0 is the white texture)
		uint32_t TextureSlotsUsed = 0;    // summed over every texture set of every view
		uint32_t TextureFlushes = 0;      // extra draw calls because a draw ran out of texture slots

		uint64_t GPUMemoryUsed = 0;
		uint64_t GPUMemoryFree = 0;

		// GPU times are a couple of frames old; -1 = unsupported (or no lit view).
		float GPUTimeMs = -1.0f;
		const char* GPUName = "";

		// Summed over the lit views; includes the shadows.
		float LightPassGPUMs = -1.0f;
		float ShadowGPUMs = -1.0f;
		float CompositeGPUMs = -1.0f;
		uint32_t LitViewCount = 0;
		uint32_t LightCount = 0;
		uint32_t ShadowCount = 0;

		uint32_t ForwardLitViewCount = 0;
		uint32_t ForwardLightCount = 0;
		uint32_t ForwardLightsDropped = 0; // beyond MaxForwardLights
		uint32_t DebugLineCount = 0;

		uint32_t SunShadowViewCount = 0;
		uint32_t ShadowCasterQuads = 0;    // sprite quads in shadow maps (meshes: Renderer3DStatistics)

		uint32_t HDRViewCount = 0;
		uint32_t BloomViewCount = 0;       // and the levels of the last one (the first level's size)
		uint32_t BloomLevelCount = 0;
		uint32_t BloomWidth = 0;
		uint32_t BloomHeight = 0;
		uint32_t DepthOfFieldViewCount = 0; // and the half-size blur of the last one
		uint32_t DepthOfFieldWidth = 0;
		uint32_t DepthOfFieldHeight = 0;

		uint32_t ViewCount = 0;
		uint32_t ViewportWidth = 0;        // of the first view rendered
		uint32_t ViewportHeight = 0;
		uint32_t FramesInFlight = 0;
		uint32_t FrameIndex = 0;

		uint32_t GetTotalVertexCount() const { return QuadCount * 4; }
		uint32_t GetTotalIndexCount() const { return QuadCount * 6; }
		uint32_t GetTriangleCount() const { return QuadCount * 2; }
	};

	class Renderer2D
	{
	public:
		static void Init();
		static void Shutdown();

		// Views are drawn in the order they were first begun; beginning one again adds to its quads and replaces its camera.
		static void BeginScene(RenderView& view, const glm::mat4& viewProjection);
		// `cameraTransform`: position and rotation, no scale.
		static void BeginScene(RenderView& view, const Camera& camera, const glm::mat4& cameraTransform);
		static void EndScene();

		// No limit per frame: a full batch or texture set starts a new one, keeping draw order.
		static void DrawQuad(const glm::mat4& transform, const glm::vec4& color);
		// A null texture draws a plain coloured quad.
		static void DrawQuad(const glm::mat4& transform, const Ref<Texture2D>& texture, float tilingFactor = 1.0f,
			const glm::vec4& tintColor = glm::vec4(1.0f));
		// Swap Min and Max of an axis to flip it.
		static void DrawQuad(const glm::mat4& transform, const Ref<Texture2D>& texture, const TextureRect& textureRect,
			const glm::vec4& tintColor = glm::vec4(1.0f));
		// Looks up the sun shadow map on `shadowLookupTransform`'s quad (its sun-facing caster), so it never shadows itself.
		static void DrawQuad(const glm::mat4& transform, const Ref<Texture2D>& texture, const TextureRect& textureRect,
			const glm::vec4& tintColor,
			const glm::mat4& shadowLookupTransform);
		// The fast path for many small quads (particles); `rotation` in radians around Z.
		static void DrawQuad(const glm::vec3& position, const glm::vec2& size, float rotation, const Ref<Texture2D>& texture,
			const TextureRect& textureRect, const glm::vec4& tintColor);

		static const Ref<Texture2D>& GetSoftDotTexture();
		static const Ref<Texture2D>& GetBlobShadowTexture();

		// A thin quad, so it batches, blends and is lit like a sprite. Thickness is in the view's pixels.
		static void DrawLine(const glm::vec3& start, const glm::vec3& end, const glm::vec4& color, float thickness = 1.5f);
		static void DrawRect(const glm::mat4& transform, const glm::vec4& color, float thickness = 1.5f);
		static void DrawRect(const glm::vec3& center, const glm::vec2& size, const glm::vec4& color, float thickness = 1.5f);
		// In the XY plane, 3 to 256 sides.
		static void DrawCircle(const glm::vec3& center, float radius, const glm::vec4& color, float thickness = 1.5f,
			uint32_t segments = 32);
		// A camera-facing ribbon.
		static void DrawLine3D(const glm::vec3& start, const glm::vec3& end, const glm::vec4& color, float thickness = 1.5f);

		// Drawn on top after the lighting, untouched by lights, shadows and the tonemap.
		static void BeginOverlay();
		static void EndOverlay();
		// Placed through `screenProjection` instead of the scene's camera. Quads only; EndScene ends it too.
		static void BeginScreenOverlay(const glm::mat4& screenProjection);
		static void EndScreenOverlay();
		// Drawn last, depth tested, never writing depth or IDs. Only the Editor view keeps them.
		static void BeginDebugLines();
		static void EndDebugLines();
		// Drawn only into the sun shadow map, alpha tested. Dropped without a shadowing sun.
		static void BeginShadowCasters();
		static void EndShadowCasters();

		static void SetSceneLighting(const SceneLighting& lighting);
		static void SetPostProcess(const ScenePostProcess& postProcess);
		// A point on the ground and a unit view direction: the depth of field's focus.
		static void SetViewFocus(const glm::vec3& focusPoint, const glm::vec3& viewDirection);

		// Until the next call or EndScene. Without shared depth only Additive is kept. Ignored inside an overlay.
		static void SetSpriteDrawMode(SpriteDrawMode mode);
		// Depth = Shared and the GPU can use DEPTH32F as a depth attachment.
		static bool HasSharedDepth(const RenderFeatureSettings& settings);

		// Negative = none.
		static void SetEntityID(int32_t entityID);
		// Linear; above 1 it blooms.
		static void SetEmission(const glm::vec3& emission);

		// A view that gets a light is drawn lit. `radius` in world units; at most 1024 per view.
		static void DrawLight(const glm::vec3& position, float radius, const glm::vec3& color, float intensity);
		// The view's ambient colour. Several add up.
		static void DrawGlobalLight(const glm::vec3& color, float intensity);
		// Lit views only.
		static void DrawShadow(const glm::vec3& position, const glm::vec2& size, float strength);

		static void Render(VkCommandBuffer commandBuffer);
		// The window is minimized.
		static void DiscardFrame();

		static Statistics GetStats();
		static const std::vector<PassTiming>& GetPassTimings();
		// Including the white texture in slot 0.
		static uint32_t GetMaxTextureSlots();

		static std::vector<RenderValidationMessage> ValidateRenderFeatures(const RenderFeatureSettings& settings, bool editorView);

		// Call it every frame the texture is shown: handles are reused once unused for longer than the frames in flight.
		static VkDescriptorSet GetImGuiTexture(const Ref<Texture2D>& texture);

	private:
		static void RegisterView(RenderViewData& view);
		static void UnregisterView(RenderViewData& view);

		friend class Hydro::RenderView;
	};
}
