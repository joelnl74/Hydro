#pragma once
#include "EditorCommand.h"

#include <Hydro/Scene/Entity.h>
#include <Hydro/Scene/Scene.h>

#include <cstdint>
#include <string>
#include <unordered_set>
#include <vector>

namespace Hydro
{
	struct EntityState
	{
		UUID Id = UUID(0);
		bool Exists = false;
		std::string Components;
		UUID Parent = UUID(0);
		uint32_t SiblingIndex = 0; // among the parent's children, or among the roots
		uint32_t Depth = 0;        // only orders the restore (parents first)

		static EntityState Capture(Scene& scene, UUID id);
		static std::string SerializeComponents(Entity entity);

		bool operator==(const EntityState& other) const
		{
			return Id == other.Id && Exists == other.Exists && Components == other.Components && Parent == other.Parent
				&& SiblingIndex == other.SiblingIndex;
		}
		bool operator!=(const EntityState& other) const { return (*this == other) == false; }
	};

	// Undo applies the before states, redo the after states: covers edits, create, delete, duplicate, move and reparent.
	class SceneEditCommand : public EditorCommand
	{
	public:
		SceneEditCommand(const Ref<Scene>& scene, std::string name, std::vector<EntityState> before, std::vector<EntityState> after,
			UUID selectionBefore, UUID selectionAfter);

		// Nothing changed: don't push it.
		bool IsEmpty() const { return m_Before == m_After; }

		void Undo() override { Apply(*m_Scene, m_Before); }
		void Redo() override { Apply(*m_Scene, m_After); }
		const char* GetName() const override { return m_Name.c_str(); }
		size_t GetMemorySize() const override;
		bool HasSelection() const override { return true; }
		UUID GetSelection(bool afterEdit) const override { return afterEdit ? m_SelectionAfter : m_SelectionBefore; }

		static void Apply(Scene& scene, const std::vector<EntityState>& states);

	private:
		static void Place(Scene& scene, Entity entity, const EntityState& state);

	private:
		Ref<Scene> m_Scene;
		std::string m_Name;
		std::vector<EntityState> m_Before;
		std::vector<EntityState> m_After;
		UUID m_SelectionBefore = UUID(0);
		UUID m_SelectionAfter = UUID(0);
	};

	// Entities that appeared since the scope began count as created. Without a scene (while playing) it records nothing.
	class SceneEditScope
	{
	public:
		SceneEditScope(const Ref<Scene>& scene, std::string name, UUID selectionBefore);

		// With `subtree`, its descendants too.
		void Capture(Entity entity, bool subtree = true);
		// Null when nothing changed.
		Scope<SceneEditCommand> Finish(UUID selectionAfter);

	private:
		void Add(UUID id, bool existedBefore);

	private:
		Ref<Scene> m_Scene;
		std::string m_Name;
		UUID m_SelectionBefore = UUID(0);
		std::vector<EntityState> m_Before;
		std::unordered_set<uint64_t> m_Ids;
		std::unordered_set<uint64_t> m_Existing; // every entity when the scope began
	};
}
