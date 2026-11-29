#pragma once
#include "Hydro/Scene/Scene.h"
#include "Hydro/Scene/Entity.h"
#include "Hydro/Core/Base.h"
#include "EditorContext.h"

#include <filesystem>
#include <functional>
#include <cstdint>
#include <string>
#include <vector>

namespace Hydro
{
	// Children keep their place in the world when reparented.
	class HierarchyWindow
	{
	public:
		explicit HierarchyWindow(EditorContext& context);
		~HierarchyWindow();
		void OnImguiAttach();
		void OnImguiRender(Ref<Scene> scene);

		// The editor frames the camera on it.
		std::function<void(Entity)> OnEntityFocus;

	private:
		// Applied after drawing: the list must not change mid-loop.
		struct PendingEdit
		{
			enum class Type : uint8_t { None = 0, MoveBefore, MoveAfter, MakeChild, MakeRoot, Duplicate, Delete, CreateChild,
				InstantiatePrefab };
			enum class Template : uint8_t { Empty = 0, Sprite, Light, UICanvas, UIPanel, UIImage, UIText, UIButton, UIList };

			Type Kind = Type::None;
			// The entity moved, duplicated or deleted
			Entity Subject;
			// The row it was dropped on, or the parent to create under (empty: a root)
			Entity Target;
			Template Create = Template::Empty;
			std::filesystem::path Prefab;

			static PendingEdit Of(Type kind, Entity subject, Entity target = {})
			{
				PendingEdit edit;
				edit.Kind = kind;
				edit.Subject = subject;
				edit.Target = target;
				return edit;
			}
			static PendingEdit Creating(Template kind, Entity parent)
			{
				PendingEdit edit = Of(Type::CreateChild, {}, parent);
				edit.Create = kind;
				return edit;
			}
			static PendingEdit Instantiating(const std::filesystem::path& path, Entity parent)
			{
				PendingEdit edit = Of(Type::InstantiatePrefab, {}, parent);
				edit.Prefab = path;
				return edit;
			}
		};

		struct Row
		{
			Entity Item;
			uint32_t Depth = 0;
			bool HasChildren = false;
		};

		// All matches while searching (flat), else the tree without the inside of folded rows.
		void CollectRows(Scene& scene, bool searching);
		void DrawRow(Scene& scene, const Row& row, bool searching);
		void DrawRowDropTarget(Scene& scene, Entity entity);
		void DrawRowContextMenu(Scene& scene, Entity entity);
		// As one undo step.
		void ApplyPendingEdit(Scene& scene);
		static const char* GetTemplateName(PendingEdit::Template kind);
		Entity CreateFromTemplate(Scene& scene, PendingEdit::Template kind, Entity parent);
		// An element without a canvas above it gets a new root canvas.
		Entity CreateUIFromTemplate(Scene& scene, PendingEdit::Template kind, Entity parent);
		void DrawCreateUIMenu(Entity parent);

		void SaveAsPrefab(Entity entity);
		// Case-insensitive; an empty search matches all.
		bool MatchesSearch(const std::string& name) const;

	private:
		EditorContext& m_Context;
		PendingEdit m_Pending;
		char m_SearchBuffer[128] = {};
		// Rebuilt every frame; a member so its memory is reused.
		std::vector<Row> m_Rows;
	};
}
