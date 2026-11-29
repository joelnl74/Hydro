// The data writers ask it before and after saving.

#include "hypch.h"

#include "Hydro/Project/Project.h"

namespace Hydro
{
	bool Project::RefusesWrite([[maybe_unused]] const char* what, [[maybe_unused]] const std::filesystem::path& file)
	{
		return false;
	}

	void Project::OnGameContentSaved()
	{
	}
}
