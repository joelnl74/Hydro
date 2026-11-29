#pragma once

#include "Hydro.h"

namespace Hydro
{
	// The test bed's check that scripts run and that properties reach them.
	HY_SCRIPT()
	class SpinScript : public ScriptableEntity
	{
	public:
		HY_PROPERTY(Range(-720, 720), Tooltip("Degrees per second around Z; negative turns clockwise"))
		float Speed = 90.0f;
		HY_PROPERTY(Tooltip("Off: the entity stands still"))
		bool Spinning = true;

	protected:
		void OnUpdate(float deltaTime) override
		{
			if (Spinning == false)
			{
				return;
			}
			TransformComponent& transform = GetComponent<TransformComponent>();
			transform.Rotation.z += glm::radians(Speed) * deltaTime;
		}
	};
}
