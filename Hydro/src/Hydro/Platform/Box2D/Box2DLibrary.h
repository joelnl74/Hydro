#pragma once

#include <string>

namespace Hydro
{
	class Box2DLibrary
	{
	public:
		static void Init();

		static std::string GetVersion();

		// False means a bad build.
		static bool RunSelfTest();
	};
}
