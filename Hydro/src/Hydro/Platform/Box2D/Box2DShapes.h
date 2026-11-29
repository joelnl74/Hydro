#pragma once

#include <box2d/box2d.h>
#include <entt.hpp>
#include <glm/glm.hpp>

namespace Hydro
{
	class Box2DShapes
	{
	public:
		// Box2D asserts on shapes thinner than its linear slop (0.005), so colliders are never smaller.
		static constexpr float MinHalfExtent = 0.01f;

		static void Create(b2BodyId body, b2BodyType bodyType, entt::registry& registry, entt::entity handle, const glm::vec2& scale);
	};
}
