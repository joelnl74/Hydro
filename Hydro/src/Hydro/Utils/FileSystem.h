#pragma once

#include <cerrno>
#include <cstdio>
#include <filesystem>
#include <string>
#include <string_view>

namespace Hydro
{
	class FileSystem
	{
	public:
		// Keep the previous file in place until a sibling has been written and closed successfully.
		static bool WriteTextFileAtomic(const std::filesystem::path& path, std::string_view text)
		{
			std::error_code ec;
			if (path.has_parent_path())
			{
				std::filesystem::create_directories(path.parent_path(), ec);
				if (ec)
				{
					return false;
				}
			}

			// Exclusive creation: never truncate another writer's file or follow a stale temporary symlink.
			std::filesystem::path temporary;
			std::FILE* file = nullptr;
			for (int attempt = 0; attempt < 32; attempt++)
			{
				temporary = path;
				temporary += ".tmp";
				if (attempt > 0)
				{
					temporary += std::to_string(attempt);
				}
#ifdef _WIN32
				const int error = _wfopen_s(&file, temporary.c_str(), L"wx");
#else
				file = std::fopen(temporary.c_str(), "wx");
				const int error = errno;
#endif
				if (file != nullptr)
				{
					break;
				}
				if (error != EEXIST)
				{
					return false;
				}
			}
			if (file == nullptr)
			{
				return false;
			}

			const bool written = std::fwrite(text.data(), 1, text.size(), file) == text.size();
			const bool flushed = std::fflush(file) == 0 && std::ferror(file) == 0;
			const bool closed = std::fclose(file) == 0;
			if (written && flushed && closed)
			{
				std::filesystem::rename(temporary, path, ec);
				if (ec.value() == 0)
				{
					return true;
				}
			}

			std::filesystem::remove(temporary, ec);
			return false;
		}
	};
}
