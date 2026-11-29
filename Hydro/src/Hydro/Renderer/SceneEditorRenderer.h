#pragma once

#include "Hydro/Renderer/SceneRenderer.h"

namespace Hydro
{
	class SceneEditorRenderer
	{
	public:
		static void Submit(Scene& scene, const SceneRenderer::EditorOverlay& overlay, const SceneCameraBasis& camera);

	private:
		static void SubmitSelectionDebugLines(Entity selected);
		static void SubmitColliderDebugLines(Scene& scene);
	};
}
