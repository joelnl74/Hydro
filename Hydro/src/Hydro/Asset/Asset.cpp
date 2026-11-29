#include "hypch.h"
#include "Asset.h"

#include <cctype>

namespace Hydro
{
	const char* AssetTypeToString(AssetType type)
	{
		switch (type)
		{
			case AssetType::Texture2D: return "Texture2D";
			case AssetType::Scene: return "Scene";
			case AssetType::Prefab: return "Prefab";
			case AssetType::SpriteAnimation: return "SpriteAnimation";
			case AssetType::Material: return "Material";
			case AssetType::Mesh: return "Mesh";
			case AssetType::RenderProfile: return "RenderProfile";
			case AssetType::Font: return "Font";
			case AssetType::Terrain: return "Terrain";
			case AssetType::Definition: return "Definition";
			case AssetType::DataTable: return "DataTable";
			case AssetType::Shader: return "Shader";
			case AssetType::None: return "None";
		}

		return "None";
	}

	AssetType AssetTypeFromString(const std::string& name)
	{
		if (name == "Texture2D")
		{
			return AssetType::Texture2D;
		}
		if (name == "Scene")
		{
			return AssetType::Scene;
		}
		if (name == "Prefab")
		{
			return AssetType::Prefab;
		}
		if (name == "SpriteAnimation")
		{
			return AssetType::SpriteAnimation;
		}
		if (name == "Material")
		{
			return AssetType::Material;
		}
		if (name == "Mesh")
		{
			return AssetType::Mesh;
		}
		if (name == "RenderProfile")
		{
			return AssetType::RenderProfile;
		}
		if (name == "Font")
		{
			return AssetType::Font;
		}
		if (name == "Terrain")
		{
			return AssetType::Terrain;
		}
		if (name == "Definition")
		{
			return AssetType::Definition;
		}
		if (name == "DataTable")
		{
			return AssetType::DataTable;
		}
		if (name == "Shader")
		{
			return AssetType::Shader;
		}

		return AssetType::None;
	}

	AssetType GetAssetTypeFromExtension(const std::filesystem::path& path)
	{
		std::string extension = path.extension().string();
		for (char& c : extension)
		{
			c = (char)std::tolower((unsigned char)c);
		}

		if (extension == ".png" || extension == ".jpg" || extension == ".jpeg" || extension == ".tga" || extension == ".bmp")
		{
			return AssetType::Texture2D;
		}
		// Same strings as the serializers' FileExtension: the asset layer sits below Scene and can't include them.
		if (extension == ".hyscene")
		{
			return AssetType::Scene;
		}
		if (extension == ".hyprefab")
		{
			return AssetType::Prefab;
		}
		if (extension == ".hyanim")
		{
			return AssetType::SpriteAnimation;
		}
		if (extension == ".hymat")
		{
			return AssetType::Material;
		}
		if (extension == ".gltf" || extension == ".glb")
		{
			return AssetType::Mesh;
		}
		if (extension == ".hyrender")
		{
			return AssetType::RenderProfile;
		}
		// BMFont, text format
		if (extension == ".fnt")
		{
			return AssetType::Font;
		}
		if (extension == ".hyterrain")
		{
			return AssetType::Terrain;
		}
		if (extension == ".hydef")
		{
			return AssetType::Definition;
		}
		if (extension == ".hytable")
		{
			return AssetType::DataTable;
		}
		// Only fragment shaders: game material shaders run on the engine's mesh.vert. Included files (.glsl) aren't assets.
		if (extension == ".frag")
		{
			return AssetType::Shader;
		}

		return AssetType::None;
	}
}
