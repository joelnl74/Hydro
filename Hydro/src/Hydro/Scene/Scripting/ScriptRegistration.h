#pragma once

#include "ScriptTypeInfo.h"

#include "Hydro/Core/Assert.h"
#include "Hydro/Scene/ComponentRef.h"
#include "Hydro/Scene/EntityRef.h"

#include <string>
#include <type_traits>

namespace Hydro
{
	class ScriptableEntity;

	template<typename>
	inline constexpr bool ScriptAlwaysFalse = false;

	template<typename Field>
	constexpr ScriptPropertyType GetScriptPropertyType()
	{
		if constexpr (std::is_same_v<Field, bool>)
		{
			return ScriptPropertyType::Bool;
		}
		else if constexpr (std::is_same_v<Field, int>)
		{
			return ScriptPropertyType::Int;
		}
		else if constexpr (std::is_same_v<Field, float>)
		{
			return ScriptPropertyType::Float;
		}
		else if constexpr (std::is_same_v<Field, glm::vec2>)
		{
			return ScriptPropertyType::Vec2;
		}
		else if constexpr (std::is_same_v<Field, glm::vec3>)
		{
			return ScriptPropertyType::Vec3;
		}
		else if constexpr (std::is_same_v<Field, glm::vec4>)
		{
			return ScriptPropertyType::Vec4;
		}
		else if constexpr (std::is_same_v<Field, std::string>)
		{
			return ScriptPropertyType::String;
		}
		else if constexpr (std::is_same_v<Field, AssetHandle>)
		{
			return ScriptPropertyType::Asset;
		}
		else if constexpr (std::is_same_v<Field, DataRowRef>)
		{
			return ScriptPropertyType::RowRef;
		}
		else if constexpr (std::is_same_v<Field, EntityRef> || IsComponentRef<Field>::value)
		{
			return ScriptPropertyType::EntityRef;
		}
		else if constexpr (std::is_enum_v<Field> || DataIsList<Field>::value || DataIsStruct<Field>)
		{
			// An HY_ENUM, an HY_DATA struct or a std::vector: a ScriptDataValue (MakeDataValueType checks the rest).
			return ScriptPropertyType::Data;
		}
		else
		{
			static_assert(
				ScriptAlwaysFalse<Field>,
				"Unsupported script property type: bool, int, float, glm::vec2/3/4, std::string, AssetHandle, DataRowRef, EntityRef, "
				"ComponentRef<T>, an HY_ENUM enum class, an HY_DATA struct or a std::vector of a data kind");
			return ScriptPropertyType::Float;
		}
	}

	template<typename Field>
	UUID ReferenceIdOf(const Field& field)
	{
		if constexpr (IsComponentRef<Field>::value)
		{
			return field.GetEntityRef().GetId();
		}
		else
		{
			return field.GetId();
		}
	}

	// The modifiers after .Property(...) change the property added last.
	template<typename T>
	class ScriptRegistration
	{
	public:
		explicit ScriptRegistration(
			ScriptTypeInfo& typeInfo)
			: m_TypeInfo(typeInfo)
		{
		}

		// Manual registration: the label is the name.
		template<typename Field>
		ScriptRegistration& Property(
			const std::string& name,
			Field T::* member)
		{
			return Property(
				name,
				name,
				member);
		}

		template<typename Field>
		ScriptRegistration& Property(
			const std::string& name,
			const std::string& displayName,
			Field T::* member)
		{
			ScriptProperty property;

			property.Name = name;
			property.DisplayName = displayName;
			property.Type = GetScriptPropertyType<Field>();

			// References: the value is an EntityRef; the field gets it with its script's scene.
			if constexpr (std::is_same_v<Field, EntityRef> || IsComponentRef<Field>::value)
			{
				property.DefaultValue = EntityRef(ReferenceIdOf(m_DefaultInstance.*member));
				if constexpr (IsComponentRef<Field>::value)
				{
					property.AcceptsEntity = [](const Entity& entity) -> bool
					{
						return entity.HasComponent<typename Field::Target>();
					};
				}

				property.Apply =
					[member](
						ScriptableEntity& base,
						const ScriptPropertyValue& value)
				{
					const EntityRef* saved = std::get_if<EntityRef>(&value);
					if (saved == nullptr)
					{
						return;
					}
					T& script = static_cast<T&>(base);
					EntityRef reference(saved->GetId(), script.GetEntity().GetScene());
					if constexpr (IsComponentRef<Field>::value)
					{
						script.*member = Field(reference);
					}
					else
					{
						script.*member = reference;
					}
				};

				property.Read =
					[member](
						const ScriptableEntity& base) -> ScriptPropertyValue
				{
					const T& script = static_cast<const T&>(base);
					return ScriptPropertyValue(EntityRef(ReferenceIdOf(script.*member)));
				};
			}
			else if constexpr (GetScriptPropertyType<Field>() == ScriptPropertyType::Data)
			{
				// An owned copy of the C++ value; EntityRefs inside get the script's scene when applied.
				property.DefaultValue = ScriptDataValue::Make(m_DefaultInstance.*member);

				property.Apply =
					[member](
						ScriptableEntity& base,
						const ScriptPropertyValue& value)
				{
					const ScriptDataValue* saved = std::get_if<ScriptDataValue>(&value);
					const Field* typed = saved != nullptr ? saved->As<Field>() : nullptr;
					if (typed == nullptr)
					{
						return;
					}
					T& script = static_cast<T&>(base);
					script.*member = *typed;
					Scene* scene = script.GetEntity().GetScene();
					ForEachEntityRef(GetScriptDataOps<Field>().Type, &(script.*member), [scene](EntityRef& reference)
					{
						reference.SetScene(scene);
					});
				};

				property.Read =
					[member](
						const ScriptableEntity& base) -> ScriptPropertyValue
				{
					const T& script = static_cast<const T&>(base);
					return ScriptPropertyValue(ScriptDataValue::Make(script.*member));
				};
			}
			else
			{
				property.DefaultValue = m_DefaultInstance.*member;

				property.Apply =
					[member](
						ScriptableEntity& base,
						const ScriptPropertyValue& value)
				{
					T& script =
						static_cast<T&>(base);

					const Field* typedValue =
						std::get_if<Field>(&value);

					if (typedValue != nullptr)
					{
						script.*member =
							*typedValue;
					}
				};

				property.Read =
					[member](
						const ScriptableEntity& base) -> ScriptPropertyValue
				{
					const T& script =
						static_cast<const T&>(base);

					return ScriptPropertyValue(script.*member);
				};
			}

			m_TypeInfo.Properties.push_back(
				std::move(property));

			return *this;
		}

