#pragma once
#include <cstdint>

namespace Hydro
{
	class Scene;
	struct SystemContext
	{
		// 60 Hz.
		static constexpr float DefaultFixedDeltaTime = 1.0f / 60.0f;

		// Already clamped (Time::GetDeltaTime()).
		float DeltaTime = 0.0f;
		float FixedDeltaTime = DefaultFixedDeltaTime;
		uint64_t FrameIndex = 0;
		// False while editing; game-only systems return at once then.
		bool IsPlaying = false;
	};

	struct SceneStage
	{
		const char* Name = "";
		bool RunsInEditor = false;
		void (*Run)(Scene& scene, const SystemContext& context) = nullptr;
	};
}
