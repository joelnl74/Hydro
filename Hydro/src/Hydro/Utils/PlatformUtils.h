#pragma once
#include <filesystem>
#include <string>

#include "Hydro/Core/Base.h"

namespace Hydro {

	class FileDialogs
	{
	public:
		// These return empty strings if cancelled.
		static std::string OpenFile(const char* filter);
		static std::string OpenDirectory();
		static std::string SaveFile(const char* filter);
	};

	// Program first, quoted when its path has spaces. Empty folder: ours.
	struct ProcessSpecification
	{
		std::string CommandLine;
		std::filesystem::path WorkingDirectory;
	};

	struct ProcessData;

	// Kill or the destructor stops it and everything it started. Windows only for now.
	class Process
	{
	public:
		explicit Process(const ProcessSpecification& specification);
		~Process();

		Process(const Process&) = delete;
		Process& operator=(const Process&) = delete;

		bool IsValid() const;
		bool IsRunning() const;
		// -1 while it runs or when it never started.
		int GetExitCode() const;
		void Kill();
		// Since the last call.
		std::string ReadOutput();

		// Runs on its own: nothing collected, never killed. False (logged) on failure.
		static bool Launch(const ProcessSpecification& specification);
		static std::filesystem::path GetExecutablePath();

	private:
		Scope<ProcessData> m_Data;
	};
}
