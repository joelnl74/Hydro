#pragma once

namespace Hydro
{
	class Scene;
	struct SystemContext;

	// Scene changes from scripts are deferred to the stage's end; new entities start next update.
	void UpdateScripts(Scene& scene, const SystemContext& context);
}
