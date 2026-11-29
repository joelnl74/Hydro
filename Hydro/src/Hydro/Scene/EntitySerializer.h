#pragma once
#include "Entity.h"

#include "Hydro/Utils/YAMLConversions.h"

namespace Hydro
{
	class EntitySerializer
	{
	public:
		// Without includeParent its parent is left out (a prefab's root).
		static void Serialize(YAML::Emitter& out, Entity entity, bool includeParent = true);

		// keepUUID reuses the saved UUID (scenes); otherwise it gets a fresh one (prefab instances).
		static Entity Deserialize(const YAML::Node& entityNode, Scene& scene, bool keepUUID);

		// Removes the components the map hasn't. UUID, handle, parent and place in the hierarchy stay (the editor's undo).
		static void ReplaceComponents(const YAML::Node& entityNode, Entity entity);

	private:
		static void LoadComponents(const YAML::Node& entityNode, Entity entity, const std::string& name);
	};
}
