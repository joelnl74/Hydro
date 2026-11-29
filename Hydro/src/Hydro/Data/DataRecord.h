#pragma once

#include "Hydro/Data/DataType.h"

#include <yaml-cpp/yaml.h>

#include <map>
#include <string>
#include <typeinfo>

namespace Hydro
{
	// What the file had that the type couldn't take, kept so that loading and saving loses nothing.
	struct DataKeptValues
	{
		// Keys the type has no field for. Written after the fields.
		YAML::Node Unknown;
		// By field name. The field holds its default; the file keeps the old value until the field is edited (Forget).
		YAML::Node Unreadable;
		// The same for nested structs ("Reward") and list entries ("Lines[2]").
		std::map<std::string, DataKeptValues> Nested;

		DataKeptValues() = default;
		// Deep copies: YAML::Node copies would share their data.
		DataKeptValues(const DataKeptValues& other);
		DataKeptValues& operator=(const DataKeptValues& other);
		DataKeptValues(DataKeptValues&& other) = default;
		DataKeptValues& operator=(DataKeptValues&& other) = default;

		bool IsEmpty() const;
		// The field was set by hand: its unreadable value and everything kept under it go.
		void Forget(const std::string& fieldName);
		// Only the field's unreadable value goes: a changed list's entries keep what they kept.
		void ForgetUnreadable(const std::string& fieldName);
	};

	// Copies are deep (through the type's Copy function, never bytes).
	class DataRecord
	{
	public:
		DataRecord() = default;
		explicit DataRecord(const DataTypeInfo& type);
		~DataRecord();

		DataRecord(const DataRecord& other);
		DataRecord& operator=(const DataRecord& other);
		DataRecord(DataRecord&& other) noexcept;
		DataRecord& operator=(DataRecord&& other) noexcept;

		bool IsValid() const { return m_Instance != nullptr; }
		const DataTypeInfo* GetType() const { return m_Type; }

		void* Get() { return m_Instance; }
		const void* Get() const { return m_Instance; }

		// nullptr when it isn't a T.
		template<typename T>
		T* As()
		{
			return IsOfType(typeid(T)) ? static_cast<T*>(m_Instance) : nullptr;
		}

		template<typename T>
		const T* As() const
		{
			return IsOfType(typeid(T)) ? static_cast<const T*>(m_Instance) : nullptr;
		}

		DataKeptValues& GetKept() { return m_Kept; }
		const DataKeptValues& GetKept() const { return m_Kept; }

	private:
		bool IsOfType(const std::type_info& cppType) const;
		void Release();

		const DataTypeInfo* m_Type = nullptr;
		void* m_Instance = nullptr;
		DataKeptValues m_Kept;
	};
}
