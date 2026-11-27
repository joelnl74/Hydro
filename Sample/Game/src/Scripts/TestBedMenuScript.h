#pragma once

#include "Hydro.h"
#include "Scripts/SpinScript.h"

#include <cstdint>
#include <cstdio>
#include <random>
#include <string>
#include <vector>

namespace Hydro
{
	// The test bed's menu, on its canvas: a button per feature test scene (TestScenes, opened over this scene) and per
	// action below. F1 shows or hides it, Esc hides it. A new feature test is a scene plus a line in TestScenes.
	HY_SCRIPT()
	class TestBedMenuScript : public ScriptableEntity
	{
	public:
		HY_PROPERTY(Tooltip("Scene file names (no extension), one Open button each"))
		std::vector<std::string> TestScenes;
		HY_PROPERTY(Required, Tooltip("A hidden button with a child named Label; copied for every entry"))
		EntityRef ButtonTemplate;
		HY_PROPERTY(Tooltip("Text saying what the last button did"))
		EntityRef Status;
		HY_PROPERTY(Tooltip("Text with the frame time and the entity count, refreshed twice a second"))
		EntityRef Stats;
		HY_PROPERTY(Tooltip("Turned on and off by the Spin button"))
		ComponentRef<SpinScript> Spinner;
		HY_PROPERTY(Range(1, 1000), Tooltip("Sprites one press of Spawn adds"))
		int SpawnCount = 50;
		HY_PROPERTY(Tooltip("Half the width and height of the area spawned sprites appear in, world units"))
		glm::vec2 SpawnArea{ 8.0f, 4.5f };

	protected:
		void OnCreate() override
		{
			m_ToggleDown = true; // a key held when the scene starts doesn't count
			BuildButtons();
			UI::Focus(m_FirstButton);
			SetText(Status, "Arrows move, Enter presses, F1 shows or hides the menu");
		}

		void OnUpdate(float deltaTime) override
		{
			const bool down = Input::IsKeyPressed(KeyCode::F1);
			const bool pressed = down && m_ToggleDown == false;
			m_ToggleDown = down;
			if (pressed)
			{
				Show(UI::IsVisible(GetEntity()) == false);
			}

			m_StatsTime += deltaTime;
			m_StatsFrames++;
			if (m_StatsTime >= 0.5f)
			{
				RefreshStats();
				m_StatsTime = 0.0f;
				m_StatsFrames = 0;
			}
		}

		bool OnUIEvent(const UIEvent& event) override
		{
			switch (event.Type)
			{
			case UIEventType::Submit:
				if (event.Name.empty())
				{
					UI::Focus(m_FirstButton);
					return true;
				}
				Run(event.Name);
				return true;
			case UIEventType::Cancel:
				Show(false);
				return true;
			default:
				return false;
			}
		}

	private:
		struct Action
		{
			const char* Event;
			const char* Label;
		};

		// The actions of the test bed scene itself; scene buttons come first, from TestScenes.
		static constexpr Action s_Actions[] = {
			{ "Spawn", "Spawn sprites" },
			{ "Clear", "Clear sprites" },
			{ "Spin", "Toggle spin" },
			{ "Restart", "Restart run" },
			{ "Quit", "Quit" },
		};

		void BuildButtons()
		{
			Entity buttonTemplate = ButtonTemplate.Get();
			if (buttonTemplate.IsValid() == false || buttonTemplate.HasComponent<UIButtonComponent>() == false)
			{
				HY_WARN("TestBedMenuScript: ButtonTemplate is empty or has no UIButtonComponent; no buttons");
				return;
			}

			// Each copy goes right after the one before it, so the buttons keep the list's order.
			Entity previous = buttonTemplate;
			for (const std::string& scene : TestScenes)
			{
				if (scene.empty() == false)
				{
					previous = AddButton(previous, "Scene:" + scene, "Open " + scene);
				}
			}
			for (const Action& action : s_Actions)
			{
				previous = AddButton(previous, action.Event, action.Label);
			}
		}

