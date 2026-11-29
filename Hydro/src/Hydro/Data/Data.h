#pragma once

#include "Hydro/Asset/Asset.h"
#include "Hydro/Core/Assert.h"
#include "Hydro/Core/Base.h"
#include "Hydro/Data/DataRecord.h"
#include "Hydro/Data/DataReport.h"
#include "Hydro/Data/DataRowRef.h"
#include "Hydro/Data/DataType.h"

#include <cstddef>
#include <map>
#include <string>
#include <typeindex>
#include <utility>

namespace Hydro
{
	class DefinitionAsset;
	class DataTableAsset;

	// Keeps its asset alive but shows old data after a reload: keep the AssetHandle or DataRowRef and look it up again.
	template<typename T>
	class DataView
	{
	public:
		DataView() = default;
		DataView(Ref<Asset> owner, const T* value)
			: m_Owner(std::move(owner)), m_Value(value)
		{
		}

		// False for handle 0, an empty row reference, or a missing or mistyped asset, table or row (warned once).
		bool IsValid() const { return m_Value != nullptr; }
		const T* Get() const { return m_Value; }

		const T& operator*() const
		{
			HY_CORE_ASSERT(m_Value != nullptr, "DataView: check IsValid() before reading");
			return *m_Value;
		}

		const T* operator->() const
		{
			HY_CORE_ASSERT(m_Value != nullptr, "DataView: check IsValid() before reading");
			return m_Value;
		}

	private:
		Ref<Asset> m_Owner;
		const T* m_Value = nullptr;
	};

	// Like DataView: shows old data after a reload.
	template<typename T>
	class DataTableView
	{
	public:
		using RowMap = std::map<std::string, DataRecord>;

		class Iterator
		{
		public:
			explicit Iterator(typename RowMap::const_iterator it)
				: m_It(it)
			{
			}

			// for (const auto& [id, row] : table.Rows())
			std::pair<const std::string&, const T&> operator*() const
			{
				return { m_It->first, *m_It->second.template As<T>() };
			}

			Iterator& operator++()
			{
				++m_It;
				return *this;
			}

			bool operator==(const Iterator& other) const { return m_It == other.m_It; }
			bool operator!=(const Iterator& other) const { return m_It != other.m_It; }

		private:
			typename RowMap::const_iterator m_It;
		};

		class RowRange
		{
		public:
			explicit RowRange(const RowMap* rows)
				: m_Rows(rows)
			{
			}

			Iterator begin() const { return Iterator(m_Rows != nullptr ? m_Rows->begin() : s_Empty.begin()); }
			Iterator end() const { return Iterator(m_Rows != nullptr ? m_Rows->end() : s_Empty.end()); }

		private:
			const RowMap* m_Rows = nullptr;
			static inline const RowMap s_Empty;
		};

		DataTableView() = default;
		DataTableView(Ref<Asset> owner, const RowMap* rows)
			: m_Owner(std::move(owner)), m_Rows(rows)
		{
		}

		bool IsValid() const { return m_Rows != nullptr; }
		AssetHandle GetHandle() const { return m_Owner != nullptr ? m_Owner->GetHandle() : AssetHandle(0); }
		size_t GetRowCount() const { return m_Rows != nullptr ? m_Rows->size() : 0; }

		const T* FindRow(const std::string& id) const
		{
			if (m_Rows == nullptr)
			{
				return nullptr;
			}
			auto it = m_Rows->find(id);
			return it == m_Rows->end() ? nullptr : it->second.template As<T>();
		}

		DataRowRef MakeRef(const std::string& id) const { return DataRowRef{ GetHandle(), id }; }

		RowRange Rows() const { return RowRange(m_Rows); }

	private:
		Ref<Asset> m_Owner;
		const RowMap* m_Rows = nullptr;
	};

	// Never keep a view between frames: keep the AssetHandle or DataRowRef and ask again; edits show on the next call.
	class Data
	{
	public:
		template<typename T>
		static DataView<T> Get(AssetHandle definition)
		{
			Ref<Asset> owner;
			const void* value = FindDefinition(definition, typeid(T), owner);
			return DataView<T>(std::move(owner), static_cast<const T*>(value));
		}

		template<typename T>
		static DataView<T> GetRow(const DataRowRef& row)
		{
			Ref<Asset> owner;
			const void* value = FindRow(row, typeid(T), owner);
			return DataView<T>(std::move(owner), static_cast<const T*>(value));
		}

		template<typename T>
		static DataTableView<T> GetTable(AssetHandle table)
		{
			Ref<Asset> owner;
			const std::map<std::string, DataRecord>* rows = FindTable(table, typeid(T), owner);
			return DataTableView<T>(std::move(owner), rows);
		}

		static Ref<DefinitionAsset> GetDefinitionAsset(AssetHandle handle);
		static Ref<DataTableAsset> GetTableAsset(AssetHandle handle);
		static const DataTypeInfo* GetDataType(AssetHandle handle);

		// Loads what it refers to.
		static DataReport Validate(AssetHandle handle);

	private:
		static const void* FindDefinition(AssetHandle handle, std::type_index cppType, Ref<Asset>& owner);
		static const void* FindRow(const DataRowRef& row, std::type_index cppType, Ref<Asset>& owner);
		static const std::map<std::string, DataRecord>* FindTable(AssetHandle handle, std::type_index cppType, Ref<Asset>& owner);
	};
}
