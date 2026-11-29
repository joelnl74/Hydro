#pragma once

#include "Hydro/Data/DataType.h"
#include "Hydro/Scene/Entity.h"
#include "Hydro/Utils/YAMLConversions.h"

#include <entt.hpp>

#include <string>
#include <typeindex>
#include <unordered_map>
#include <vector>

namespace Hydro
{
	struct ComponentTypeInfo
	{
		std::string Name;
		std::string DisplayName;
		// Keys scenes may still have it under: read, logged, saved as Name.
		std::vector<std::string> FormerNames;
		std::type_index CppType = typeid(void);
		DataValueType Type;

		bool (*Has)(const Entity& entity) = nullptr;
		// nullptr when the entity hasn't one
		void* (*Get)(Entity& entity) = nullptr;
		// a default one (replacing one it had)
		void* (*Add)(Entity& entity) = nullptr;
		void (*Remove)(Entity& entity) = nullptr;
		void (*CopyAll)(entt::registry& destination, const entt::registry& source,
			const std::unordered_map<entt::entity, entt::entity>& entityMap) = nullptr;
		void (*CopyOne)(entt::registry& registry, entt::entity source, entt::entity destination) = nullptr;
	};

	struct EngineComponentInfo
	{
		std::string Name;
		std::type_index CppType = typeid(void);

		bool (*Has)(const Entity& entity) = nullptr;
		// Null for a component EntitySerializer writes and reads itself (RelationshipComponent).
		void (*Save)(YAML::Emitter& out, const Entity& entity) = nullptr;
		void (*Load)(const YAML::Node& node, Entity& entity) = nullptr;
		// Null with Save.
		void (*Remove)(Entity& entity) = nullptr;
		void (*CopyAll)(entt::registry& destination, const entt::registry& source,
			const std::unordered_map<entt::entity, entt::entity>& entityMap) = nullptr;
		void (*CopyOne)(entt::registry& registry, entt::entity source, entt::entity destination) = nullptr;
	};

	class ComponentRegistry
	{
	public:
		template<typename T>
		static void Register(const std::string& name, const std::string& displayName, std::vector<std::string> formerNames = {});

		// In registration order (the generator sorts by header).
		static const std::vector<ComponentTypeInfo>& GetTypes();
		static const ComponentTypeInfo* Find(const std::string& name);
		static const ComponentTypeInfo* Find(std::type_index type);

		// In the order entities save them; registered on first use.
		static const std::vector<EngineComponentInfo>& GetEngineTypes();
		template<typename T, void (*Save)(YAML::Emitter&, const T&), void (*Load)(const YAML::Node&, T&)>
		static void RegisterEngine(const std::string& name);
		// Copied, but saved and read by EntitySerializer itself.
		template<typename T>
		static void RegisterEngineCopyOnly(const std::string& name);

	private:
		static void Add(ComponentTypeInfo&& info);
		static void AddEngine(EngineComponentInfo&& info);

		template<typename T>
		static void CopyAllOf(entt::registry& destination, const entt::registry& source,
			const std::unordered_map<entt::entity, entt::entity>& entityMap);
		template<typename T>
		static void CopyOneOf(entt::registry& registry, entt::entity source, entt::entity destination);
	};

	template<typename T>
	void ComponentRegistry::CopyAllOf(entt::registry& destination, const entt::registry& source,
		const std::unordered_map<entt::entity, entt::entity>& entityMap)
	{
		auto view = source.view<const T>();
		for (auto sourceEntity : view)
		{
			auto it = entityMap.find(sourceEntity);
			if (it != entityMap.end())
			{
				destination.emplace_or_replace<T>(it->second, view.template get<const T>(sourceEntity));
			}
		}
	}

	template<typename T>
	void ComponentRegistry::CopyOneOf(entt::registry& registry, entt::entity source, entt::entity destination)
	{
		if (registry.has<T>(source))
		{
			// Copy first: emplacing can reallocate the pool the source lives in.
			T copy = registry.get<T>(source);
			registry.emplace_or_replace<T>(destination, std::move(copy));
		}
	}

	template<typename T>
	void ComponentRegistry::RegisterEngineCopyOnly(const std::string& name)
	{
		EngineComponentInfo info;
		info.Name = name;
		info.CppType = typeid(T);
		info.Has = [](const Entity& entity) -> bool
		{
			return entity.HasComponent<T>();
		};
		info.CopyAll = &CopyAllOf<T>;
		info.CopyOne = &CopyOneOf<T>;
		AddEngine(std::move(info));
	}

	template<typename T, void (*Save)(YAML::Emitter&, const T&), void (*Load)(const YAML::Node&, T&)>
	void ComponentRegistry::RegisterEngine(const std::string& name)
	{
		EngineComponentInfo info;
		info.Name = name;
		info.CppType = typeid(T);
		info.Has = [](const Entity& entity) -> bool
		{
			return entity.HasComponent<T>();
		};
		info.Save = [](YAML::Emitter& out, const Entity& entity)
		{
			Save(out, entity.GetComponent<T>());
		};
		info.Load = [](const YAML::Node& node, Entity& entity)
		{
			Load(node, entity.AddComponent<T>());
		};
		info.Remove = [](Entity& entity)
		{
			entity.RemoveComponent<T>();
		};
		info.CopyAll = &CopyAllOf<T>;
		info.CopyOne = &CopyOneOf<T>;
		AddEngine(std::move(info));
	}

	template<typename T>
	void ComponentRegistry::Register(const std::string& name, const std::string& displayName, std::vector<std::string> formerNames)
	{
		static_assert(std::is_default_constructible_v<T> && std::is_copy_constructible_v<T>,
			"An HY_COMPONENT must be default-constructible and copyable");
		ComponentTypeInfo info;
		info.Name = name;
		info.DisplayName = displayName;
		info.FormerNames = std::move(formerNames);
		info.CppType = typeid(T);
		info.Type = MakeDataValueType<T>();
		info.Has = [](const Entity& entity) -> bool
		{
			return entity.HasComponent<T>();
		};
		info.Get = [](Entity& entity) -> void*
		{
			return entity.TryGetComponent<T>();
		};
		info.Add = [](Entity& entity) -> void*
		{
			if (entity.HasComponent<T>())
			{
				entity.RemoveComponent<T>();
			}
			return &entity.AddComponent<T>();
		};
		info.Remove = [](Entity& entity)
		{
			if (entity.HasComponent<T>())
			{
				entity.RemoveComponent<T>();
			}
		};
		info.CopyAll = &CopyAllOf<T>;
		info.CopyOne = &CopyOneOf<T>;
		Add(std::move(info));
	}
}
