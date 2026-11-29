#pragma once
#include <Hydro/Asset/Asset.h>
#include <Hydro/Data/DataRecord.h>
#include <Hydro/Data/DataReport.h>
#include <Hydro/Data/DataRowRef.h>
#include <Hydro/Data/DataType.h>

#include <functional>
#include <string>

namespace Hydro
{
	// The caller saves when a draw returns true.
	class DataFieldRenderer
	{
	public:
		static bool DrawFields(const DataTypeInfo& type, void* object, DataKeptValues& kept, bool readOnly = false);
		// Script data properties are drawn with it too.
		static bool DrawField(const DataField& field, void* object, DataKeptValues& kept, bool readOnly = false);
		// The inspector sets it around a script's fields; without one the UUID is shown.
		using EntityRefWidget = std::function<bool(EntityRef& reference)>;
		static void SetEntityRefWidget(EntityRefWidget widget);

		// `rowType` empty: all tables.
		static bool DrawRowRef(const char* label, DataRowRef& ref, const std::string& rowType);
		// `width` 0 fills the line.
		static bool DrawRowRefWidget(DataRowRef& ref, const std::string& rowType, float width = 0.0f);

		static void DrawValidation(const DataReport& report);
	};
}
