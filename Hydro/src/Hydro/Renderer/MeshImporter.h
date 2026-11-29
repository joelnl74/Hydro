#pragma once
#include "Hydro/Asset/Asset.h"
#include "Hydro/Core/Base.h"
#include "Hydro/Renderer/Mesh.h"

#include <glm/glm.hpp>

#include <cstdint>
#include <filesystem>
#include <map>
#include <string>
#include <vector>

namespace Hydro
{
	struct MeshImportConfig
	{
		// Applied after the axis conversion (glTF is in metres: 1 keeps the size).
		float Scale = 1.0f;
		// Rotates +90 degrees about X, so the model's front faces -Y (the camera).
		bool ConvertYUpToZUp = true;
		// Flat normals for primitives that have none.
		bool GenerateNormals = true;
	};

	// Kept so a re-import keeps the same assets: glTF image / material index -> handle.
	struct MeshImportMapping
	{
		std::map<uint32_t, AssetHandle> Images;
		std::map<uint32_t, AssetHandle> Materials;
	};

	struct ImportedNode
	{
		std::string Name;
		glm::mat4 LocalTransform{ 1.0f };
		int32_t Parent = -1;
		std::vector<uint32_t> Children;
		// Index into ImportedModel::Meshes; -1 for none
		int32_t MeshIndex = -1;
	};

	struct ImportedPrimitive
	{
		std::vector<glm::vec3> Positions;
		// Empty when the file has none
		std::vector<glm::vec3> Normals;
		// Empty when the file has none
		std::vector<glm::vec2> UVs;
		// Empty when the file has none
		std::vector<glm::vec4> Colors;
		// triangles
		std::vector<uint32_t> Indices;
		// Index into ImportedModel::Materials; -1 = the default material
		int32_t Material = -1;
	};

	struct ImportedMesh
	{
		std::string Name;
		std::vector<ImportedPrimitive> Primitives;
	};

	struct ImportedImage
	{
		std::string Name;
		// Absolute; empty for embedded images
		std::filesystem::path File;
		std::vector<uint8_t> EmbeddedData;
		// "image/png", "image/jpeg", ...; may be empty for files
		std::string MimeType;
	};

	struct ImportedMaterial
	{
		std::string Name;
		// Linear, like glTF
		glm::vec4 BaseColor{ 1.0f };
		// Index into ImportedModel::Images; -1 = none
		int32_t BaseColorImage = -1;
		// KHR_texture_transform scale of the base colour texture
		glm::vec2 Tiling{ 1.0f };
		glm::vec3 Emissive{ 0.0f };
		// KHR_materials_emissive_strength
		float EmissiveStrength = 1.0f;
		int32_t EmissiveImage = -1;
		// The tangent-space normal map (glTF normalTexture); -1 = none
		int32_t NormalImage = -1;
		// Its scale (MaterialData::NormalStrength)
		float NormalScale = 1.0f;
		// 0 = opaque (glTF OPAQUE); MASK uses its cutoff
		float AlphaCutoff = 0.0f;
		// The base colour sampler's mag filter is LINEAR
		bool LinearFilter = false;
	};

	struct ImportedModel
	{
		std::vector<ImportedNode> Nodes;
		// Of the selected scene
		std::vector<uint32_t> RootNodes;
		std::vector<ImportedMesh> Meshes;
		std::vector<ImportedMaterial> Materials;
		std::vector<ImportedImage> Images;
	};

	// Editor-only. Nodes are flattened into sub-meshes; nodes ending in _COL or _WALK are collision proxies, never drawn.
	class MeshImporter
	{
	public:
		// Logs what it ignores (skins, animations, morph targets, other scenes). False (logged) when it can't be read.
		static bool Import(const std::filesystem::path& path, ImportedModel& model);

		// Sub-meshes in node order, in metres, Z-up, counter-clockwise.
		static MeshData Flatten(const ImportedModel& model, const MeshImportConfig& config);

		// A name ending in "_COL" or "_WALK" (Blender's ".001" allowed) or starting with "COL_"; any case.
		static bool GetCollisionKind(const std::string& nodeName, MeshCollisionKind& kind);

		// Applied once, after the node transforms.
		static glm::mat4 GetImportTransform(const MeshImportConfig& config);

		// Empty for formats the engine can't decode.
		static std::string GetImageExtension(const std::string& mimeType);

		// Writes embedded images and a .hymat per material the first time (never overwriting a material).
		static Ref<Mesh> ImportAsset(const std::filesystem::path& path);
	};
}
