#pragma once

#include <glm/glm.hpp>

namespace Hydro
{
	class Entity;
	struct MeshComponent;

	class MeshBounds
	{
	public:
		// False when there is no mesh to measure yet (a model that isn't loaded).
		static bool GetLocal(const MeshComponent& mesh, glm::vec3& low, glm::vec3& high);
		// As of the last ResolveTransforms.
		static bool GetWorld(Entity entity, glm::vec3& low, glm::vec3& high);
	};
}
