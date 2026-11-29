#pragma once
#include "Hydro/Physics/PhysicsWorld3D.h"
#include "Hydro/Scene/Components/Components.h"

#include <glm/glm.hpp>

#include <cstdint>
#include <vector>

namespace Hydro
{
	class Scene;

	// Everything answers "nothing" when the game isn't running.
	class Physics3D
	{
	public:
		static constexpr uint32_t LayerBit(PhysicsLayer layer) { return 1u << (uint32_t)layer; }
		static constexpr uint32_t AllLayers = 0xFFFFFFFFu;
		static constexpr uint32_t SolidLayers = AllLayers & ~(1u << (uint32_t)PhysicsLayer::Trigger);

		// A collider containing the start hits at distance 0. Characters have no collider and are not hit.
		static bool Raycast(Scene& scene, const glm::vec3& from, const glm::vec3& to, uint32_t layerMask,
			RaycastHit3D& hit);
		static void OverlapSphere(Scene& scene, const glm::vec3& centre, float radius, uint32_t layerMask,
			std::vector<Entity>& entities);
		static bool HasBody(Entity entity);
	};

	class CharacterBody
	{
	public:
		// Metres per second along X and Y, kept until changed (zero stops).
		static bool Move(Entity entity, const glm::vec3& velocity);
		// False when the entity has no character.
		static bool GetGround(Entity entity, CharacterGround& ground);
		static bool IsCharacter(Entity entity);
	};
}
