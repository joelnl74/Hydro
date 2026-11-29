#pragma once
#include "Hydro/Asset/Asset.h"
#include "Hydro/Core/Base.h"
#include "Hydro/Renderer/Image.h"

#include <glm/glm.hpp>

#include <filesystem>

namespace Hydro
{
	// Plain data, inline on a mesh slot or saved as a .hymat.
	struct MaterialData
	{
		// A .frag asset run instead of the Standard shader (0 = Standard); interface in mesh_material.glsl.
		AssetHandle Shader = 0;
		// a Texture2D; 0 = white
		AssetHandle Albedo = 0;
		// a Texture2D multiplied by EmissionColor * EmissionIntensity; 0 = white
		AssetHandle Emissive = 0;
		// Tangent space, green up the image (glTF style). 0 = the surface's own normal.
		AssetHandle Normal = 0;
		// 0 = flat, 1 = as the map says, 2 = twice as steep
		float NormalStrength = 1.0f;
		// Linear RGBA, multiplies the albedo
		glm::vec4 Tint{ 1.0f };
		// Texture repeats per metre (built-in shapes have UVs in metres)
		glm::vec2 Tiling{ 1.0f };
		// Linear RGB; black = no emission
		glm::vec3 EmissionColor{ 0.0f };
		float EmissionIntensity = 1.0f;
		// Pixels whose albedo alpha is below this are dropped. 0 = opaque.
		float AlphaCutoff = 0.0f;
		// Nearest keeps pixel art crisp
		TextureFilter Filter = TextureFilter::Nearest;

		bool operator==(const MaterialData& other) const
		{
			return Shader == other.Shader && Albedo == other.Albedo && Emissive == other.Emissive && Normal == other.Normal
				&& NormalStrength == other.NormalStrength
				&& Tint == other.Tint && Tiling == other.Tiling
				&& EmissionColor == other.EmissionColor && EmissionIntensity == other.EmissionIntensity
				&& AlphaCutoff == other.AlphaCutoff && Filter == other.Filter;
		}
		bool operator!=(const MaterialData& other) const { return (*this == other) == false; }
	};

	// SetData changes every mesh using it at once.
	class MaterialAsset : public Asset
	{
	public:
		explicit MaterialAsset(const MaterialData& data)
			: m_Data(data) {}

		MaterialAsset(const MaterialAsset&) = delete;
		MaterialAsset& operator=(const MaterialAsset&) = delete;

		// nullptr (logged) on failure.
		static Ref<MaterialAsset> LoadUncached(const std::filesystem::path& path);

		static AssetType GetStaticType() { return AssetType::Material; }
		AssetType GetType() const override { return GetStaticType(); }

		const MaterialData& GetData() const { return m_Data; }
		void SetData(const MaterialData& data) { m_Data = data; }

	private:
		MaterialData m_Data;
	};
}
