#pragma once
#include <string>

namespace Hydro
{
	// 1 unit = 1 metre. The simulation lives in each running Scene's PhysicsWorld2D and PhysicsWorld3D.
	class PhysicsEngine
	{
	public:
		static void Init();
		static void Shutdown();

		static bool IsRunning();

		static std::string GetVersion();

		static std::string GetJoltVersion();

		// False means a bad build. Init runs it in Debug builds. TODO(physics): remove once PhysicsWorld2D has real tests.
		static bool RunSelfTest();

		// False means a bad build or a Y-up default left in. TODO(physics): remove once PhysicsWorld3D has real tests.
		static bool RunJoltSelfTest();
	};
}
