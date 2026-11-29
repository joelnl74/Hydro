#pragma once

#include "Hydro/Asset/Asset.h"
#include "Hydro/Data/DataRowRef.h"
#include "Hydro/Scene/EntityRef.h"
#include "Hydro/Scene/Scripting/ScriptDataValue.h"

#include <glm/glm.hpp>

#include <cfloat>
#include <cstdint>
#include <functional>
#include <string>
#include <unordered_map>
#include <variant>

namespace Hydro
{
	class Entity;
	class ScriptableEntity;

	// The order matches ScriptPropertyValue's alternatives, so (size_t)type == value.index().
	enum class ScriptPropertyType : uint8_t
	{
		Bool,
		Int,
		Float,
		Vec2,
		Vec3,
		Vec4,
		String,
		Asset, // an AssetHandle (0 = none); ScriptProperty::AssetFilter says which kind of asset
		RowRef, // a DataRowRef (a data table's row); ScriptProperty::DataTypeFilter says the row type
		EntityRef, // an EntityRef or ComponentRef<T>: an entity's UUID; AcceptsEntity / TargetType say what it needs
		Data // a ScriptDataValue (HY_ENUM, HY_DATA struct or std::vector), saved and drawn like a data field;
		     // Min / Max, IsColor, AssetFilter and DataTypeFilter apply to its elements
	};

	using ScriptPropertyValue =
		std::variant<
			bool,
			int,
			float,
			glm::vec2,
			glm::vec3,
			glm::vec4,
			std::string,
			AssetHandle,
			DataRowRef,
			EntityRef,
			ScriptDataValue>;

	using ScriptPropertyMap =
		std::unordered_map<
			std::string,
			ScriptPropertyValue>;

	const char* ScriptPropertyTypeToString(ScriptPropertyType type);

	inline bool ScriptPropertyHasType(const ScriptPropertyValue& value, ScriptPropertyType type)
	{
		return value.index() == (size_t)type;
	}

	struct ScriptProperty
	{
		// The saved key. Rename it only with a former name.
		std::string Name;
		// Old keys, read when the scene has nothing under Name. Delete once every file is saved.
		std::vector<std::string> FormerNames;
		std::string DisplayName;

		ScriptPropertyType Type =
			ScriptPropertyType::Float;

		ScriptPropertyValue DefaultValue =
			0.0f;

		std::string Tooltip;
		float Min = -FLT_MAX; // Int, Float and each vector component: clamped when the field is left
		float Max = FLT_MAX;
		bool IsColor = false;         // Vec3 / Vec4 edited as a colour
		AssetType AssetFilter = AssetType::None; // Asset: which assets the picker lists
		std::string DataTypeFilter;   // Asset of a Definition / DataTable: the HY_DATA type it holds; RowRef: the row type
		bool ReadOnly = false;        // shown, not editable (runtime state a script writes)
		bool HideInInspector = false; // saved and applied, not shown
		// Asset, RowRef, EntityRef: the inspector and validation flag an empty or broken one; code still checks Get() for nullptr.
		bool Required = false;
		// ComponentRef<T>: T's name. Unset for a plain EntityRef.
		std::string TargetType;
		std::function<bool(const Entity&)> AcceptsEntity;

		std::function<void(
			ScriptableEntity&,
			const ScriptPropertyValue&)>
			Apply;

		// So the inspector can show what the running script has now.
		std::function<ScriptPropertyValue(
			const ScriptableEntity&)>
			Read;
	};
}
