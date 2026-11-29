#pragma once

#include "Hydro/Asset/Asset.h"
#include "Hydro/Data/DataRowRef.h"
#include "Hydro/Scene/EntityRef.h"

#include <glm/glm.hpp>

#include <cfloat>
#include <cstdint>
#include <functional>
#include <string>
#include <type_traits>
#include <typeindex>
#include <vector>

namespace Hydro
{
	// EntityRef is for script properties only: a definition has no scene.
	enum class DataFieldKind : uint8_t
	{
		Bool,
		Int,
		Float,
		Vec2,
		Vec3,
		Vec4,
		String,
		Asset,  // an AssetHandle (0 = none); DataField::AssetFilter says which kind of asset
		Enum,   // an HY_ENUM enum class, saved by the enumerator's name
		Struct, // an HY_DATA struct, saved as a nested map
		List,   // a std::vector of any other kind (not of lists), saved as a sequence
		RowRef, // a DataRowRef; DataField::DataTypeFilter names the table's row type
		EntityRef // an EntityRef (scripts only), saved as the entity's UUID
	};

	const char* DataFieldKindToString(DataFieldKind kind);

	struct DataListOps;
	struct DataValueType;

	void ForEachEntityRef(const DataValueType& type, void* value, const std::function<void(EntityRef&)>& visit);

	struct DataValueType
	{
		DataFieldKind Kind = DataFieldKind::Int;

		// Enum: the enum; Struct: the struct (both looked up in the DataTypeRegistry); List: the std::vector.
		std::type_index CppType = typeid(void);

		// Enum: the value as a number, whatever the enum's underlying type is.
		int64_t (*ReadEnum)(const void* value) = nullptr;
		void (*WriteEnum)(void* value, int64_t number) = nullptr;

		const DataListOps* List = nullptr;
	};

	struct DataListOps
	{
		DataValueType Element;

		size_t (*Size)(const void* list) = nullptr;
		void* (*At)(void* list, size_t index) = nullptr;
		const void* (*AtConst)(const void* list, size_t index) = nullptr;
		void (*Resize)(void* list, size_t size) = nullptr;
		void (*Insert)(void* list, size_t index) = nullptr; // a default value before `index` (index == size appends)
		void (*Erase)(void* list, size_t index) = nullptr;
		void (*Swap)(void* list, size_t first, size_t second) = nullptr;
		void (*Assign)(void* destination, const void* source) = nullptr;
	};

	struct DataField
	{
		// The saved key. A renamed field's old key stays in files as an unknown key unless it is a FormerName.
		std::string Name;
		// Old keys read when the record has nothing under Name. Delete them once every file is saved.
		std::vector<std::string> FormerNames;
		std::string DisplayName;

		DataValueType Type;

		// For a List they apply to its elements.
		std::string Tooltip;
		float Min = -FLT_MAX; // Int, Float and each vector component: validation warns outside it, the inspector clamps
		float Max = FLT_MAX;
		bool IsColor = false;                    // Vec3 / Vec4 edited as a colour
		AssetType AssetFilter = AssetType::None;
		std::string DataTypeFilter;              // RowRef: the row type; Asset of a Definition / DataTable: its data type
		bool ReadOnly = false;
		bool HideInInspector = false;

		void* (*Access)(void* object) = nullptr;

		void* Get(void* object) const
		{
			return Access(object);
		}

		const void* Get(const void* object) const
		{
			return Access(const_cast<void*>(object));
		}

		bool HasRange() const
		{
			return Min != -FLT_MAX || Max != FLT_MAX;
		}
	};

	// Instances are made, copied and freed only through these functions: data types hold strings, lists and structs.
	struct DataTypeInfo
	{
		std::string Name;
		std::string DisplayName;
		std::type_index CppType = typeid(void);
		// Old type names: such a file loads as this type and saves with Name.
		std::vector<std::string> FormerNames;

		// Neither: a helper type used inside other types.
		bool CanBeDefinition = false;
		bool CanBeTable = false;

		// Empty = the row ID. Editor only.
		std::string DisplayField;

		// In declaration order, which is also the write order.
		std::vector<DataField> Fields;

		void* (*Construct)() = nullptr;
		void (*Destroy)(void* object) = nullptr;
		void (*Copy)(void* destination, const void* source) = nullptr;
		void (*Move)(void* destination, void* source) = nullptr;

		const DataField* FindField(const std::string& name) const;
		const DataField* FindFieldByFormerName(const std::string& name) const;

		bool IsCreatable() const
		{
			return CanBeDefinition || CanBeTable;
		}
	};

	struct DataEnumValue
	{
		std::string Name;
		int64_t Value = 0;
	};

	// Saved by enumerator name: reordering is safe, renaming is not.
	struct DataEnumInfo
	{
		std::string Name;
		std::type_index CppType = typeid(void);
		std::vector<DataEnumValue> Values;

		const char* FindName(int64_t value) const;
		bool FindValue(const std::string& name, int64_t& value) const;
	};

