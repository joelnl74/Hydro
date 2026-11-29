#pragma once
#include "Hydro/Core/Base.h"
#include "Hydro/Renderer/Image.h"
#include "Hydro/Renderer/RenderFeatures.h"
#include "Hydro/Renderer/RendererSettings.h"

#include <functional>
#include <string>
#include <vector>

namespace Hydro
{
	// Small on purpose: no dependency tracking, automatic barriers or transient resources.

	// In this order. With HDR the scene pass ends after AfterLighting and PostProcess runs outside any pass.
	enum class RenderStage : uint8_t
	{
		// The 2D light buffer, the sun shadow map
		BeforeScene = 0,
		// Opaque meshes, cut-out sprites
		Opaque,
		// The view's one sorted translucent list
		Translucent,
		// The 2D light composite
		AfterLighting,
		// HDR only, outside any pass: bloom
		PostProcess,
		// HDR only, first in the output pass: the tonemap (HDR scene colour -> the view's colour)
		Resolve,
		// HUD sprites, editor outlines
		Overlay,
		// gizmos
		Debug,
		Count
	};

	const char* RenderStageToString(RenderStage stage);

	// Defined by the backend (VulkanRenderViewData.h).
	struct RenderPassContext;

	struct RenderPassDeclaration
	{
		std::string Name;
		RenderStage Stage = RenderStage::Translucent;
		// A read must be of an imported resource or of one an earlier pass writes (checked when the graph is built).
		std::vector<std::string> Reads;
		std::vector<std::string> Writes;
		// May skip itself on frame data (no lights this frame), never on settings.
		std::function<void(RenderPassContext&)> Execute;
	};

	struct RenderGraphContext
	{
		RenderFeatureSettings Settings;
		RendererCapabilities Capabilities;
		// The Editor window's view (editor-only features: entity ID, debug lines)
		bool EditorView = false;
	};

	class RenderGraphBuilder
	{
	public:
		// Made outside the graph: never "read before written".
		void ImportResource(const std::string& name);
		void AddPass(RenderPassDeclaration pass);
		void RequireDepthAttachment(ImageFormat format) { m_DepthFormat = format; }
		void RequireEntityIDAttachment() { m_EntityID = true; }
		void RequireSceneColor(ImageFormat format) { m_SceneColorFormat = format; }
		// The depth is sampled between the scene pass and the output pass (depth of field), so it is left readable.
		void RequireSampledDepth() { m_SampledDepth = true; }

	private:
		std::vector<std::string> m_Imported;
		std::vector<RenderPassDeclaration> m_Passes;
		// The feature that added each pass
		std::vector<std::string> m_PassFeatures;
		std::string m_CurrentFeature;
		ImageFormat m_DepthFormat = ImageFormat::None;
		bool m_EntityID = false;
		ImageFormat m_SceneColorFormat = ImageFormat::None;
		bool m_SampledDepth = false;

		friend class RenderGraph;
	};

	// Checked and set up when the graph is built, never per frame.
	class RenderFeature
	{
	public:
		virtual ~RenderFeature() = default;
		virtual const char* GetName() const = 0;

		// An error leaves this feature out; a warning keeps it.
		virtual void Validate([[maybe_unused]] const RenderGraphContext& context,
			[[maybe_unused]] std::vector<RenderValidationMessage>& out) const {}

		virtual void Setup(RenderGraphBuilder& builder) = 0;

	protected:
		void AddMessage(std::vector<RenderValidationMessage>& out, RenderValidationSeverity severity, const std::string& text) const
		{
			out.push_back({ severity, GetName(), text });
		}
	};

	// Immutable once built; a settings change builds a new one.
	class RenderGraph
	{
	public:
		// Messages are logged once.
		RenderGraph(std::vector<Scope<RenderFeature>> features, const RenderGraphContext& context, const std::string& viewName);

		RenderGraph(const RenderGraph&) = delete;
		RenderGraph& operator=(const RenderGraph&) = delete;

		// In the order they were added.
		void ExecuteStage(RenderStage stage, RenderPassContext& context) const;
		bool HasPasses(RenderStage stage) const;
		bool HasPass(const std::string& name) const;
		// Sorted by stage (stable).
		const std::vector<RenderPassDeclaration>& GetPasses() const { return m_Passes; }

		const std::vector<RenderValidationMessage>& GetValidationMessages() const { return m_Messages; }
		const RenderGraphContext& GetContext() const { return m_Context; }
		ImageFormat GetDepthFormat() const { return m_DepthFormat; }
		bool NeedsEntityID() const { return m_EntityID; }
		// None: the scene draws into the view's colour (no HDR).
		ImageFormat GetSceneColorFormat() const { return m_SceneColorFormat; }
		bool NeedsSampledDepth() const { return m_SampledDepth; }

		// Validation only, for settings UI.
		static std::vector<RenderValidationMessage> Validate(const std::vector<Scope<RenderFeature>>& features,
			const RenderGraphContext& context);

	private:
		std::vector<Scope<RenderFeature>> m_Features;
		RenderGraphContext m_Context;
		// Sorted by stage, stable
		std::vector<RenderPassDeclaration> m_Passes;
		std::vector<RenderValidationMessage> m_Messages;
		ImageFormat m_DepthFormat = ImageFormat::None;
		bool m_EntityID = false;
		ImageFormat m_SceneColorFormat = ImageFormat::None;
		bool m_SampledDepth = false;
	};
}
