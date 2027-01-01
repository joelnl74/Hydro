#include "EditorLayer.h"
#include "Utilities/SceneRecovery.h"

#include <imgui/imgui.h>

namespace Hydro
{
	void EditorLayer::UpdateAutosave(float deltaTime)
	{
		const AutosaveSettings& autosave = m_Context.Settings.Autosave;
		const Ref<Project> project = Project::GetActive();
		const bool readOnly = project != nullptr && project->IsReadOnly();
		if (autosave.Enabled == false || IsPlaying() || m_Context.EditorScenePath.empty() || readOnly ||
			m_PendingRecovery.empty() == false || m_Context.Commands.IsModified() == false)
		{
			m_AutosaveTimer = 0.0f;
			return;
		}

		m_AutosaveTimer += deltaTime;
		if (m_AutosaveTimer < autosave.IntervalMinutes * 60.0f)
		{
			return;
		}

		m_AutosaveTimer = 0.0f;
		SceneSerializer serializer(m_Context.EditorScene);
		const auto recovery = SceneRecovery::PathFor(m_Context.EditorScenePath);
		if (serializer.Serialize(recovery))
		{
			HY_INFO("Autosaved a recovery copy to {}", recovery.string());
		}
	}

	void EditorLayer::OnSceneSaved()
	{
		m_AutosaveTimer = 0.0f;
		std::error_code ec;
		m_Context.Settings.Session.LastScene = std::filesystem::absolute(m_Context.EditorScenePath, ec);
		m_Context.Commands.MarkSaved();
		if (SceneRecovery::Discard(m_Context.EditorScenePath) == false)
		{
			HY_WARN("Could not remove the autosave for {}", m_Context.EditorScenePath.string());
		}
	}

	void EditorLayer::DrawSceneRecovery()
	{
		const char* title = "Recover scene";
		if (m_PendingRecovery.empty() == false && ImGui::IsPopupOpen(title) == false)
		{
			ImGui::OpenPopup(title);
		}
		if (ImGui::BeginPopupModal(title, nullptr, ImGuiWindowFlags_AlwaysAutoResize) == false)
		{
			return;
		}

		// Loading resets the pending request. Keep the original path for the next explicit save.
		const auto path = m_PendingRecovery;
		if (path.empty())
		{
			ImGui::CloseCurrentPopup();
			ImGui::EndPopup();
			return;
		}
		ImGui::Text("A newer autosave is available for %s.", path.filename().string().c_str());
		ImGui::TextDisabled("Restoring only changes the scene in memory. Save to replace the file.");
		if (ImGui::Button("Restore autosave") && LoadScene(path, true))
		{
			ImGui::CloseCurrentPopup();
		}
		ImGui::SameLine();
		if (ImGui::Button("Open saved scene") && LoadScene(path, false))
		{
			ImGui::CloseCurrentPopup();
		}
		ImGui::SameLine();
		if (ImGui::Button("Cancel"))
		{
			m_PendingRecovery.clear();
			ImGui::CloseCurrentPopup();
		}
		ImGui::EndPopup();
	}
}
