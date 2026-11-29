#pragma once

#include "Hydro/Scene/ColliderShapes.h"

#include <Jolt/Jolt.h>
#include <Jolt/Physics/Collision/Shape/Shape.h>

#include <vector>

namespace Hydro
{
	class JoltShapes
	{
	public:
		// Null when there are none. `entityName` is for the warnings.
		static JPH::ShapeRefC Make(const std::vector<ColliderShape>& shapes, bool triggers, const char* entityName);

		// A convex radius rounds a shape's edges; it must fit inside the shape.
		static float ConvexRadiusFor(float smallestHalfSize);
	};
}
