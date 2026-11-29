#pragma once
#include <Hydro/Core/Base.h>
#include <Hydro/Renderer/Texture2D.h>
#include <Hydro/Renderer/TextureImport.h>

#include <filesystem>
#include <functional>
#include <string>

namespace Hydro
{
	class SpriteEditorWindow
	{
	public:
		std::function<void(const std::filesystem::path&)> OnReimported;

		// Asks first when the open one has unapplied changes.
		void Open(const std::filesystem::path& imagePath);
		void OnImguiRender();
		bool& IsOpen() { return m_Open; }

		void OnAssetMoved(const std::filesystem::path& from, const std::filesystem::path& to);
		// So it isn't written back.
		void OnAssetDeleted(const std::filesystem::path& path);

	private:
		void Load(const std::filesystem::path& imagePath);
		void Apply();
		// Sprites at the same rectangle keep their pivot.
		void Slice();
		void SyncRowNamesFromConfig();
		void SyncRowNamesToConfig();

		void DrawToolbar();
		void DrawSlicingSettings();
		void DrawSpriteList();
		void DrawSelectedSprite();
		void DrawCanvas();
		void DrawDiscardPopup();

	private:
		bool m_Open = false;
		std::filesystem::path m_Path;
		Ref<Texture2D> m_Texture;
		TextureImportConfig m_Config; // being edited
		bool m_Dirty = false;
		int32_t m_Selected = -1;
		float m_Zoom = 0.0f; // 0 = fit the image to the window
		char m_RowNames[8192] = {}; // RowNames, one per line, as typed

		std::filesystem::path m_PendingOpen; // waiting for "discard changes?"
		bool m_RequestDiscardPopup = false;
	};
}
