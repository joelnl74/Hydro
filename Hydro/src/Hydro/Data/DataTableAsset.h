#pragma once

#include "Hydro/Asset/Asset.h"
#include "Hydro/Core/Base.h"
#include "Hydro/Data/DataSerializer.h"

#include <filesystem>
#include <string>

namespace Hydro
{
	// Reloaded when its file changes; holders of the old object keep it.
	class DataTableAsset : public Asset
	{
	public:
		static constexpr const char* FileExtension = ".hytable";

		DataTableAsset(DataTableData&& data, DataReport&& fileReport);

		// Null when unusable.
		static Ref<DataTableAsset> LoadUncached(const std::filesystem::path& path);

		// False (logged) for read-only data or an unwritable file. The editor then calls AssetManager::MarkSaved.
		static bool Save(const std::filesystem::path& file, const DataTableData& data);
		bool Save(const std::filesystem::path& file) const { return Save(file, m_Data); }

		static AssetType GetStaticType() { return AssetType::DataTable; }
		AssetType GetType() const override { return GetStaticType(); }

		const DataTypeInfo* GetRowType() const { return m_Data.RowType; }
		const DataRecord* FindRow(const std::string& id) const;

		const DataTableData& GetData() const { return m_Data; }
		DataTableData& GetData() { return m_Data; }

		// Problems that editing the rows can't change (a newer version, duplicate row IDs).
		const DataReport& GetFileReport() const { return m_FileReport; }

	private:
		DataTableData m_Data;
		DataReport m_FileReport;
	};
}
