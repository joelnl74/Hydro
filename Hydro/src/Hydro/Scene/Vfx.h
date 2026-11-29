#pragma once
#include "Hydro/Asset/Asset.h"
#include "Hydro/Scene/Entity.h"

#include <glm/glm.hpp>

namespace Hydro
{
	class Scene;

	// Load the prefab once in OnCreate (AssetManager::GetAsset<Prefab>): Vfx::Play never reads the disk.
	class Vfx
	{
	public:
		// A one-shot that destroys itself when done, so use a non-looping emitter. An unloaded prefab logs once and returns {}.
		static Entity Play(Scene& scene, AssetHandle effect, const glm::vec3& position);
	};
}
