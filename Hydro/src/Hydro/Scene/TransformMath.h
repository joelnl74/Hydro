#pragma once
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>

namespace Hydro
{
	class TransformMath
	{
	public:
		// translation * rotation * scale.
		static glm::mat4 Compose(const glm::vec3& translation, const glm::quat& rotation, const glm::vec3& scale);

		// A mirror gets a negative X scale and shear the closest rotation. False, writing nothing, when an axis has almost no length.
		static bool Decompose(const glm::mat4& matrix, glm::vec3& translation, glm::quat& rotation, glm::vec3& scale);

		// No shear: Compose(Decompose(matrix)) gives the matrix back.
		static bool IsTRS(const glm::mat4& matrix);

		// `previous` is returned when it already describes the rotation, so typed values don't jump.
		static glm::vec3 ToEulerAngles(const glm::quat& rotation, const glm::vec3& previous);
	};
}
