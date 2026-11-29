#pragma once
#include "Hydro/Scene/Components/Components.h"

#include <glm/glm.hpp>
#include <entt.hpp>

#include <cstdint>
#include <vector>

namespace Hydro
{
	enum class ColliderShapeType : uint8_t
	{
		Box = 0,
		Sphere,
		Capsule,  // along Z
		Cylinder, // along Z
		Prism,    // a convex solid from two rings of points (Points)
		ConvexHull,  // the convex hull of Points (a model's _COL node); Indices are its triangles, for outlines
		TriangleMesh // Points and Indices as triangles, hollow: walkable ground (a model's _WALK node)
	};

	// In the entity's own space with its scale applied. Shared by PhysicsWorld3D and the editor's outlines, so they agree.
	struct ColliderShape
	{
		ColliderShapeType Type = ColliderShapeType::Box;
		glm::vec3 Centre{ 0.0f };
		glm::vec3 HalfExtents{ 0.5f }; // Box
		float Radius = 0.5f;           // Sphere, Capsule, Cylinder
		float HalfHeight = 0.5f;       // Capsule: half of its straight part; Cylinder: half of its height
		// Prism: two rings of the same size, point i joined to point i; the solid is their convex hull.
		std::vector<glm::vec3> Points;
		std::vector<uint32_t> Indices; // ConvexHull, TriangleMesh: triangles into Points
		PhysicsLayer Layer = PhysicsLayer::World;
		bool IsTrigger = false;
	};

	class ColliderShapes
	{
	public:
		// So a flat box still collides.
		static constexpr float MinHalfSize = 0.01f;
		// Under its surface.
		static constexpr float PlaneThickness = 0.1f;

		static bool HasColliders(entt::registry& registry, entt::entity entity);

		// False when a mesh collider's model isn't loaded yet (ask again later).
		static bool Get(entt::registry& registry, entt::entity entity, const glm::vec3& scale, std::vector<ColliderShape>& shapes);
	};
}
