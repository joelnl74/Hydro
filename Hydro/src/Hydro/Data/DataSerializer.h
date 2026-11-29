#pragma once

#include "Hydro/Asset/Asset.h"
#include "Hydro/Data/DataRecord.h"
#include "Hydro/Data/DataReport.h"

#include <cstdint>
#include <map>
#include <string>

namespace YAML
{
	class Emitter;
	class Node;
}

namespace Hydro
{
	// A file with a newer version is read-only in this build.
	inline constexpr uint32_t DataFormatVersion = 1;

	struct DefinitionData
	{
		AssetHandle Handle = 0;
		uint32_t Version = DataFormatVersion;
		// Never written back: the file is newer than this build, or its structure is broken (duplicate keys).
		bool ReadOnly = false;
		DataRecord Values;
	};

	struct DataTableData
	{
		AssetHandle Handle = 0;
		uint32_t Version = DataFormatVersion;
		bool ReadOnly = false;
		const DataTypeInfo* RowType = nullptr;
		// Sorted by ID, which is also the write order; store order explicitly (a list of DataRowRef) where it matters.
		std::map<std::string, DataRecord> Rows;
	};

	// Unknown or unreadable values are kept and written back.
	class DataSerializer
	{
	public:
		static constexpr const char* DefinitionKey = "Definition";
		static constexpr const char* TableKey = "DataTable";

		// False when the text can't be used at all; problems with single values go into `report` and the rest is read.
		static bool ReadDefinition(const std::string& text, DefinitionData& data, DataReport& report, bool checkRecords = true);
		static bool ReadTable(const std::string& text, DataTableData& data, DataReport& report, bool checkRecords = true);

		// False, writing nothing, for read-only data.
		static bool WriteDefinition(const DefinitionData& data, std::string& text);
		static bool WriteTable(const DataTableData& data, std::string& text);

		// `row` is the row ID (empty for a definition).
		static void CheckRecord(const DataRecord& record, const std::string& row, bool isTableRow, DataReport& report);

		// A letter or '_', then letters, digits or '_'. PascalCase by convention (Potion, IronSword).
		static bool IsValidRowId(const std::string& id);

		// False when unreadable; a value read halfway keeps what was read.
		static bool ReadValue(const YAML::Node& node, const DataValueType& type, void* value, DataReport& report, const std::string& path);
		static void WriteValue(YAML::Emitter& out, const DataValueType& type, const void* value);
	};
}
