#pragma once

#include "Hydro/Core/UUID.h"

#include <cstdint>

namespace Hydro
{
	class Entity;
	class Scene;

	// Kept as a UUID; Get() looks it up each call, so it is never stale.
	class EntityRef
	{
	public:
		EntityRef() = default;
		explicit EntityRef(UUID id, Scene* scene = nullptr)
			: m_Id(id), m_Scene(scene)
		{
		}
		EntityRef(const Entity& entity);

		// Empty when the entity is gone. Pending destruction still returns it: check Entity::IsValid.
		Entity Get() const;

		// 0 = none.
		UUID GetId() const { return m_Id; }
		// Whether or not its entity still exists.
		bool IsSet() const { return (uint64_t)m_Id != 0; }

		Scene* GetScene() const { return m_Scene; }
		// A script property's Apply sets its entity's scene.
		void SetScene(Scene* scene) { m_Scene = scene; }

		// The scene isn't compared.
		bool operator==(const EntityRef& other) const { return (uint64_t)m_Id == (uint64_t)other.m_Id; }
		bool operator!=(const EntityRef& other) const { return (*this == other) == false; }

	private:
		UUID m_Id = UUID(0);
		Scene* m_Scene = nullptr;
	};
}
