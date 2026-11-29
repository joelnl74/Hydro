#pragma once

#include"Scene.h"

#include "Hydro/Core/Assert.h"
#include "Hydro/Core/UUID.h"
#include <string>
#include <type_traits>
#include <typeinfo>
#include <utility>
#include <vector>

namespace Hydro
{
	class Entity;
	class ScriptableEntity;

	// True for a script type (derives from ScriptableEntity), false for an ECS component.
	template<typename T, typename = void>
	struct IsScriptType : std::false_type
	{
	};

	template<typename T>
	struct IsScriptType<T, std::void_t<typename T::ScriptTypeTag>> : std::true_type
	{
	};

	// Defined in ScriptableEntity.h, so Entity.h doesn't need the script headers.
	struct ScriptLookup
	{
		// Two scripts deriving from the same T: the first, with a warning once.
		template<typename T>
		static T* Find(const Entity& entity);

		// In binding order.
		template<typename T>
		static std::vector<T*> FindAll(const Entity& entity);

		// Or a binding of exactly T without an instance yet (outside Play).
		template<typename T>
		static bool Has(const Entity& entity);
	};

	class Entity
	{
	public:
		Entity() = default;
		Entity(entt::entity handle, Scene* scene);
		Entity(const Entity& other) = default;

		// Check it on Entities kept from an earlier frame. Pending ones can still be read until their stage ends.
		bool IsValid() const
		{
			return IsAlive() && m_Scene->IsPendingDestroy(*this) == false;
		}

		// These also take a script type. Outside Play lookups find nothing and HasComponent means "bound".
		template<typename T, typename... Args>
		T& AddComponent(Args&&... args)
		{
			static_assert(IsScriptType<T>::value == false, "Bind scripts with NativeScriptComponent::Bind<T>(), not AddComponent");
			HY_CORE_ASSERT(IsAlive(), "Entity::AddComponent<{0}> on an entity that doesn't exist", typeid(T).name());
			HY_CORE_ASSERT(HasComponent<T>() == false, "Entity already has component {0}", typeid(T).name());
			T& component = m_Scene->m_Registry.emplace<T>(m_EntityHandle, std::forward<Args>(args)...);
			return component;
		}

		template<typename T>
		T& GetComponent()
		{
			HY_CORE_ASSERT(IsAlive(), "Entity::GetComponent<{0}> on an entity that doesn't exist", typeid(T).name());
			if constexpr (IsScriptType<T>::value)
			{
				T* script = ScriptLookup::Find<T>(*this);
				HY_CORE_ASSERT(script != nullptr, "Entity has no running script {0}", typeid(T).name());
				return *script;
			}
			else
			{
				HY_CORE_ASSERT(HasComponent<T>(), "Entity doesn't have component {0}", typeid(T).name());
				return m_Scene->m_Registry.get<T>(m_EntityHandle);
			}
		}

		template<typename T>
		const T& GetComponent() const
		{
			HY_CORE_ASSERT(IsAlive(), "Entity::GetComponent<{0}> on an entity that doesn't exist", typeid(T).name());
			if constexpr (IsScriptType<T>::value)
			{
				const T* script = ScriptLookup::Find<T>(*this);
				HY_CORE_ASSERT(script != nullptr, "Entity has no running script {0}", typeid(T).name());
				return *script;
			}
			else
			{
				HY_CORE_ASSERT(HasComponent<T>(), "Entity doesn't have component {0}", typeid(T).name());
				return std::as_const(m_Scene->m_Registry).get<T>(m_EntityHandle);
			}
		}

		// nullptr when the entity has none or doesn't exist.
		template<typename T>
		T* TryGetComponent()
		{
			if (IsAlive() == false)
			{
				return nullptr;
			}
			if constexpr (IsScriptType<T>::value)
			{
				return ScriptLookup::Find<T>(*this);
			}
			else
			{
				return m_Scene->m_Registry.try_get<T>(m_EntityHandle);
			}
		}

		template<typename T>
		const T* TryGetComponent() const
		{
			if (IsAlive() == false)
			{
				return nullptr;
			}
			if constexpr (IsScriptType<T>::value)
			{
				return ScriptLookup::Find<T>(*this);
			}
			else
			{
				return std::as_const(m_Scene->m_Registry).try_get<T>(m_EntityHandle);
			}
		}

		// Script types only, in binding order.
		template<typename T>
		std::vector<T*> GetComponents() const
		{
			static_assert(IsScriptType<T>::value, "GetComponents takes a script type; use TryGetComponent for an ECS component");
			if (IsAlive() == false)
			{
				return {};
			}
			return ScriptLookup::FindAll<T>(*this);
		}

		template<typename T>
		void RemoveComponent()
		{
			static_assert(IsScriptType<T>::value == false,
				"Remove scripts through NativeScriptComponent (Scene::RemoveScript), not RemoveComponent");
			HY_CORE_ASSERT(IsAlive(), "Entity::RemoveComponent<{0}> on an entity that doesn't exist", typeid(T).name());
			m_Scene->m_Registry.remove<T>(m_EntityHandle);
		}

		// False for an empty or destroyed entity instead of failing.
		template<typename T>
		bool HasComponent() const
		{
			if constexpr (IsScriptType<T>::value)
			{
				return IsAlive() && ScriptLookup::Has<T>(*this);
			}
			else
			{
				return IsAlive() && m_Scene->m_Registry.has<T>(m_EntityHandle);
			}
		}

		Scene* GetScene() const
		{
			return m_Scene;
		}

		// `path`: "Panel/Buttons/Ok" (the first child of that name at each step); empty when not found.
		Entity FindChild(const std::string& path) const;

		UUID GetUUID() const { return GetComponent<IDComponent>().Id; }
		const std::string& GetName() const { return GetComponent<TagComponent>().Tag; }

		operator bool() const { return m_EntityHandle != entt::null; }
		operator entt::entity() const { return m_EntityHandle; }
		operator uint32_t() const { return (uint32_t)m_EntityHandle; }

		bool operator==(const Entity& other) const { return m_EntityHandle == other.m_EntityHandle && m_Scene == other.m_Scene; }
		bool operator!=(const Entity& other) const { return (*this == other) == false; }

	private:
		// Ignores pending destruction.
		bool IsAlive() const
		{
			return m_Scene != nullptr && m_EntityHandle != entt::null && m_Scene->m_Registry.valid(m_EntityHandle);
		}

		entt::entity m_EntityHandle{ entt::null };
		Scene* m_Scene = nullptr;
	};
}
