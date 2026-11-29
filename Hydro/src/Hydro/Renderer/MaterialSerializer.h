#pragma once
#include "Hydro/Renderer/Material.h"
#include "Hydro/Utils/YAMLConversions.h"

#include <filesystem>

namespace Hydro
{
	// A mesh slot saves the same fields inline (without Type).
	class MaterialSerializer
	{
	public:
		static constexpr const char* FileExtension = ".hymat";

		// A new file gets a handle; an existing one keeps its own.
		static bool Serialize(const std::filesystem::path& filepath, const MaterialData& data);
		static bool Deserialize(const std::filesystem::path& filepath, MaterialData& data);

		// Missing fields keep their defaults.
		static void SerializeData(YAML::Emitter& out, const MaterialData& data);
		static MaterialData DeserializeData(const YAML::Node& node);
	};
}
