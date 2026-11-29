#pragma once
#include "Hydro/Data/DataType.h"

#include <filesystem>
#include <functional>
#include <string>

namespace Hydro
{
	// The callbacks run while a popup draws.
	class AssetFileActions
	{
	public:
		std::function<void(const std::filesystem::path&)> OnCreated;
		// Assets keep their handle, so references follow.
		std::function<void(const std::filesystem::path&, const std::filesystem::path&)> OnRenamed;
		std::function<void(const std::filesystem::path&)> OnDeleted;

		void BeginCreateFolder(const std::filesystem::path& folder);
		void BeginRename(const std::filesystem::path& path);
		void BeginDelete(const std::filesystem::path& path);
		void DrawPopups();

		static bool CanRename(const std::filesystem::path& path);

		// Like the other Create functions: returns the new file, or an empty path when it couldn't be written.
		static std::filesystem::path CreateSpriteAnimation(const std::filesystem::path& imagePath);
		static std::filesystem::path CreateMaterial(const std::filesystem::path& folder);
		static std::filesystem::path CreateRenderProfile(const std::filesystem::path& folder);
		static std::filesystem::path CreateDataAsset(const std::filesystem::path& folder, const DataTypeInfo& type, bool table);

	private:
		// `base` + `extension` in `folder`, or "<base> 2", "<base> 3"... when that is taken.
		static std::filesystem::path GetFreePath(const std::filesystem::path& folder, const std::string& base,
			const std::string& extension);
		// Empty when the name is valid, else why it isn't. `ignore` is the item being renamed.
		static std::string ValidateName(const std::string& name, const std::string& extension, const std::filesystem::path& parent,
			const std::filesystem::path& ignore);
		void DrawNamePopup();
		void DrawDeletePopup();

		// Only the part before the extension is edited.
		std::filesystem::path m_CreateFolder;
		std::filesystem::path m_RenamePath;
		std::string m_RenameExtension;
		char m_NameBuffer[256] = {};
		bool m_RequestNamePopup = false;

		std::filesystem::path m_PendingDeletePath;
		bool m_RequestDeletePopup = false;
	};
}
