#pragma once
#include "Hydro/Core/Layer.h"

#include <vulkan/vulkan.h>

#include <filesystem>
#include <string>
#include <vector>

struct ImFont;

namespace Hydro
{
	struct ImGuiFontSpecification
	{
		// At most 39 characters
		std::string Name;
		// relative = an engine resource (EngineResources::Resolve)
		std::filesystem::path Path;
		// pixels
		float Size = 16.0f;
	};

	struct ImGuiLayerSpecification
	{
		// The first that loads is the default; missing files are skipped.
		std::vector<ImGuiFontSpecification> Fonts;
		// Empty = nothing is saved.
		std::filesystem::path IniFile = "imgui.ini";
	};

	class ImGuiLayer : public Layer
	{
	public:
		explicit ImGuiLayer(const ImGuiLayerSpecification& specification = ImGuiLayerSpecification());

		virtual void OnAttach() override;
		virtual void OnDetach() override;
		virtual void OnImGuiRender() override;

		void Begin();
		void End();

		static ImFont* GetFont(const std::string& name);

	private:
		void LoadFonts();

	private:
		ImGuiLayerSpecification m_Specification;
		// io.IniFilename points into it
		std::string m_IniFile;
		VkDescriptorPool m_DescriptorPool = VK_NULL_HANDLE;
	};
}
