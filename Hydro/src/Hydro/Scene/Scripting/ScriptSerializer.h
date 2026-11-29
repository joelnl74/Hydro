#pragma once

#include "Hydro/Scene/Scripting/ScriptableEntity.h"
#include "Hydro/Utils/YAMLConversions.h"

#include <string>

namespace Hydro
{
	// Former names are read into the current script or property; values no property reads are kept and written back.
	class ScriptSerializer
	{
	public:
		// `owner` names the entity in log messages.
		static void Write(YAML::Emitter& out, const NativeScriptComponent& scripts, const std::string& owner);

		static void Read(const YAML::Node& scriptsNode, NativeScriptComponent& scripts, const std::string& owner);

		// Read falls back to the property's default for a value of another kind.
		static void WriteValue(YAML::Emitter& out, const ScriptPropertyValue& value);
		static ScriptPropertyValue ReadValue(const YAML::Node& node, const ScriptProperty& property);
	};
}
