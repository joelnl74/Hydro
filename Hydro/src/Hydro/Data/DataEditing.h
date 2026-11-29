#pragma once

#include "Hydro/Data/DataSerializer.h"
#include "Hydro/Data/DataType.h"

#include <cstddef>
#include <string>

namespace Hydro
{
	// Nothing here writes files; the caller saves.
	class DataEditing
	{
	public:
		// Struct entries' kept values ("Lines[2]") move with their entry; the field's own unreadable value is dropped.
		static void InsertListEntry(const DataValueType& listType, void* list, DataKeptValues& kept, const std::string& fieldName,
			size_t index);
		static void RemoveListEntry(const DataValueType& listType, void* list, DataKeptValues& kept, const std::string& fieldName,
			size_t index);
		static void SwapListEntries(const DataValueType& listType, void* list, DataKeptValues& kept, const std::string& fieldName,
			size_t first, size_t second);

		// Returns the new row's ID ("NewItem", "NewItem2", ...).
		static std::string AddRow(DataTableData& table);
		// Returns the copy's ID ("PotionCopy", "PotionCopy2"); empty when there is no such row.
		static std::string DuplicateRow(DataTableData& table, const std::string& id);
		static bool RemoveRow(DataTableData& table, const std::string& id);
		// References to the old ID then show as missing. False, with why in `problem`, when `newId` is invalid or taken.
		static bool ChangeRowId(DataTableData& table, const std::string& id, const std::string& newId, std::string& problem);
		// Empty when `newId` is fine. `currentId` may be empty for a new row.
		static std::string CheckRowId(const DataTableData& table, const std::string& currentId, const std::string& newId);
		// `base`, else `base` + the first free number from 2.
		static std::string MakeFreeRowId(const DataTableData& table, const std::string& base);

		// The row's display field when set, else its ID.
		static std::string GetRowLabel(const DataRecord& record, const std::string& id);
	};
}
