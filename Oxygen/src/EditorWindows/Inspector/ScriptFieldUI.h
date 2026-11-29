#pragma once
#include <Hydro/Scene/Entity.h>
#include <Hydro/Scene/EntityRef.h>
#include <Hydro/Scene/Scripting/ScriptProperty.h>

namespace Hydro
{
	class ScriptFieldUI
	{
	public:
		// `value` must hold the property's type; `owner` is the script's entity.
		static bool PropertyField(const ScriptProperty& property, ScriptPropertyValue& value, Entity owner);
		// Also draws the entries of a list of entities.
		static bool EntityRefWidget(Entity owner, const ScriptProperty& property, EntityRef& reference);
	};
}
