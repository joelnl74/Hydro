#pragma once
#include "Hydro/Asset/Asset.h"
#include "Hydro/Core/Base.h"
#include "Hydro/Utils/YAMLConversions.h"

#include <filesystem>
#include <string>
#include <vector>

namespace Hydro
{
	// Immutable after loading; instantiating never touches the disk.
	class Prefab : public Asset
	{
	public:
		Prefab(const Prefab&) = delete;
		Prefab& operator=(const Prefab&) = delete;

		// Null (logged) on failure.
		static Ref<Prefab> LoadUncached(const std::filesystem::path& path);

		static AssetType GetStaticType() { return AssetType::Prefab; }
		AssetType GetType() const override { return GetStaticType(); }

		// The root entity's tag.
		const std::string& GetName() const { return m_Name; }
		// As EntitySerializer::Serialize wrote them, root first, depth-first.
		const std::vector<YAML::Node>& GetEntityNodes() const { return m_Entities; }

	private:
		Prefab() = default;

		std::string m_Name;
		std::vector<YAML::Node> m_Entities;
	};
}
