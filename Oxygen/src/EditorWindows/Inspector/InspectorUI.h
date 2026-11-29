#pragma once
#include <Hydro/Asset/Asset.h>
#include <Hydro/Scene/Components/Components.h>

#include <imgui/imgui.h>

#include <cfloat>
#include <cstdint>
#include <string>

#include <glm/glm.hpp>

namespace Hydro
{
	class Texture2D;

	class InspectorUI
	{
	public:
		static constexpr float LabelWidth = 100.0f;

		template<typename WidgetFunction>
		static void Row(const char* label, WidgetFunction widget)
		{
			ImGui::PushID(label);
			if (ImGui::BeginTable("##property", 2, ImGuiTableFlags_None))
			{
				ImGui::TableSetupColumn("##label", ImGuiTableColumnFlags_WidthFixed, LabelWidth);
				ImGui::TableSetupColumn("##value", ImGuiTableColumnFlags_WidthStretch);
				ImGui::TableNextRow();

				ImGui::TableSetColumnIndex(0);
				ImGui::AlignTextToFramePadding();
				ImGui::TextUnformatted(label);

				ImGui::TableSetColumnIndex(1);
				ImGui::SetNextItemWidth(-1.0f);
				widget();

				ImGui::EndTable();
			}
			ImGui::PopID();
		}

		// Clamped to [min, max] once you leave the field, so a half-typed number is never clamped from under you.
		static bool InputFloat(const char* id, float& value, const char* format = "%.3f", float min = -FLT_MAX, float max = FLT_MAX);
		// Clicking an axis button resets that axis; each component is clamped when its field is left.
		static bool DrawVector(const char* label, float* values, int count, float resetValue = 0.0f, float min = -FLT_MAX,
			float max = FLT_MAX);
		static bool DrawVec3(const char* label, glm::vec3& values, float resetValue = 0.0f);

		// Pass it with the string as user data and ImGuiInputTextFlags_CallbackResize.
		static int StringResizeCallback(ImGuiInputTextCallbackData* data);
		static bool InputText(const char* id, std::string& text);

		static void TextureField(const char* id, AssetHandle& textureHandle);
		static void FontField(const char* id, AssetHandle& fontHandle);
		static void SpriteField(uint32_t& spriteIndex, const Texture2D& texture);
		static void PhysicsLayerRow(PhysicsLayer& layer);
	};
}
