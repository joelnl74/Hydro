#pragma once
#include "Hydro/Scene/Entity.h"

#include <entt.hpp>

#include <cstdint>
#include <string_view>

namespace Hydro
{
	class Scene;
	class SpriteAnimationSet;
	struct SystemContext;

	// After physics and before transforms, play mode only.
	void UpdateSpriteAnimations(Scene& scene, const SystemContext& context);

	void ResetSpriteAnimations(Scene& scene);

	// No state of its own; entities without an animator or set are ignored. Shows at the next UpdateSpriteAnimations.
	class SpriteAnimator
	{
	public:
		// A clip already playing carries on unless `restart`, so it is safe every frame. An unknown name warns once.
		static bool Play(Entity entity, std::string_view clip, bool restart = false);
		static bool Play(Entity entity, uint32_t clipIndex, bool restart = false);
		// The clip's first frame stays on screen.
		static void Stop(Entity entity);
		static void Pause(Entity entity);
		static void Resume(Entity entity);

		// With a name: playing that clip.
		static bool IsPlaying(Entity entity, std::string_view clip = {});
		// A Once clip reached its last frame.
		static bool IsFinished(Entity entity);
		// Empty when nothing was started.
		static std::string_view GetCurrentClip(Entity entity);
		static uint32_t GetFrameIndex(Entity entity);
		// On the editor scene it changes what is saved.
		static void SetSpeed(Entity entity, float speed);

		// Works without a loaded set.
		static void ResetPlayback(Entity entity);
		// Keeps the clip named in `before` (from its first frame), or starts over when the new set has no such clip.
		static void RestartAfterReload(Entity entity, const SpriteAnimationSet* before);
	};
}
