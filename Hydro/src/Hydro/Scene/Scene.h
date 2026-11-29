#pragma once
#include <string>
#include <vector>
#include <cstdint>
#include <unordered_map>
#include <unordered_set>
#include <entt.hpp>

#include "Hydro/Core/Base.h"
#include "Hydro/Core/UUID.h"
#include "Hydro/Renderer/RenderFeatures.h"
#include "Hydro/Renderer/Lighting.h"
#include "Hydro/Renderer/PostProcess.h"
#include "Hydro/Renderer/RenderProfile.h"
#include "Components/Components.h"
#include "SceneGraph.h"
#include "SceneTransforms.h"
#include "SceneUILayout.h"
#include "SystemContext.h"
#include "UI/UILayout.h"

namespace Hydro
{
	class Entity;
	class PhysicsWorld2D;
	class PhysicsWorld3D;
	class ParticleSimulation2D;
	class UIInteraction;
	struct UIEvent;
	class ScriptableEntity;
	class Gizmos;

	class Scene
	{
	public:
		Scene(const std::string& debugName = "Scene", bool isEditorScene = false);
		~Scene();

		void Init();

		// Same UUIDs, registered components and script bindings (instances are created fresh).
		static Ref<Scene> Copy(const Ref<Scene>& source);

		// OnUpdateRuntime starts it if needed and the destructor stops it; the editor calls both around Play and Stop.
		void OnRuntimeStart();
		void OnRuntimeStop();
		// Null while editing or before OnRuntimeStart, like the three below.
		PhysicsWorld2D* GetPhysicsWorld2D() { return m_Physics2D.get(); }
		PhysicsWorld3D* GetPhysicsWorld3D() { return m_Physics3D.get(); }
		ParticleSimulation2D* GetParticleSimulation2D() { return m_Particles.get(); }
		UIInteraction* GetUIInteraction() { return m_UI.get(); }

		void OnUpdateRuntime(float deltaTime);
		// Only the stages that keep the scene consistent while editing (transforms, UI layout).
		void OnUpdateEditor(float deltaTime);
		// In the order they run. A new engine system is a stage here.
		static const std::vector<SceneStage>& GetStages();
		void OnRender();

		// View pixels from the bottom-left (Y up). The layer sets it every frame before OnUpdateRuntime.
		struct UIPointer
		{
			glm::vec2 Position{ 0.0f, 0.0f };
			bool Inside = false;
			bool Down = false;
		};
		void SetUIPointer(const glm::vec2& position, bool inside, bool down) { m_UIPointer = { position, inside, down }; }
		const UIPointer& GetUIPointer() const { return m_UIPointer; }

		// Scene cameras take their aspect ratio from this size.
		void OnViewportResize(uint32_t width, uint32_t height);
		uint32_t GetViewportWidth() const { return m_ViewportWidth; }
		uint32_t GetViewportHeight() const { return m_ViewportHeight; }
		float GetViewportAspectRatio() const { return (float)m_ViewportWidth / (float)m_ViewportHeight; }

		Entity GetPrimaryCameraEntity();

		Entity CreateEntity(const std::string& name = std::string());
		// A UUID already in use is logged and replaced by a fresh one.
		Entity CreateEntityWithUUID(UUID uuid, const std::string& name = std::string());

		// Empty when none. Keep UUIDs rather than Entities across frames. Pending ones are still found: check Entity::IsValid.
		Entity GetEntityByUUID(UUID uuid);
		// Tags aren't unique and this walks the whole list: look it up once (OnCreate), or prefer an EntityRef property.
		Entity FindEntityByTag(const std::string& tag);
		// Children first. During a stage it is removed when the stage ends.
		void DestroyEntity(Entity entity);

		// Depth-first (each parent directly followed by its subtree). Invalidated by creating, destroying, moving or reparenting.
		const std::vector<entt::entity>& GetEntityOrder();

		// Keeps its world placement. Ignored (logged) when target is inside entity's subtree. Not while iterating GetEntityOrder().
		void MoveEntity(Entity entity, Entity target, bool placeAfter);

		// New UUIDs, right after the original; references inside the copied set point to the copies. Not while iterating.
		Entity DuplicateEntity(Entity entity);

		// `remap`: old UUID -> new UUID.
		void RemapEntityReferences(const std::vector<Entity>& entities, const std::unordered_map<UUID, UUID>& remap);

		// The entity list stays depth-first, so reparent only through these.

		// Empty parent = a root. keepWorldTransform rewrites the local transform. False (logged) for a cycle. Not while iterating.
		bool SetParent(Entity child, Entity parent, bool keepWorldTransform = true);
		// Empty for a root.
		Entity GetParent(Entity entity);
		// Clears `children` first.
		void GetChildren(Entity entity, std::vector<Entity>& children);
		bool HasChildren(Entity entity);
		// The entity first; clears `subtree` first.
		void GetSubtree(Entity entity, std::vector<Entity>& subtree);
		// False when they are the same entity.
		bool IsAncestorOf(Entity ancestor, Entity entity);
		uint32_t GetDepth(Entity entity);

		// After loading: missing parents, self parents and one entity per cycle become roots (logged).
		void RepairHierarchy();
		// Debug builds run it after every hierarchy edit.
		bool ValidateHierarchy();

