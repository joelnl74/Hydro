#pragma once
#include <Hydro/Core/Base.h>
#include <Hydro/Renderer/Texture2D.h>
#include <Hydro/Scene/SpriteAnimation.h>

#include <filesystem>
#include <functional>
#include <vector>

namespace Hydro
{
	class SpriteAnimationWindow
	{
	public:
		std::function<void(const std::filesystem::path&)> OnSaved;

		// Asks first when the open one has unsaved changes.
		void Open(const std::filesystem::path& path);
		void OnImguiRender();
		bool& IsOpen() { return m_Open; }

		void OnAssetMoved(const std::filesystem::path& from, const std::filesystem::path& to);
		// So Save doesn't write it back.
		void OnAssetDeleted(const std::filesystem::path& path);

		// One clip per group of sprites named "<group>_<number>", each frame lasting 1 / frameRate seconds.
		static std::vector<SpriteAnimationClip> MakeClipsFromSpriteNames(const Texture2D& texture, float frameRate);
		static uint32_t GetFrameAtTime(const SpriteAnimationClip& clip, float time);

	private:
		void Load(const std::filesystem::path& path);
		void Save();
		void SetTexture(const Ref<Texture2D>& texture);

		void DrawToolbar();
		void DrawClipList();
		void DrawClip();
		void DrawFrames(SpriteAnimationClip& clip);
		void DrawEvents(SpriteAnimationClip& clip);
		void DrawPreview();
		void DrawSpritePicker();
		void DrawDiscardPopup();

		SpriteAnimationClip* GetSelectedClip();

	private:
		bool m_Open = false;
		std::filesystem::path m_Path;
		bool m_Loaded = false;
		Ref<Texture2D> m_Texture;
		// Being edited
		std::vector<SpriteAnimationClip> m_Clips;
		int32_t m_DefaultClip = 0;
		int32_t m_SelectedClip = -1;
		int32_t m_SelectedFrame = -1;
		bool m_Dirty = false;

		float m_PreviewTime = 0.0f;
		float m_PreviewSpeed = 1.0f;
		bool m_PreviewPlaying = true;
		float m_FrameRateForAll = 10.0f;
		char m_SpriteFilter[64] = {};

		// Waiting for "discard changes?"
		std::filesystem::path m_PendingOpen;
		bool m_RequestDiscardPopup = false;
	};
}
