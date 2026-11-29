#pragma once
#include "Hydro/Core/Base.h"
#include "Hydro/Scene/Entity.h"

#include <glm/glm.hpp>
#include <entt.hpp>

#include <cstddef>
#include <cstdint>
#include <vector>

namespace Hydro
{
	struct SystemContext;

	struct RaycastHit3D
	{
		Entity HitEntity;
		glm::vec3 Point{ 0.0f };
		glm::vec3 Normal{ 0.0f, 0.0f, 1.0f };
		// From the ray's start, in metres
		float Distance = 0.0f;
	};

	struct CharacterGround
	{
		// Standing on walkable ground (not too steep)
		bool IsGrounded = false;
		Entity GroundEntity;
		glm::vec3 Normal{ 0.0f, 0.0f, 1.0f };
		float SlopeDegrees = 0.0f;
	};

	// Characters own their transform (interpolated), kinematic bodies follow it. Jolt types stay in the .cpp.
	class PhysicsWorld3D
	{
	public:
		static constexpr int MaxStepsPerFrame = 4;
		static constexpr float Gravity = -9.81f;

		explicit PhysicsWorld3D(Scene& scene);
		~PhysicsWorld3D();
		PhysicsWorld3D(const PhysicsWorld3D&) = delete;
		PhysicsWorld3D& operator=(const PhysicsWorld3D&) = delete;

		// Rebuilt by every Step.
		struct Event
		{
			enum class Type : uint8_t { TriggerBegin, TriggerEnd };
			Type Kind = Type::TriggerBegin;
			entt::entity A{ entt::null };
			entt::entity B{ entt::null };
		};
		const std::vector<Event>& GetEvents() const { return m_Events; }

		void Step(const SystemContext& context);

		// Returns the triggers a destroyed character was inside, so the scene can send OnTriggerExit.
		std::vector<entt::entity> OnEntityDestroyed(entt::entity handle);

		bool HasBody(entt::entity handle) const;
		bool HasCharacter(entt::entity handle) const;
		size_t GetBodyCount() const;
		size_t GetCharacterCount() const;

		// Metres per second along X and Y (gravity and the ground decide Z). Kept until changed.
		bool SetCharacterVelocity(entt::entity handle, const glm::vec3& velocity);
		bool GetCharacterGround(entt::entity handle, CharacterGround& ground) const;
		// Feet at the simulated position, not the blended one.
		bool GetCharacterCapsule(entt::entity handle, glm::vec3& feet, float& radius, float& height) const;

		// `layerMask`: bit 1 << layer.
		bool Raycast(const glm::vec3& from, const glm::vec3& to, uint32_t layerMask, RaycastHit3D& hit) const;
		void OverlapSphere(const glm::vec3& centre, float radius, uint32_t layerMask, std::vector<Entity>& entities) const;

	private:
		struct Data;
		// False when there is nothing to make yet.
		bool CreateBodies(entt::entity handle);
		void CreateNewBodies();
		void MoveKinematicBodies();
		void StepCharacters(float fixed);
		void CollectTriggerEvents();
		void WriteCharacterTransforms(float blend);

		Scope<Data> m_Data;
		std::vector<Event> m_Events;
		Scene* m_Scene = nullptr;
	};
}
