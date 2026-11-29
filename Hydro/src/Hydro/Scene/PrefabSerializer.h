#pragma once
#include "Entity.h"
#include "Hydro/Asset/Asset.h"
#include "Hydro/Core/Base.h"

#include <filesystem>

namespace Hydro
{
	class Prefab;

	class PrefabSerializer
	{
	public:
		static bool Save(Entity entity, const std::filesystem::path& filepath);

		// New UUIDs, links remapped. Returns the root: a scene root, or the last child of `parent`. Empty on failure.
		static Entity Instantiate(Scene& scene, const std::filesystem::path& filepath, Entity parent = {});
		// No file read, nothing logged: for spawning often.
		static Entity Instantiate(Scene& scene, const Prefab& prefab, Entity parent = {});
		// Logs and returns {} on failure.
		static Entity Instantiate(Scene& scene, AssetHandle prefab, Entity parent = {});

		// Instantiate without logging success, for tools that read prefabs often (thumbnails).
		static Entity Load(Scene& scene, const std::filesystem::path& filepath, Entity parent = {});

		static constexpr const char* FileExtension = ".hyprefab";
	};
}
