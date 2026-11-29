#pragma once
#include <Hydro/Asset/Asset.h>
#include <Hydro/Data/DataReport.h>

#include <filesystem>
#include <string>

namespace Hydro
{
	// Edited in the loaded asset and written once no field is active.
	class DataAssetInspector
	{
	public:
		void DrawDefinition(const std::filesystem::path& path);
		void DrawTable(const std::filesystem::path& path);
		// `force`: now.
		void Save(bool force);

	private:
		// Checked again after an edit and once a second, since it reads other files.
		const DataReport& GetValidation(AssetHandle handle);
		void MarkEdited(AssetHandle handle);

	private:
		// 0: none.
		AssetHandle m_UnsavedData = 0;
		AssetHandle m_ValidatedData = 0;
		DataReport m_Validation;
		double m_ValidationTime = -1.0;
		AssetHandle m_RowTable = 0;
		std::string m_SelectedRow;
		char m_RowSearch[64] = {};
		char m_RowIdBuffer[64] = {};
		std::string m_RowToDelete;
	};
}
