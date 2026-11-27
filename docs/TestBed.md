# Test bed

The engine's own test bed is the **Sample** workspace in this repository: a small game (`Sample/Game`) and project (`Sample/Project`) that exist only to try engine features. It never depends on a game: games live in their own repositories and test their own content there.

## Running it

1. `scripts\Build.bat Debug` (the engine repository's workspace is the Sample's).
2. Start Oxygen (`scripts\RunOxygen.bat`) and open `Sample/Project/Sample.hyproj` from the hub (it is the workspace's default project).
3. The start scene is **TestBed**. Press **Play**.

The standalone player works too: `scripts\Package.bat Release` packages the Sample and starts on TestBed.

## The TestBed scene

A 2D scene (orthographic camera) with an orange **Spinner** (`SpinScript`) and the **Test Bed Menu**, a runtime UI canvas on the left with `TestBedMenuScript`. A second canvas, **Test Bed Overlay**, shows the frame time, the entity count, the scene's name and the scene stack's depth in the top right.

| Control | What it does |
| --- | --- |
| Arrows / WASD, mouse | Move the focus between the menu's buttons |
| Enter / Space / Z, click | Press the focused button |
| Esc / Backspace / X | Hide the menu |
| F1 | Show or hide the menu |

| Button | What it does | What to check |
| --- | --- | --- |
| **Open &lt;Scene&gt;** | One per entry of the menu's `TestScenes`: pushes that scene over the test bed (`SceneTransition::Push`) | The scene loads; Esc in it comes back with the menu as it was (the test bed was suspended, not reloaded) |
| **Spawn sprites** | Creates `SpawnCount` flat-colour sprites at random in `SpawnArea` (fixed seed) | Entity count goes up; the frame time with many quads |
| **Clear sprites** | Destroys the spawned sprites | Entity count back down; nothing left behind |
| **Toggle spin** | Turns the Spinner's `SpinScript::Spinning` on and off through a `ComponentRef<SpinScript>` | Script properties change at runtime; references resolve in the play copy |
| **Restart run** | `SceneTransition::Restart()`: a new run on the start scene | Everything is back to the scene file's state |
| **Quit** | `SceneTransition::Quit()`: stops Play in the editor, closes the player | |

The menu's buttons are made at runtime: `TestBedMenuScript` copies the hidden **Button Template** (a button with a child named `Label`) once per entry with `Scene::DuplicateEntity`, inside **Button List**, a vertical layout group. So the menu itself also exercises duplication, layout groups, keyboard and pointer focus, `OnUIEvent`, `UI::SetText` / `SetVisible` / `Focus` and input capture.

## Feature test scenes

| Scene | What it tests | How to use it |
| --- | --- | --- |
| **Physics2D** | Box2D: static ground, walls and a ramp, twelve dynamic boxes | Open it from the menu (or play it on its own); the boxes fall, tumble and slide down the ramp. Esc goes back |

Every feature test scene has an entity with `TestSceneScript`: Esc pops back to the menu, or, when the scene was played on its own, opens its `MenuScene` (TestBed).

## Adding a feature test

1. **A scene.** In Oxygen, **File > New Empty Scene**, build what exercises the feature, save it in `Sample/Project/Assets/Scenes/<Name>.hyscene`.
2. **A way back.** Add an entity with `TestSceneScript` (Add Component > Script).
3. **On the menu.** Open TestBed, select **Test Bed Menu** and add `<Name>` to `TestScenes` in its `TestBedMenuScript` section; save.
4. **Code, if the feature needs some to be exercised** (a toggle, a spawner): a script in `Sample/Game/src/Scripts/`, marked `HY_SCRIPT()`; rebuild (the generator registers it). An action that belongs on the TestBed scene itself is an entry in `TestBedMenuScript`'s `s_Actions` and a branch in its `Run`.
5. **This page.** A row in the table above: the scene, what it tests and how to use it.

Assets a test needs go in `Sample/Project/Assets` (fonts in `Assets/Fonts`, made with `scripts/make_bmfont.py`). Keep the test bed small and deterministic: plain shapes and flat colours unless the feature is about textures, fixed seeds, no game art.

## Known gaps

- Only 2D so far: no 3D meshes, materials, lighting, shadows or post-processing scenes yet (they need small engine-owned models and textures in the Sample).
- No audio scene yet.
- Nothing is checked automatically: CI builds the Sample and validates its project (`scripts/validate_project.py`), but doesn't play the scenes.
