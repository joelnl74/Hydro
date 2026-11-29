#pragma once
#include <Hydro/Asset/Asset.h>

#include <string>

namespace Hydro
{
	struct AssetPickerResult
	{
		bool Changed = false;
		// 0 when the field was cleared. Only meaningful when Changed.
		AssetHandle Handle = 0;
	};

	// It only reports the choice: the caller checks the asset.
	class AssetPicker
	{
	public:
		// `id` must be unique where it is drawn. `detail` goes in the tooltip. `width` 0 fills the rest of the line.
		static AssetPickerResult DrawField(const char* id, AssetHandle current, AssetType type, const std::string& detail = {},
			float width = 0.0f);
		static AssetPickerResult DrawDataField(const char* id, AssetHandle current, AssetType type, const std::string& dataType,
			float width = 0.0f);
	private:
		static AssetPickerResult DrawFiltered(const char* id, AssetHandle current, AssetType type, const std::string& dataType,
			const std::string& detail, float width);
	};
}
