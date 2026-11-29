#pragma once
#include "Hydro/Core/Base.h"
#include "Hydro/Renderer/Mesh.h"
#include "Hydro/Renderer/Texture2D.h"
#include "Hydro/Terrain/Terrain.h"

#include <glm/glm.hpp>

#include <cstdint>
#include <string>
#include <vector>

namespace Hydro
{
	struct TerrainChunkDraw
	{
		Ref<Mesh> Tops;
		Ref<Mesh> Parts;
		glm::vec3 BoundsMin{ 0.0f };
		glm::vec3 BoundsMax{ 0.0f };
	};

	struct TerrainRenderData
	{
		// The weight map: RGBA (linear), filtered linearly, clamped
		Ref<Texture2D> Weights;
		std::vector<TerrainChunkDraw> Chunks;
		// What the mesher found wrong (an invalid ramp run), for the inspector
		std::vector<std::string> Problems;
	};

	// Rebuilt only where the terrain changed; terrains not drawn for a while are dropped.
	class TerrainCache
	{
	public:
		static void Init();
		static void Shutdown();

		// Uploads wait for the GPU: render submission and editor only.
		static const TerrainRenderData* Prepare(const Ref<Terrain>& terrain);

		// In the terrain's space (`distance` in units of `direction`). Prepares the terrain first.
		static bool Raycast(const Ref<Terrain>& terrain, const glm::vec3& origin, const glm::vec3& direction, float& distance);

		static void EndFrame();
		static uint32_t GetCachedCount();
	};
}