		Entity AddButton(Entity after, const std::string& event, const std::string& label)
		{
			Scene& scene = *GetEntity().GetScene();
			Entity button = scene.DuplicateEntity(after);
			if (button.IsValid() == false)
			{
				return after;
			}
			button.GetComponent<TagComponent>().Tag = "Button " + label;
			button.GetComponent<UIButtonComponent>().Event = event;
			UI::SetVisible(button, true);
			UI::SetText(button.FindChild("Label"), label);
			if (m_FirstButton.IsValid() == false)
			{
				m_FirstButton = button;
			}
			return button;
		}

		void Show(bool show)
		{
			UI::SetVisible(GetEntity(), show);
			if (show)
			{
				UI::Focus(m_FirstButton);
			}
		}

		void Run(const std::string& event)
		{
			static const std::string scenePrefix = "Scene:";
			if (event.compare(0, scenePrefix.size(), scenePrefix) == 0)
			{
				const std::string scene = event.substr(scenePrefix.size());
				SetText(Status, "Opening " + scene + " (Esc comes back)");
				SceneTransition::Push(scene);
			}
			else if (event == "Spawn")
			{
				Spawn();
			}
			else if (event == "Clear")
			{
				Clear();
			}
			else if (event == "Spin")
			{
				SpinScript* spinner = Spinner.Get();
				if (spinner == nullptr)
				{
					SetText(Status, "Spinner is empty");
					return;
				}
				spinner->Spinning = spinner->Spinning == false;
				SetText(Status, spinner->Spinning ? "Spinning" : "Stopped");
			}
			else if (event == "Restart")
			{
				SceneTransition::Restart();
			}
			else if (event == "Quit")
			{
				SceneTransition::Quit();
			}
			else
			{
				SetText(Status, "No action for '" + event + "'");
			}
		}

		void Spawn()
		{
			Scene& scene = *GetEntity().GetScene();
			std::uniform_real_distribution<float> unit(-1.0f, 1.0f);
			std::uniform_real_distribution<float> shade(0.35f, 1.0f);
			for (int i = 0; i < SpawnCount; i++)
			{
				Entity sprite = scene.CreateEntity("Spawned Sprite");
				TransformComponent& transform = sprite.AddComponent<TransformComponent>();
				transform.Translation = { unit(m_Random) * SpawnArea.x, unit(m_Random) * SpawnArea.y, 0.0f };
				transform.Rotation.z = unit(m_Random) * glm::pi<float>();
				transform.Scale = glm::vec3(0.35f);
				SpriteRendererComponent& renderer = sprite.AddComponent<SpriteRendererComponent>();
				renderer.Color = { shade(m_Random), shade(m_Random), shade(m_Random), 1.0f };
				m_Spawned.push_back(sprite.GetUUID());
			}
			SetText(Status, "Spawned " + std::to_string(SpawnCount) + " (" + std::to_string(m_Spawned.size()) + " in all)");
		}

		void Clear()
		{
			Scene& scene = *GetEntity().GetScene();
			for (UUID id : m_Spawned)
			{
				Entity sprite = scene.GetEntityByUUID(id);
				if (sprite.IsValid())
				{
					scene.DestroyEntity(sprite);
				}
			}
			SetText(Status, "Cleared " + std::to_string(m_Spawned.size()));
			m_Spawned.clear();
		}

		void RefreshStats()
		{
			Scene& scene = *GetEntity().GetScene();
			const float frameMs = m_StatsFrames > 0 ? 1000.0f * m_StatsTime / (float)m_StatsFrames : 0.0f;
			const float fps = frameMs > 0.0f ? 1000.0f / frameMs : 0.0f;
			char text[160];
			std::snprintf(text, sizeof(text), "%.2f ms  %.0f fps  |  %zu entities  |  scene %s, depth %u", frameMs, fps,
				scene.GetEntityOrder().size(), scene.GetName().c_str(), SceneTransition::GetDepth());
			SetText(Stats, text);
		}

		static void SetText(const EntityRef& target, const std::string& text)
		{
			UI::SetText(target.Get(), text);
		}

		Entity m_FirstButton;
		std::vector<UUID> m_Spawned;
		std::mt19937 m_Random{ 1234u }; // fixed seed: the same sprites every run
		bool m_ToggleDown = false;
		float m_StatsTime = 0.0f;
		int m_StatsFrames = 0;
	};
}
