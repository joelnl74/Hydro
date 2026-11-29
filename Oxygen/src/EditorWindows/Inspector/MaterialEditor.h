#pragma once
#include <Hydro/Core/Base.h>
#include <Hydro/Renderer/Material.h>
#include <Hydro/Renderer/Mesh.h>
#include <Hydro/Scene/Entity.h>
#include <Hydro/Scene/Components/Components.h>

namespace Hydro
{
	// A material asset's edit applies at once to every mesh using it; the file is written once the edit is finished.
	class MaterialEditor
	{
	public:
		void EditAsset(const Ref<MaterialAsset>& asset);
		// `force`: now.
		void Save(bool force);
		void DrawMeshSlots(Entity entity, MeshComponent& mesh, const Mesh* model);
		// Each slot uses the material asset the model's import made.
		static void AssignModelMaterials(MeshComponent& mesh, const Mesh& model);

	private:
		void DrawMeshSlot(Entity entity, MeshMaterialSlot& slot);

	private:
		// 0: none.
		AssetHandle m_UnsavedMaterial = 0;
	};
}
