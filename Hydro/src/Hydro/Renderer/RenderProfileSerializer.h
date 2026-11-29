#pragma once
#include "Hydro/Renderer/RenderProfile.h"
#include "Hydro/Utils/YAMLConversions.h"

#include <filesystem>

namespace Hydro
{
	class RenderProfileSerializer
	{
	public:
		static constexpr const char* FileExtension = ".hyrender";

		// A new file gets a handle; an existing one keeps its own.
		static bool Serialize(const std::filesystem::path& filepath, const RenderProfileData& data);
		static bool Deserialize(const std::filesystem::path& filepath, RenderProfileData& data);

		// Missing fields keep their defaults; a read environment map has Override on.
		static void SerializeEnvironment(YAML::Emitter& out, const SceneEnvironment& environment);
		static SceneEnvironment DeserializeEnvironment(const YAML::Node& node);
		static void SerializePostProcess(YAML::Emitter& out, const ScenePostProcess& postProcess);
		static ScenePostProcess DeserializePostProcess(const YAML::Node& node);

		// An unknown name reads as Scene.
		static const char* LookSourceToString(RenderLookSource source);
		static RenderLookSource LookSourceFromString(const std::string& name);
	};
}
