#pragma once
#include "Hydro/Asset/Asset.h"
#include "Hydro/Core/Base.h"

#include <glm/glm.hpp>

#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace Hydro
{
	// Z-up, metres. The colour multiplies the material.
	struct MeshVertex
	{
		glm::vec3 Position{ 0.0f };
		glm::vec3 Normal{ 0.0f, 0.0f, 1.0f };
		glm::vec2 UV{ 0.0f };
		glm::vec4 Color{ 1.0f };
	};

	struct SubMesh
	{
		uint32_t FirstIndex = 0;
		uint32_t IndexCount = 0;
		uint32_t MaterialSlot = 0;
		// -1 for built-in shapes.
		int32_t SourceNode = -1;
		uint32_t SourcePrimitive = 0;
		std::string SourceName;
	};

	enum class MeshCollisionKind : uint8_t
	{
		// a "_COL" node: solid, the convex hull of its points (a pillar, a rock, a building's block)
		Convex = 0,
		// a "_WALK" node: its triangles as they are, walkable ground (a bridge's arch, a slope, a floor)
		Walk
	};

	// A _COL or _WALK node: not drawn, not in the bounds. In the model's space.
	struct MeshCollisionProxy
	{
		// The glTF node's name
		std::string Name;
		MeshCollisionKind Kind = MeshCollisionKind::Convex;
		std::vector<glm::vec3> Positions;
		// Triangles, counter-clockwise seen from outside
		std::vector<uint32_t> Indices;
	};

	struct MeshData
	{
		std::vector<MeshVertex> Vertices;
		// Triangles, counter-clockwise seen from outside
		std::vector<uint32_t> Indices;
		std::vector<SubMesh> SubMeshes;
		// Kept on the CPU by Mesh; never uploaded
		std::vector<MeshCollisionProxy> CollisionProxies;
	};

	struct MeshMaterialInfo
	{
		std::string Name;
		AssetHandle DefaultMaterial = 0;
	};

	// Platform/Vulkan/VulkanMeshData.h
	struct MeshBuffers;

	// Built-in shapes have no handle.
	class Mesh : public Asset
	{
	public:
		Mesh(const MeshData& data, const std::string& debugName);
		~Mesh() override;

		// nullptr (logged) when the file can't be read.
		static Ref<Mesh> LoadUncached(const std::filesystem::path& path);

		static AssetType GetStaticType() { return AssetType::Mesh; }
		AssetType GetType() const override { return GetStaticType(); }

		Mesh(const Mesh&) = delete;
		Mesh& operator=(const Mesh&) = delete;

		const std::vector<SubMesh>& GetSubMeshes() const { return m_SubMeshes; }
		// Empty for built-in shapes and models without any (they collide as their box).
		const std::vector<MeshCollisionProxy>& GetCollisionProxies() const { return m_CollisionProxies; }
		const glm::vec3& GetBoundsMin() const { return m_BoundsMin; }
		const glm::vec3& GetBoundsMax() const { return m_BoundsMax; }
		uint32_t GetVertexCount() const { return m_VertexCount; }
		uint32_t GetIndexCount() const { return m_IndexCount; }

		const MeshBuffers& GetBuffers() const { return *m_Buffers; }

		// One per material slot; empty for built-in shapes.
		const std::vector<MeshMaterialInfo>& GetMaterials() const { return m_Materials; }
		void SetMaterials(const std::vector<MeshMaterialInfo>& materials) { m_Materials = materials; }
		uint32_t GetMaterialSlotCount() const;

	private:
		std::vector<MeshMaterialInfo> m_Materials;
		Scope<MeshBuffers> m_Buffers;
		std::vector<SubMesh> m_SubMeshes;
		std::vector<MeshCollisionProxy> m_CollisionProxies;
		glm::vec3 m_BoundsMin{ 0.0f };
		glm::vec3 m_BoundsMax{ 0.0f };
		uint32_t m_VertexCount = 0;
		uint32_t m_IndexCount = 0;
	};
}