	template<typename>
	inline constexpr bool DataAlwaysFalse = false;

	template<typename T>
	struct DataIsList : std::false_type
	{
	};

	template<typename Element, typename Allocator>
	struct DataIsList<std::vector<Element, Allocator>> : std::true_type
	{
	};

	// Must be an HY_DATA struct.
	template<typename T>
	inline constexpr bool DataIsStruct =
		std::is_class_v<T> && std::is_same_v<T, std::string> == false && std::is_same_v<T, glm::vec2> == false &&
		std::is_same_v<T, glm::vec3> == false && std::is_same_v<T, glm::vec4> == false &&
		std::is_same_v<T, AssetHandle> == false && std::is_same_v<T, DataRowRef> == false &&
		std::is_same_v<T, EntityRef> == false && DataIsList<T>::value == false;

	template<typename T>
	DataValueType MakeDataValueType();

	template<typename List>
	const DataListOps& GetDataListOps()
	{
		using Element = typename List::value_type;
		static_assert(DataIsList<Element>::value == false,
			"Lists of lists are not supported in data types; wrap the inner list in an HY_DATA struct");

		static const DataListOps ops = []()
		{
			DataListOps result;
			result.Element = MakeDataValueType<Element>();
			result.Size = [](const void* list) -> size_t
			{
				return static_cast<const List*>(list)->size();
			};
			result.At = [](void* list, size_t index) -> void*
			{
				return &(*static_cast<List*>(list))[index];
			};
			result.AtConst = [](const void* list, size_t index) -> const void*
			{
				return &(*static_cast<const List*>(list))[index];
			};
			result.Resize = [](void* list, size_t size)
			{
				static_cast<List*>(list)->resize(size);
			};
			result.Insert = [](void* list, size_t index)
			{
				List& typed = *static_cast<List*>(list);
				typed.insert(typed.begin() + (std::ptrdiff_t)index, Element{});
			};
			result.Erase = [](void* list, size_t index)
			{
				List& typed = *static_cast<List*>(list);
				typed.erase(typed.begin() + (std::ptrdiff_t)index);
			};
			result.Swap = [](void* list, size_t first, size_t second)
			{
				List& typed = *static_cast<List*>(list);
				std::swap(typed[first], typed[second]);
			};
			result.Assign = [](void* destination, const void* source)
			{
				*static_cast<List*>(destination) = *static_cast<const List*>(source);
			};
			return result;
		}();
		return ops;
	}

	template<typename T>
	DataValueType MakeDataValueType()
	{
		DataValueType type;
		type.CppType = typeid(T);

		if constexpr (std::is_same_v<T, bool>)
		{
			type.Kind = DataFieldKind::Bool;
		}
		else if constexpr (std::is_same_v<T, int>)
		{
			type.Kind = DataFieldKind::Int;
		}
		else if constexpr (std::is_same_v<T, float>)
		{
			type.Kind = DataFieldKind::Float;
		}
		else if constexpr (std::is_same_v<T, glm::vec2>)
		{
			type.Kind = DataFieldKind::Vec2;
		}
		else if constexpr (std::is_same_v<T, glm::vec3>)
		{
			type.Kind = DataFieldKind::Vec3;
		}
		else if constexpr (std::is_same_v<T, glm::vec4>)
		{
			type.Kind = DataFieldKind::Vec4;
		}
		else if constexpr (std::is_same_v<T, std::string>)
		{
			type.Kind = DataFieldKind::String;
		}
		else if constexpr (std::is_same_v<T, AssetHandle>)
		{
			type.Kind = DataFieldKind::Asset;
		}
		else if constexpr (std::is_same_v<T, DataRowRef>)
		{
			type.Kind = DataFieldKind::RowRef;
		}
		else if constexpr (std::is_same_v<T, EntityRef>)
		{
			type.Kind = DataFieldKind::EntityRef;
		}
		else if constexpr (std::is_enum_v<T>)
		{
			type.Kind = DataFieldKind::Enum;
			type.ReadEnum = [](const void* value) -> int64_t
			{
				return (int64_t)*static_cast<const T*>(value);
			};
			type.WriteEnum = [](void* value, int64_t number)
			{
				*static_cast<T*>(value) = (T)number;
			};
		}
		else if constexpr (DataIsList<T>::value)
		{
			type.Kind = DataFieldKind::List;
			type.List = &GetDataListOps<T>();
		}
		else if constexpr (DataIsStruct<T>)
		{
			static_assert(std::is_default_constructible_v<T> && std::is_copy_assignable_v<T>,
				"A nested data struct must be default-constructible and copyable");
			type.Kind = DataFieldKind::Struct;
		}
		else
		{
			static_assert(DataAlwaysFalse<T>,
				"Unsupported data field type: bool, int, float, glm::vec2/3/4, std::string, AssetHandle, DataRowRef, "
				"EntityRef (script properties), an HY_ENUM enum class, an HY_DATA struct or a std::vector of one of these");
		}

		return type;
	}
}
