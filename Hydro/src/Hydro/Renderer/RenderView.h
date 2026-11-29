#pragma once
#include "Hydro/Core/Base.h"
#include "Hydro/Renderer/RenderFeatures.h"

#include <imgui.h>

#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace Hydro
{
	struct RenderViewSpecification
	{
		uint32_t Width = 1280;
		uint32_t Height = 720;
		std::string DebugName = "View";
		// Gets the editor-only render features (entity ID, debug lines).
		bool EditorView = false;
	};

	struct RenderViewData;

	// Create after Renderer::Init, destroy before Renderer::Shutdown.
	class RenderView
	{
	public:
		explicit RenderView(const RenderViewSpecification& specification);
		~RenderView();

		RenderView(const RenderView&) = delete;
		RenderView& operator=(const RenderView&) = delete;

		// Applied at the start of the view's next render. 0 is ignored.
		void SetSize(uint32_t width, uint32_t height);
		// The requested size.
		uint32_t GetWidth() const;
		uint32_t GetHeight() const;
		float GetAspectRatio() const { return (float)GetWidth() / (float)GetHeight(); }

		// The image of the frame being recorded.
		ImTextureID GetImGuiTexture();

		// The render graph is rebuilt only when they change. Starts as the 2D preset.
		void SetRenderFeatures(const RenderFeatureSettings& features);
		const RenderFeatureSettings& GetRenderFeatures() const;
		const std::vector<RenderValidationMessage>& GetValidationMessages() const;

		// Without waiting for the GPU (written a frame or two later). A newer request replaces an older one.
		void RequestCapture(const std::filesystem::path& path);
		bool IsCapturePending() const;

		// Top-left origin; TakeEntityIDResult gets it a frame or two later. Only the Editor view answers.
		void RequestEntityIDReadback(uint32_t x, uint32_t y);
		// True once per answer; -1 for nothing.
		bool TakeEntityIDResult(int32_t& entityID);
		// Answers to earlier clicks are thrown away.
		void InvalidateEntityIDRequests();

		const RenderViewSpecification& GetSpecification() const { return m_Specification; }

	private:
		RenderViewSpecification m_Specification;
		Scope<RenderViewData> m_Data;

		friend class Renderer2D;
		friend class Renderer3D;
	};
}
