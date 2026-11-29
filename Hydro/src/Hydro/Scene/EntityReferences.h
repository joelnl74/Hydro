#pragma once
#include "Hydro/Core/UUID.h"
#include "Hydro/Scene/Entity.h"

#include <cstdint>
#include <functional>
#include <vector>

namespace Hydro
{
	class Scene;

	enum class EntityReferenceKind : uint8_t
	{
		Parent,        // RelationshipComponent::Parent: the hierarchy, not a use
		Component,     // an engine component's field (a button's neighbours, a scroll view's scrollbar)
		GameComponent, // an EntityRef in an HY_COMPONENT's fields
		Script         // a script's EntityRef / ComponentRef<T> property, or one inside a list or struct property
	};

	struct EntityReference
	{
		Entity Source;
		EntityReferenceKind Kind = EntityReferenceKind::Component;
		const char* Holder = "";
		const char* Field = nullptr;
	};

	// The one place that knows which fields hold an entity's UUID.
	class EntityReferences
	{
	public:
		// `visit` may change the UUID. Script references are the saved values, which a running instance is set from.
		using Visitor = std::function<void(UUID& id, const EntityReference& reference)>;
		static void ForEach(Entity entity, const Visitor& visit);

		// In hierarchy order. Children (Parent) aren't included.
		static std::vector<EntityReference> FindReferrers(Scene& scene, UUID target);
	};
}
