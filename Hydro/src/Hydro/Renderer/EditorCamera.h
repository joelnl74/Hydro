#pragma once
#include "Hydro/Renderer/Camera.h"

#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>

namespace Hydro
{
	struct EditorCameraSettings
	{
		// Degrees (perspective)
		float VerticalFOV = 45.0f;
		float NearClip = 0.01f;
		float FarClip = 1000.0f;

		float OrbitSpeed = 1.0f;
		// 1: the scene follows the cursor exactly
		float PanSpeed = 1.0f;
		float ZoomSpeed = 1.0f;
		// Metres per second; Shift moves faster, the wheel scales it.
		float FlySpeed = 5.0f;
	};

	enum class EditorCameraView : uint8_t
	{
		// Straight down, north up (the 2D view's angle)
		Top = 0,
		// 50 degrees from straight down, looking north: the field scenes' tilted view
		Diorama = 1,
		// Level, looking north (+Y)
		Front = 2,
		// Level, looking south
		Back = 3,
		// Level, looking east (+X)
		Left = 4,
		// Level, looking west
		Right = 5
	};

	// Z-up turntable; orthographic is the 2D view looking straight down.
	class EditorCamera : public Camera
	{
	public:
		EditorCamera();

		// A drag only starts while acceptInput is true, but keeps going until its button is released.
		void Update(float deltaTime, bool acceptInput);
		// Positive = closer; while flying it changes the fly speed.
		void Zoom(float scrollDelta);

		void SetViewportSize(float width, float height);
		// Keeps what is framed at the focal point when the field of view changes.
		void SetSettings(const EditorCameraSettings& settings);
		const EditorCameraSettings& GetSettings() const { return m_Settings; }
		void SetProjectionType(ProjectionType type);
		ProjectionType GetProjectionType() const { return m_ProjectionType; }

		void Reset();
		void Focus(const glm::vec3& point);
		// frameSize world units fill about a third of the view height (at least minHeight).
		void Frame(const glm::vec3& point, float frameSize, float minHeight = 6.0f);

		// Degrees: pitch from straight down (0..175), yaw about +Z (0 = north). Perspective only.
		void SetViewAngles(float pitchDegrees, float yawDegrees);
		// Switches to perspective first.
		void SetView(EditorCameraView view);
		float GetPitchDegrees() const;
		float GetYawDegrees() const;

		// While the right button flies the camera, W/A/S/D/Q/E belong to it, not to editor shortcuts.
		bool IsFlying() const { return m_DragMode == DragMode::Fly; }
		// A mouse drag is going on: the editor keeps other mouse tools (the gizmo) out of it.
		bool IsDragging() const { return m_DragMode != DragMode::None; }
		float GetFlySpeed() const;

		const glm::mat4& GetView() const { return m_View; }
		glm::mat4 GetViewProjection() const { return m_Projection * m_View; }

		glm::vec3 GetPosition() const;
		const glm::vec3& GetFocalPoint() const { return m_FocalPoint; }
		float GetDistance() const { return m_Distance; }

		glm::vec3 GetForward() const;
		glm::vec3 GetRight() const;
		glm::vec3 GetUp() const;

	private:
		enum class DragMode { None, Orbit, Pan, Zoom, Fly };

		void ApplyFly(float deltaTime, const glm::vec2& mouseDelta);
		void UpdateView();
		void UpdateProjection();
		glm::quat GetOrientation() const;
		// Also the orthographic size, so switching projection keeps the framing.
		float GetViewHeight() const;
		float GetWorldUnitsPerPixel() const;

	private:
		ProjectionType m_ProjectionType = ProjectionType::Orthographic;
		EditorCameraSettings m_Settings;

		glm::mat4 m_View{ 1.0f };
		glm::vec3 m_FocalPoint{ 0.0f };
		float m_Distance = 10.0f;
		// Radians from straight down
		float m_Pitch = 0.0f;
		// Radians about +Z, 0 = looking north
		float m_Yaw = 0.0f;

		// The 3D view's angles while the 2D view is shown, to go back to them.
		// 50 degrees: the Diorama view
		float m_PerspectivePitch = 0.87266463f;
		float m_PerspectiveYaw = 0.0f;

		float m_FlySpeedScale = 1.0f;

		float m_ViewportWidth = 1280.0f;
		float m_ViewportHeight = 720.0f;

		DragMode m_DragMode = DragMode::None;
		int m_DragButton = 0;
		glm::vec2 m_LastMousePosition{ 0.0f };
	};
}
