#pragma once
#include "Hydro/Renderer/Mesh.h"

#include <glm/glm.hpp>

#include <cstdint>

namespace Hydro
{
	// Z-up, metres, base centred on the origin, flat-shaded, counter-clockwise. UVs are in metres.
	class MeshFactory
	{
	public:
		// At z = 0 facing up (size.z is ignored).
		static MeshData Plane(const glm::vec3& size);
		static MeshData Box(const glm::vec3& size);
		// Rises from the front (-Y, height 0) to the back (+Y, full height).
		static MeshData Ramp(const glm::vec3& size);
		// Rising towards +Y, each step a solid block down to the ground.
		static MeshData Stairs(const glm::vec3& size, uint32_t steps);
		// Along Z, 3 to 128 sides; size.x and size.y are the diameters.
		static MeshData Cylinder(const glm::vec3& size, uint32_t segments);
	};
}