		// Clamped to [min, max] when the field is left.
		ScriptRegistration& Range(float min, float max)
		{
			ScriptProperty& property = Last();
			property.Min = min;
			property.Max = max;
			return *this;
		}

		ScriptRegistration& Min(float min)
		{
			Last().Min = min;
			return *this;
		}

		ScriptRegistration& Max(float max)
		{
			Last().Max = max;
			return *this;
		}

		ScriptRegistration& Tooltip(const std::string& text)
		{
			Last().Tooltip = text;
			return *this;
		}

		ScriptRegistration& Color()
		{
			ScriptProperty& property = Last();
			HY_CORE_ASSERT(property.Type == ScriptPropertyType::Vec3 || property.Type == ScriptPropertyType::Vec4
				|| property.Type == ScriptPropertyType::Data,
				"Color() is for glm::vec3 / glm::vec4 properties (or a list of them)");
			property.IsColor = true;
			return *this;
		}

		ScriptRegistration& AssetFilter(AssetType type)
		{
			ScriptProperty& property = Last();
			HY_CORE_ASSERT(property.Type == ScriptPropertyType::Asset || property.Type == ScriptPropertyType::Data,
				"AssetFilter() is for AssetHandle properties (or a list of them)");
			property.AssetFilter = type;
			return *this;
		}

		ScriptRegistration& DataTypeFilter(const std::string& typeName)
		{
			ScriptProperty& property = Last();
			HY_CORE_ASSERT(property.Type == ScriptPropertyType::Asset || property.Type == ScriptPropertyType::RowRef
				|| property.Type == ScriptPropertyType::Data,
				"DataTypeFilter() is for AssetHandle and DataRowRef properties (or a list of them)");
			property.DataTypeFilter = typeName;
			return *this;
		}

		ScriptRegistration& ReadOnly()
		{
			Last().ReadOnly = true;
			return *this;
		}

		ScriptRegistration& Hidden()
		{
			Last().HideInInspector = true;
			return *this;
		}

		ScriptRegistration& Required()
		{
			ScriptProperty& property = Last();
			HY_CORE_ASSERT(property.Type == ScriptPropertyType::Asset || property.Type == ScriptPropertyType::RowRef
				|| property.Type == ScriptPropertyType::EntityRef,
				"Required() is for AssetHandle, DataRowRef, EntityRef and ComponentRef<T> properties");
			property.Required = true;
			return *this;
		}

		ScriptRegistration& TargetType(const std::string& typeName)
		{
			ScriptProperty& property = Last();
			HY_CORE_ASSERT(property.Type == ScriptPropertyType::EntityRef, "TargetType() is for EntityRef / ComponentRef<T> properties");
			property.TargetType = typeName;
			return *this;
		}

		ScriptRegistration& DrawsGizmos()
		{
			m_TypeInfo.DrawsGizmos = true;
			return *this;
		}

		// Call once per name.
		ScriptRegistration& FormerName(const std::string& name)
		{
			Last().FormerNames.push_back(name);
			return *this;
		}

	private:
		ScriptProperty& Last()
		{
			HY_CORE_ASSERT(m_TypeInfo.Properties.empty() == false, "Call Property(...) before its modifiers");
			return m_TypeInfo.Properties.back();
		}

		ScriptTypeInfo& m_TypeInfo;

		// The defaults come from the field initialisers of a default-constructed script.
		T m_DefaultInstance{};
	};
}
