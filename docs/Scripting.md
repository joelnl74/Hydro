# Scripting: the native script API

How game code talks to the engine: native C++ scripts on entities, their properties and references, their lifecycle and hooks, and the tools that check them. This page is the engine's API only; how a game organises its own code (folders, state, rules, views) is that game's decision and lives in its own repository's docs. The engine side (`NativeScriptComponent`, saving, the play copy) is in [Scene, ECS and systems](SceneAndECS.md#scripts); the files are in the [Code map](CodeMap.md).

The examples are the Sample workspace's scripts (`Sample/Game/src/Scripts`), which compile with the engine; open them next to the section.

## Contents

1. [A script in one screen](#a-script-in-one-screen)
2. [Properties](#properties)
3. [Reaching other objects](#reaching-other-objects)
4. [The game session](#the-game-session)
5. [Data](#data)
6. [Lifecycle](#lifecycle)
7. [Where a script runs in the frame](#where-a-script-runs-in-the-frame)
8. [Every function you can override](#every-function-you-can-override)
9. [What a script can use](#what-a-script-can-use)
10. [Changing the scene safely](#changing-the-scene-safely)
11. [Renaming: former names](#renaming-former-names)
12. [Checks](#checks)
13. [Debugging](#debugging)
14. [Not there yet](#not-there-yet)
15. [Adding a hook](#adding-a-hook)

The engine's code conventions (`namespace Hydro` only, no `!`, braces on every body, `m_PascalCase` members, no `System` / `Service` / `Handler` / `Helper` / `Controller` / `Module` suffixes) apply to code in a workspace too; `scripts/lint_conventions.py` checks them.

## A script in one screen

From `Sample/Game/src/Scripts/TestSceneScript.h` (shortened):

```cpp
namespace Hydro
{
	HY_SCRIPT()                                            // registered as "TestSceneScript"
	class TestSceneScript : public ScriptableEntity
	{
	public:
		HY_PROPERTY(Tooltip("The menu's scene file name, opened when this scene was started on its own"))
		std::string MenuScene = "TestBed";                 // saved per entity, set before OnCreate

	protected:
		void OnCreate() override                           // once, before the first OnUpdate
		{
			m_EscapeDown = true;                           // a key still held from the menu doesn't count
		}

		void OnUpdate([[maybe_unused]] float deltaTime) override
		{
			const bool down = Input::IsKeyPressed(KeyCode::Escape);
			const bool pressed = down && m_EscapeDown == false;
			m_EscapeDown = down;
			if (pressed == false || UI::CapturesInput(*GetEntity().GetScene()))
			{
				return;
			}
			SceneTransition::GetDepth() > 0 ? SceneTransition::Pop() : SceneTransition::Replace(MenuScene);
		}

	private:
		bool m_EscapeDown = false;                         // the script's own state: a plain member
	};
}
```

- Derive publicly from `ScriptableEntity`; keep the overrides `protected`: the engine calls them, not other code.
- No setup in a constructor: the entity is set just before `OnCreate`.
- Scripts are header-only for now (the workspace's `<CodeDirectory>/src/**` is globbed: run `scripts\Win-GenProjects.bat` or `scripts\Build.bat` after adding a file).
- A script is created through its registered factory and owned by its `NativeScriptComponent`; never delete one yourself.

**Registering.** `HY_SCRIPT()` marks the class for `Tools/ReflectionGenerator/generate_reflection.py`, which the build runs: it writes `<CodeDirectory>/src/Generated/GeneratedScriptReflection.cpp` (commit it; CI fails when it is stale: `generate_reflection.py --check`). The game's `RegisterGame()` (`GameRegistration.cpp`) registers it, and a session type if the game has one, before any scene loads.

**Attaching.**

| Where | How |
| --- | --- |
| Editor | Select the entity, **Add Component > Script > Name**, or **Add Script** on its Native Script section |
| Scene file | `NativeScriptComponent: { Scripts: [ { Name: SpinScript, Properties: { Speed: 90 } } ] }` |
| Code | `entity.AddComponent<NativeScriptComponent>().Bind<T>()` (or `.Bind("Name")`); it starts on the next update |

One script of a type per entity: `Bind<T>()` and **Add Script** refuse a second, and loading keeps the first with a warning. Several *different* scripts on one entity run in the order bound. A name no script is registered under is kept with its values (so saving doesn't lose them), never runs, and shows in red.

## Properties

`HY_PROPERTY(...)` above a public field shows it in the inspector, saves it with the scene and applies it before `OnCreate`. Its initialiser is the default; the saved key is the field's name. During Play the inspector shows live values and edits go straight into the script.

| Type | Use it for | Arguments |
| --- | --- | --- |
| `bool`, `int`, `float` | Tuning | `Range(min, max)`, `Min`, `Max` |
| `glm::vec2/3/4` | Positions, sizes, colours | `Color` for a colour picker |
| `std::string` | Tags, names (prefer references and rows) | |
| `AssetHandle` | A texture, prefab, definition or table | `Asset(Texture2D)`, `Asset(Prefab)`, `Asset(Definition, T)`, `Asset(DataTable, T)` (required) |
| `DataRowRef` | A row of a data table (an item, an enemy, a quest) | `DataRow(ItemDefinition)` (required) |
| `EntityRef` | Another entity, picked in the inspector or dragged onto the field | |
| `ComponentRef<T>` | A component or script on another entity (`T` from the declaration) | |
| An `HY_ENUM` enum class | A choice from a fixed set, saved by name | |
| An `HY_DATA` struct | A group of values (a nested foldout) | |
| `std::vector<T>` of any of these, or of `EntityRef` | Waypoints, a list of rows (`std::vector<DataRowRef>`), the test bed's `TestScenes` | The element's: `Range`, `Color`, `Asset(...)`, `DataRow(...)` |

All take `Tooltip("...")`, `DisplayName("...")`, `ReadOnly`, `Hidden`, `FormerName("...")`, and the single reference kinds `Required` (the inspector and `scripts/validate_project.py` flag it while empty; the code still handles `nullptr`). The full list is in `Hydro/Scene/Scripting/ReflectionMacros.h`. Enums, structs and lists (Nov 3, 2026) are saved and drawn exactly like data fields ([Data](#data)): a list has up / down / remove and **+ Add** in the inspector, and an entity entry is picked like a reference.

Real uses: `TestBedMenuScript` (`std::vector<std::string> TestScenes`, `EntityRef ButtonTemplate` with `Required`, `ComponentRef<SpinScript> Spinner`, `glm::vec2 SpawnArea`).

**Data on an entity without behaviour** is a game component, not a script (Nov 3, 2026): `HY_COMPONENT()` above a struct of `HY_PROPERTY` fields (the data kinds plus `EntityRef`). It is saved with the entity, copied on Play and Duplicate, and in **Add Component > Game**; scripts read it with `TryGetComponent<T>()`. See [Scene and ECS, Game components](SceneAndECS.md#game-components-hy_component-nov-3-2026).

## Reaching other objects

| Situation | Use | Example |
| --- | --- | --- |
| A dependency known while building the scene or prefab | An `EntityRef` / `ComponentRef<T>` property, set in the editor | `TestBedMenuScript::Spinner`, `ButtonTemplate` |
| An entity known only at runtime (a collision's `other`, a ray's hit) or a sibling on your own entity | `other.TryGetComponent<T>()` (a pointer or `nullptr`; works for components and scripts) | |
| The inside of something you built or copied (a button's label) | `Entity::FindChild("A/B/C")` | `TestBedMenuScript::AddButton` |
| State that must outlive a scene | The game session | [below](#the-game-session) |

`EntityRef` and `ComponentRef<T>` save the target's UUID, resolve with `Get()` in the owner's scene on every call (no cached pointer), and are remapped when an entity tree is duplicated or instantiated from a prefab. `GetComponent<T>()`, `HasComponent<T>()`, `TryGetComponent<T>()` and `GetComponents<T>()` accept script types too (a base class finds its subclasses); outside Play, script lookups return `nullptr`. `AddComponent` / `RemoveComponent` refuse script types: bind them.

`Scene::FindEntityByTag` walks the whole entity list: it exists for tools; scripts take references.

## The game session

The engine makes one game session when a run starts (the editor's Play, the player's start) and destroys it when it ends; it survives every scene change in between. A game that needs run state derives a type and registers it in `RegisterGame()`:

```cpp
class MySession : public GameSession
{
public:
	static MySession& Get() { return GameSession::Get<MySession>(); }
	int Score = 0;          // whatever the run remembers
};

// RegisterGame(): GameSession::Register<MySession>();
```

`GameSession::Get<T>()` is valid while a game runs; `GameSession::IsRunning()` says whether one does (the editor's inspector, a scene not playing). Stop and Play start a fresh run with no reset code. What must cross scenes is session state, not script members (they die with the scene) or statics (they survive Stop and Play); a scene left on the scene stack is suspended, not destroyed, and can read the session when it resumes. Saving a run to disk is game code. The Sample has no session type.

## Data

`HY_DATA(Definition)` / `HY_DATA(Table)` structs of `HY_PROPERTY` fields (all script property types plus `HY_ENUM` enums, nested `HY_DATA` structs and `std::vector`s), in `.hydef` files (one record) and `.hytable` files (rows by ID); see [Architecture, Definitions and data tables](Architecture.md#definitions-and-data-tables). Read with `Data::Get<T>(handle)`, `Data::GetRow<T>(rowRef)`, `Data::GetTable<T>(handle)`; a missing file or row gives the defaults and one warning. A script property names the file (`Asset(Definition, T)`, `Asset(DataTable, T)`) or the row (`DataRow(T)`).

## Lifecycle

```
Bind (editor, scene load, code)            only the factory and the saved values are stored
        │
        ▼
first Scene::OnUpdateRuntime that sees the entity:
   1. every new instance is created and its properties applied
   2. then every new instance's OnCreate()        (another script exists, with its properties, but its own
   3. then OnUpdate(dt) for every script           OnCreate may not have run yet)
        │
        ▼
every later runtime frame:  OnUpdate(dt), and after the physics step, if something touched:
                            OnCollisionEnter / OnCollisionExit / OnTriggerEnter / OnTriggerExit
        │
        ▼
OnDestroy()   when: the entity is destroyed | the script is removed | the scene is destroyed
```

| Moment | What happens |
| --- | --- |
| **Play** (editor) | The game session starts; the scene is copied. The copy has the bindings and values but no instances, so every script gets a fresh `OnCreate` |
| **Every frame** | `OnUpdate(deltaTime)` with the frame time (clamped to 0.1 s), only while the game runs this scene |
| **Pause / Step** | Nothing runs; Step runs one normal frame |
| **`Scene::DestroyEntity`** | During a stage it only marks the entity (it stops at once); the removal, `OnDestroy` included, happens when the stage ends. Outside a stage, at once |
| **Scene destroyed** (Stop, or popped off the stack) | `OnDestroy` on every live script; requests to the scene from `OnDestroy` are dropped |
| **Scene pushed under another** (`SceneTransition::Push`) | Suspended: no update, no events, no `OnDestroy`; it carries on when the scene above is popped |
| **Stop** | Every scene goes, then the session (all run state) |

An entity spawned during play exists at once; its scripts are created on the next update, its physics body at the start of that frame's physics step.

## Where a script runs in the frame

`Scene::OnUpdateRuntime(dt)`, in order:

| # | Stage | Hooks |
| --- | --- | --- |
| 0 | **UI input** | `OnUIEvent` (Submit, Cancel, FocusEnter, FocusExit) on the target's scripts, then its ancestors' |
| 1 | **Scripts** | Creation as above, then `OnUpdate` of every script |
| 2 | **Physics** | Fixed steps of 1/60 s; then the collected events: `OnCollisionEnter/Exit`, `OnTriggerEnter/Exit` |
| 3 | **Sprite animation** | none (a clip started this frame shows this frame) |
| 4 | **Transforms** | none |

What a script writes in `OnUpdate` (a velocity, a kinematic body's transform, a colour) is used by the same frame's physics, animation and drawing. Physics events arrive after every script's `OnUpdate`.

## Every function you can override

All `protected virtual` on `ScriptableEntity`, empty by default.

| Function | Called | Typical use |
| --- | --- | --- |
| `OnCreate()` | Once, before the first `OnUpdate` | Find what you need (`Bind` views), read state, set up |
| `OnUpdate(float deltaTime)` | Every runtime frame | Input, movement, AI, timers, flow |
| `OnDestroy()` | The entity or script is removed, or the scene ends | Release what you took |
| `OnCollisionEnter/Exit(Entity other)` | After the physics step two solid colliders started / stopped touching (2D; 3D sends triggers only) | Damage, starting an encounter |
| `OnTriggerEnter/Exit(Entity other)` | After the step something entered / left this entity's sensor | Zones, exits, pickups |
| `bool OnUIEvent(const UIEvent& event)` | Stage 0, for a button or capturing canvas at or below this entity | Menus: hand it to the view; return `true` when handled |
| `OnDrawGizmos(Gizmos& gizmos)` | Every editor frame, also outside Play (then on a stand-in with the saved values, no `OnCreate`) | Lines and labels in the Editor view: a route, a zone's reach (`Gizmos.h`) |

`other` may be pending destroy or have no scripts: test `other.IsValid()` and use `TryGetComponent`.

## What a script can use

| What | How |
| --- | --- |
| Its entity | `GetEntity()`, `GetComponent<T>()`, `TryGetComponent<T>()` |
| Positions | `GetWorldPosition()`, `SetWorldPosition(p)`; another entity: `scene->GetWorldPosition(entity)`. `Translation` is relative to the parent: use the world functions for anything compared or placed |
| The scene | `Scene& scene = *GetEntity().GetScene();` then `CreateEntity`, `DuplicateEntity`, `GetEntityByUUID`, `DestroyEntity`, `RemoveScript`, `FindEntityByTag` |
| Run state | `GameSession::Get<T>()` ([above](#the-game-session)) |
| Data | `Data::Get<T>`, `Data::GetRow<T>`, `Data::GetTable<T>` |
| Input | `Input::IsKeyPressed(KeyCode::E)` (polling; "pressed this frame" is your own edge: `TestSceneScript`); ignore keys while `UI::CapturesInput(scene)` |
| Physics | `Physics2D::SetLinearVelocity` / `GetLinearVelocity`; `Physics3D::Raycast`, `Physics3D::OverlapSphere` |
| Animation | `SpriteAnimator::Play(entity, "Clip")` (safe every frame), `Stop`, `IsPlaying`; load a set first with `AssetManager::GetAsset<SpriteAnimationSet>` before swapping it |
| Effects | `Vfx::Play(scene, effectPrefab, position)` |
| Scenes | `SceneTransition::Push("Scene")`, `Pop()`, `Quit()`; the host acts after the frame |
| Runtime UI | `UI::Focus`, `GetFocused`, `SetText`, `SetVisible`, `IsVisible`, `SetInteractable`, `CapturesInput` (`Hydro/Scene/UI/UI.h`); `OnUIEvent` for Submit / Cancel (`TestBedMenuScript`) |
| Logging | `HY_INFO`, `HY_WARN` (the Console window) |

## Changing the scene safely

| You want to | Do | Why it is safe |
| --- | --- | --- |
| Destroy an entity | `scene.DestroyEntity(entity)` | Deferred to the end of the stage |
| Spawn | `DuplicateEntity`, `CreateEntity`, a prefab's `Instantiate` | Exists at once; scripts start next update |
| Remove a script | `scene.RemoveScript(entity, index)` | Deferred |
| Add a component | `entity.AddComponent<T>()` | Invalidates any `T&` you hold |
| Bind a script during play | `AddComponent<NativeScriptComponent>().Bind<T>()` | Starts next update |
| Copy an entity tree | `scene.DuplicateEntity(entity)` | Right after the original; references inside follow the copies (`TestBedMenuScript` builds its buttons this way) |

The script stage walks a snapshot, so spawning and destroying in callbacks can't corrupt it.

## Renaming: former names

Scenes and data files save class, property, data type and field names. To rename one, keep the old name for one round of saving:

```cpp
HY_SCRIPT(FormerName("RotatorScript"))          // scenes saved before the rename still load
class SpinScript : public ScriptableEntity
{
	HY_PROPERTY(FormerName("DegreesPerSecond")) // a renamed property keeps its saved value
	float Speed = 90.0f;
};
```

Loading accepts the old names, saving writes the new ones; `validate_project.py` warns about files still using a former name. Once every file is saved, delete the former name. Data types take `HY_DATA(FormerName(...))` and fields `HY_PROPERTY(FormerName(...))` the same way.

## Checks

| Check | What it catches | Where |
| --- | --- | --- |
| `scripts/check.sh [files]` | Compiles the sources with g++ (`-Wall -Wextra`), the shaders with glslang, then the two below. Not a build: MSVC (CI) is the real one | Locally, a cloud session |
| `scripts/lint_conventions.py` | `!`, missing braces, other namespaces, `m_` naming | `check.sh`, CI |
| `scripts/validate_project.py` | Unknown scripts and properties, wrong value types, broken or empty `Required` references, a `ComponentRef<T>` to an entity without `T`, a script bound twice, broken asset handles and data rows | `check.sh`, CI |
| `generate_reflection.py --check` | Generated registration out of date | CI |
| `scripts/test_data.sh` | Data files read back, the script serializer; a workspace's own tests with `--game-tests` | CI |
| CI (`.github/workflows/build.yml`) | MSVC Debug and Release builds of every push, plus all of the above | GitHub |

A header can be checked on its own by including it from a temporary `.cpp` under the workspace's `<CodeDirectory>/src/` and running `check.sh` on that file.

## Debugging

- `HY_INFO` the moments that matter; the Console window shows them.
- **Pause**, then **Step**: one frame at a time, hooks included.
- **Overlays > Collider Outlines** draws every collider: when a trigger doesn't fire, check that both shapes exist and overlap.
- Select an entity while playing: the inspector shows the live copy and its scripts' current values (edits are lost on Stop).
- A script that never runs: is it registered (regenerate the reflection, rebuild), on an entity of the *running* scene (not a suspended one), not pending destroy, and did `OnCreate` find what it needs (are its references set)?

## Not there yet

- **No per-step hook** (`OnFixedUpdate`), no enable / disable or late-update hooks, no hook when a scene is suspended or resumed. Drawing is editor-only (`OnDrawGizmos`); no runtime debug draw.
- **No timers, tweens or coroutines** (G6): member timers and `deltaTime`.
- **No animation events** (AN6).
- **No event queue** on the session or the scene.
- **Property types:** no lists of `ComponentRef<T>` (use `std::vector<EntityRef>`), no `Required` list, no maps.
- **3D physics sends trigger events only**; no contact points or hit speed.
- **Compiled in:** a change needs a rebuild and an editor restart; no game DLL or hot reload (E7).

## Adding a hook

1. Add a `protected virtual` empty function to `ScriptableEntity` (`On...`), documented with when it is called.
2. Call it from the one place that owns the moment: the script stage for frame hooks, `Scene::NotifyScripts` for events. Never outside a stage: structural changes are only deferred inside one.
3. `Scene` is a friend of `ScriptableEntity`: no public API is needed.
4. Add a row to [Every function you can override](#every-function-you-can-override) and to [Scene, ECS and systems](SceneAndECS.md#scripts), and a use in the [Test bed](TestBed.md) (a script in `Sample/Game/src/Scripts` and a scene).
