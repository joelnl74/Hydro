#pragma once

#include "Hydro/Data/DataRecord.h"
#include "Hydro/Data/DataReport.h"
#include "Hydro/Data/DataType.h"

#include <string>

namespace YAML
{
	class Node;
}

namespace Hydro
{
	struct DataReadContext
	{
		DataReport* Report = nullptr;
		std::string Row;
		// Duplicate keys or a row that isn't a map: writing would lose or merge something, so the file is read-only.
		bool StructureBroken = false;
		// Value problems are reported by CheckRecord, not while loading; it re-reads the kept value with this on to say why.
		bool ReportValues = false;
		// A record keeps what it can't read (DataKeptValues); a value read on its own (ReadValue) doesn't.
		bool KeepsValues = true;
	};

	class DataReader
	{
	public:
		// False when unreadable (reported): the caller keeps the file's value and the field its default.
		static bool ReadValue(const YAML::Node& node, const DataValueType& valueType, void* value, DataKeptValues& kept,
			const std::string& keptKey, const std::string& path, DataReadContext& context);
		static void ReadStruct(const YAML::Node& node, const DataTypeInfo& type, void* object, DataKeptValues& kept,
			const std::string& path, DataReadContext& context);
	};
}