		// TransformComponent is local; an entity without one passes its parent's world on to its children.

		// Parents first, in one pass. Stage 4, at game start and at the start of rendering.
		void ResolveTransforms();
		// Computed now from the parent chain, unlike WorldTransformComponent.
		glm::mat4 GetWorldTransform(Entity entity);
		// False when that needs shear (the closest fit is written, warned once) or nothing could be written.
		bool SetWorldTransform(Entity entity, const glm::mat4& world);
		glm::vec3 GetWorldPosition(Entity entity);
		// Changes only the local Translation, so no shear. Physics writes positions back through it.
		bool SetWorldPosition(Entity entity, const glm::vec3& position);

		// Stage 6, after ResolveTransforms.
		void ResolveUILayout();
		// False for a canvas the last layout didn't place (hidden, nested, off screen or without a camera).
		bool GetUICanvasMetrics(UUID canvas, UICanvasMetrics& metrics) const;

		// Calls OnDestroy on running scripts.
		void RemoveScript(Entity entity, size_t index);
		void RemoveScripts(Entity entity);

		// During a stage, destroying entities and removing scripts is deferred to the stage's end (they stop running at once).
		bool IsPendingDestroy(Entity entity) const;

		const std::string& GetName() const { return m_Name; }
		void SetName(const std::string& name) { m_Name = name; }

		const SceneRenderSettings& GetRenderSettings() const { return m_RenderSettings; }
		void SetRenderSettings(const SceneRenderSettings& settings) { m_RenderSettings = settings; }
		// The scene's own; what is drawn is GetActiveEnvironment.
		const SceneEnvironment& GetEnvironment() const { return m_Environment; }
		void SetEnvironment(const SceneEnvironment& environment) { m_Environment = environment; }
		// The scene's own; what is drawn is GetActivePostProcess.
		const ScenePostProcess& GetPostProcess() const { return m_PostProcess; }
		void SetPostProcess(const ScenePostProcess& postProcess) { m_PostProcess = postProcess; }
		const SceneLook& GetLook() const { return m_Look; }
		void SetLook(const SceneLook& look) { m_Look = look; }
		// 0 = none. Load it first (AssetManager::GetAsset<RenderProfile>): the scene never loads.
		void SetRenderProfile(AssetHandle profile) { m_Look.Profile = profile; }
		// Null when none, missing or not loaded yet.
		Ref<RenderProfile> GetRenderProfile() const;
		// Copies, because the profile can reload while the caller holds them.
		SceneEnvironment GetActiveEnvironment() const;
		ScenePostProcess GetActivePostProcess() const;
		// The one marked IsMainLight, else the first; invalid when none. Warns once about several.
		Entity GetMainLight();

	public:
		// TODO: make this private and expose ways to get components and entities from the registry.
		entt::registry m_Registry;

	private:
		void DispatchPhysicsEvents();
		// To each target's scripts, then its ancestors', until one handles it; clears `events`.
		void DispatchUIEvents(std::vector<UIEvent>& events);
		void NotifyScripts(entt::entity self, entt::entity other, void (ScriptableEntity::*hook)(Entity));

		// Structural changes are queued while a stage is open and applied when the outermost one ends.
		void BeginStage();
		void EndStage();
		void ApplyDeferred();
		void DestroyEntityNow(Entity entity);
		void RemoveFlaggedScriptsNow(entt::entity handle);

		struct DeferredCommand
		{
			enum class Type : uint8_t { DestroyEntity, RemoveFlaggedScripts };
			Type Kind = Type::DestroyEntity;
			entt::entity Handle{ entt::null };
		};

		void RebuildEntityMap();

		// Not its children.
		void DestroySingleEntityNow(Entity entity);

		std::unordered_map<UUID, entt::entity> m_EntityMap;
		SceneGraph m_Graph{ *this };
		SceneTransforms m_Transforms{ *this, m_Graph };
		SceneUILayout m_UILayout{ *this, m_Graph, m_Transforms };
		int m_StageDepth = 0;
		std::vector<DeferredCommand> m_Deferred;
		std::unordered_set<entt::entity> m_PendingDestroy;

		// Exists while the game runs this scene
		Scope<PhysicsWorld2D> m_Physics2D;
		// Exists while the game runs this scene
		Scope<PhysicsWorld3D> m_Physics3D;
		// Exists while the game runs this scene
		Scope<ParticleSimulation2D> m_Particles;
		// Exists while the game runs this scene
		Scope<UIInteraction> m_UI;
		// This frame's, reused
		std::vector<UIEvent> m_UIEvents;
		UIPointer m_UIPointer;

		std::string m_Name;
		SceneRenderSettings m_RenderSettings;
		SceneEnvironment m_Environment;
		ScenePostProcess m_PostProcess;
		SceneLook m_Look;
		bool m_MainLightWarned = false;
		uint32_t m_ViewportWidth = 1280;
		uint32_t m_ViewportHeight = 720;

		friend class Entity;
		friend class SceneRenderer;
		friend void UpdateScripts(Scene&, const SystemContext&);
		friend void CollectScriptGizmos(Scene&, const Entity&, Gizmos&);
	};
}
