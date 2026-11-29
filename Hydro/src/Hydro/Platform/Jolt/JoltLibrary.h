#pragma once

#include <string>

namespace Hydro
{
	class JoltLibrary
	{
	public:
		static void Init();
		static void Shutdown();

		static std::string GetVersion();

		// False means a bad build or a Y-up default left in.
		static bool RunSelfTest();
	};
}
