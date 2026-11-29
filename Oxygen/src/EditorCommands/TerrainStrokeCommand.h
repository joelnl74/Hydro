#pragma once
#include "EditorCommand.h"

#include <Hydro/Asset/Asset.h>
#include <Hydro/Terrain/Terrain.h>

#include <cstdint>
#include <string>
#include <vector>

namespace Hydro
{
	struct TerrainSnapshot
	{
		std::vector<int8_t> Levels;
		std::vector<uint8_t> Ramps;
		std::vector<uint8_t> WallMaterials;
		std::vector<uint8_t> Weights;

		static TerrainSnapshot Take(const Terrain& terrain);
	};

	// Over the changed rectangle only. By handle, so an undo after a save still edits the drawn terrain.
	class TerrainStrokeCommand : public EditorCommand
	{
	public:
		TerrainStrokeCommand(AssetHandle terrain, std::string name, const TerrainSnapshot& before, const Terrain& after);

		// Nothing changed: don't push it.
		bool IsEmpty() const { return m_HasCorners == false && m_HasCells == false && m_HasTexels == false; }

		void Undo() override;
		void Redo() override;
		const char* GetName() const override { return m_Name.c_str(); }
		size_t GetMemorySize() const override
		{
			return m_LevelsBefore.size() * 2 + (m_RampsBefore.size() + m_WallsBefore.size() + m_WeightsBefore.size()) * 2 + m_Name.size();
		}

	private:
		template<typename T>
		static std::vector<T> Cut(const std::vector<T>& values, uint32_t width, const TerrainRect& rect, uint32_t channels);
		void Apply(bool after) const;

	private:
		AssetHandle m_Terrain = 0;
		std::string m_Name;
		bool m_HasCorners = false;
		bool m_HasCells = false;
		bool m_HasTexels = false;
		TerrainRect m_Corners;
		TerrainRect m_Cells;
		TerrainRect m_Texels;
		std::vector<int8_t> m_LevelsBefore, m_LevelsAfter;
		std::vector<uint8_t> m_RampsBefore, m_RampsAfter;
		std::vector<uint8_t> m_WallsBefore, m_WallsAfter;
		std::vector<uint8_t> m_WeightsBefore, m_WeightsAfter;
	};
}
