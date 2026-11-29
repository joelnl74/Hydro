#pragma once
#include "Hydro/Terrain/Terrain.h"

#include <cstdint>

namespace Hydro
{
	class TerrainAnalysis;
	struct TerrainMeshBuilder;

	// Placed from the seed and the data (nothing stored), as quads and boxes in the chunk's Parts mesh so they cast shadows.
	class TerrainDecor
	{
	public:
		// A rule whose sprites aren't loaded is skipped.
		static void AddChunk(const Terrain& terrain, const TerrainAnalysis& analysis, uint32_t chunkX, uint32_t chunkY,
			TerrainMeshBuilder& parts);
		// So a chunk built now has all its decor.
		static bool AreSpritesLoaded(const Terrain& terrain);
	};
}
