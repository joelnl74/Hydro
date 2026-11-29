#pragma once
#include <cstdint>
#include <array>

namespace Hydro
{
	// The CPU phases of one frame, in the order Application::Run executes them.
	enum class FramePhase : uint8_t
	{
		Events = 0,
		ImGui,
		Update,
		Wait,            // frame fence wait + swapchain acquire: waiting for the GPU or the display (reported by the Renderer)
		Render,          // the renderer's own CPU work: recording the frame, freeing finished resources (reported by the Renderer)
		Present,         // queue submit + present; some drivers wait for vsync here (reported by the Renderer)
		PlatformWindows, // ImGui windows dragged outside the main window
		Count
	};

	// Milliseconds.
	struct FrameTimings
	{
		std::array<float, (size_t)FramePhase::Count> PhaseMs{};

		float FrameMs = 0.0f;       // whole loop iteration (BeginFrame -> EndFrame)
		float DeltaMs = 0.0f;       // start of the previous frame -> start of this one, unclamped
		uint64_t FrameCount = 0;
		double UptimeSeconds = 0.0;

		float GetPhaseMs(FramePhase phase) const { return PhaseMs[(size_t)phase]; }
	};

	class Time
	{
	public:
		// Delta time is clamped to this so a breakpoint doesn't make the simulation jump (DeltaMs keeps the real value).
		static constexpr float MaxDeltaTime = 0.1f;

		static void Init();
		static void Shutdown();

		static void BeginFrame();
		static void EndFrame();

		static void BeginPhase(FramePhase phase);
		static void EndPhase(FramePhase phase);
		// For phases measured elsewhere (the Renderer times its own recording and present).
		static void SetPhaseMs(FramePhase phase, float ms);

		// Clamped to MaxDeltaTime; 0 on the first frame.
		static float GetDeltaTime();
		static uint64_t GetFrameCount();
		static double GetUptime();

		// The last complete frame, never a half-filled one.
		static const FrameTimings& GetFrameTimings();
	};
}
