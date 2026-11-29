#pragma once
#include "Hydro/Core/UUID.h"
#include "SceneHierarchy.h"

#include <entt.hpp>

#include <cstdint>
#include <unordered_map>
#include <vector>

namespace Hydro
{
	class Entity;
	class Scene;

	class SceneGraph
	{
	public:
		explicit SceneGraph(Scene& scene);
		~SceneGraph();
		SceneGraph(const SceneGraph&) = delete;
		SceneGraph& operator=(const SceneGraph&) = delete;

		// Last in the list, as a root.
		void Add(entt::entity handle);
		// Its children are handled by the caller.
		void Remove(entt::entity handle);
		// For changes made outside the graph (copies remapped their parents).
		void MarkDirty() { m_Dirty = true; }

		// Scans the registry only after an IDComponent came or went, so per-row calls stay cheap.
		const std::vector<entt::entity>& GetOrder();
		// GetList, GetLayout and IsListed are as of the last call.
		void Ensure();
		const std::vector<entt::entity>& GetList() const { return m_List; }
		const SceneHierarchy& GetLayout() const { return m_Layout; }
		bool IsListed(entt::entity handle) const { return m_Index.find(handle) != m_Index.end(); }
		// -1 when it isn't listed.
		int32_t GetIndex(entt::entity handle);

		bool SetParent(Entity child, Entity parent, bool keepWorldTransform);
		void MoveEntity(Entity entity, Entity target, bool placeAfter);
		// `insertAt` is an index from before the move.
		void MoveSubtree(size_t index, size_t insertAt);
		Entity GetParent(Entity entity);
		void GetChildren(Entity entity, std::vector<Entity>& children);
		bool HasChildren(Entity entity);
		void GetSubtree(Entity entity, std::vector<Entity>& subtree);
		bool IsAncestorOf(Entity ancestor, Entity entity);
		uint32_t GetDepth(Entity entity);

		void Repair();
		bool Validate();
		// Debug builds: Validate. Release: nothing.
		void CheckAfterEdit();

	private:
		std::vector<SceneHierarchy::Node> MakeNodes();
		// Parent 0 removes the RelationshipComponent; nothing moves in the list.
		void SetParentUUID(entt::entity handle, UUID parent);
		void OnIDComponentChanged(entt::registry& registry, entt::entity handle);

	private:
		Scene& m_Scene;
		std::vector<entt::entity> m_List;
		// Rebuilt with m_Index on first use after a change (m_Dirty).
		SceneHierarchy m_Layout;
		std::unordered_map<entt::entity, uint32_t> m_Index;
		bool m_Dirty = true;
		bool m_ListStale = true;
	};
}
