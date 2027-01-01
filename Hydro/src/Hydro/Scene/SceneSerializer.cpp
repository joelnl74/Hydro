#include "hypch.h"
#include "Hydro/Utils/FileSystem.h"
#include "SceneSerializer.h"
#include "EntitySerializer.h"

#include "Hydro/Asset/AssetManager.h"
#include "Hydro/Asset/AssetMetaSerializer.h"
#include "Hydro/Project/Project.h"
#include "Hydro/Renderer/RenderFeatureSerializer.h"
#include "Hydro/Renderer/RenderProfileSerializer.h"
#include "Hydro/Utils/YAMLConversions.h"

namespace Hydro
{
	SceneSerializer::SceneSerializer(const Ref<Scene>& scene)
		: m_Scene(scene)
	{
	}

	bool SceneSerializer::Serialize(const std::filesystem::path& filepath)
	{
		if (Project::RefusesWrite("the scene", filepath))
		{
			return false;
		}

		// The file's asset handle comes first (AssetMetaSerializer reads only the first line): the one it
		// already has when the file is overwritten, a new one for a new file.
		const AssetHandle handle = AssetManager::ImportAsset(filepath);

		YAML::Emitter out;
		out << YAML::BeginMap;
		out << YAML::Key << AssetMetaSerializer::HandleKey << YAML::Value << (uint64_t)handle;
		out << YAML::Key << "Scene" << YAML::Value << m_Scene->GetName();
		SerializeSettings(out, *m_Scene);
		out << YAML::Key << "Entities" << YAML::Value << YAML::BeginSeq;

		// List order. Raw registry entities without an ID are runtime-only and not saved.
		const std::vector<entt::entity>& entities = m_Scene->GetEntityOrder();

		for (entt::entity handle : entities)
		{
			EntitySerializer::Serialize(out, Entity{ handle, m_Scene.get() });
		}

		out << YAML::EndSeq;
		out << YAML::EndMap;

		if (out.good() == false || FileSystem::WriteTextFileAtomic(filepath, out.c_str()) == false)
		{
			HY_CORE_ERROR("SceneSerializer: could not save '{}'", filepath.string());
			return false;
		}

		HY_CORE_INFO("Saved scene '{}' ({} entities) to {}", m_Scene->GetName(), entities.size(), filepath.string());
		return true;
	}

	bool SceneSerializer::Deserialize(const std::filesystem::path& filepath)
	{
		YAML::Node data;
		try
		{
			data = YAML::LoadFile(filepath.string());
		}
		catch (const YAML::Exception& e)
		{
			HY_CORE_ERROR("SceneSerializer: failed to load '{}': {}", filepath.string(), e.what());
			return false;
		}

		if (data.IsMap() == false || data["Scene"].IsScalar() == false ||
			(filepath.extension() == ".autosave" && data["Entities"].IsSequence() == false))
		{
			HY_CORE_ERROR("SceneSerializer: '{}' is not a Hydro scene file", filepath.string());
			return false;
		}

		m_Scene->SetName(data["Scene"].as<std::string>());

		DeserializeSettings(data, *m_Scene);

		size_t count = 0;
		if (auto entities = data["Entities"])
		{
			try
			{
				for (auto entityNode : entities)
				{
					EntitySerializer::Deserialize(entityNode, *m_Scene, true);
					count++;
				}
			}
			catch (const YAML::Exception& e)
			{
				HY_CORE_ERROR("SceneSerializer: bad entity data in '{}': {}", filepath.string(), e.what());
				return false;
			}
		}

		// Every entity exists now: make the list depth-first and impossible parents roots (warned). A file Hydro wrote
		// comes out unchanged.
		m_Scene->RepairHierarchy();

		HY_CORE_INFO("Loaded scene '{}' ({} entities) from {}", m_Scene->GetName(), count, filepath.string());
		return true;
	}

	void SceneSerializer::SerializeSettings(YAML::Emitter& out, const Scene& scene)
	{
		// Only written when the scene overrides the project's render features.
		const SceneRenderSettings& renderSettings = scene.GetRenderSettings();
		if (renderSettings.OverrideProject)
		{
			out << YAML::Key << "RenderSettings" << YAML::Value << YAML::BeginMap;
			out << YAML::Key << "OverrideProject" << YAML::Value << true;
			out << YAML::Key << "Features" << YAML::Value;
			RenderFeatureSerializer::Serialize(out, renderSettings.Features);
			out << YAML::EndMap;
		}
		// Only written when the scene uses a render profile.
		const SceneLook& look = scene.GetLook();
		if (look != SceneLook{})
		{
			out << YAML::Key << "Look" << YAML::Value << YAML::BeginMap;
			if ((uint64_t)look.Profile != 0)
			{
				out << YAML::Key << "ProfileHandle" << YAML::Value << (uint64_t)look.Profile;
			}
			out << YAML::Key << "Environment" << YAML::Value << RenderProfileSerializer::LookSourceToString(look.Environment);
			out << YAML::Key << "PostProcess" << YAML::Value << RenderProfileSerializer::LookSourceToString(look.PostProcess);
			out << YAML::EndMap;
		}
		// The scene's own ambient and fog, also when a profile overrides them. Only written when the scene sets them.
		const SceneEnvironment& environment = scene.GetEnvironment();
		if (environment.Override)
		{
			out << YAML::Key << "Environment" << YAML::Value;
			RenderProfileSerializer::SerializeEnvironment(out, environment);
		}
		// Only when it differs from the defaults.
		const ScenePostProcess& postProcess = scene.GetPostProcess();
		if (postProcess != ScenePostProcess{})
		{
			out << YAML::Key << "PostProcess" << YAML::Value;
			RenderProfileSerializer::SerializePostProcess(out, postProcess);
		}
	}

	void SceneSerializer::DeserializeSettings(const YAML::Node& data, Scene& scene)
	{
		// Missing: the scene uses the project's render features.
		SceneRenderSettings renderSettings;
		YAML::Node renderNode = data["RenderSettings"];
		if (renderNode && renderNode.IsMap())
		{
			if (auto overrideNode = renderNode["OverrideProject"])
			{
				renderSettings.OverrideProject = overrideNode.as<bool>(false);
			}
			if (auto featuresNode = renderNode["Features"])
			{
				RenderFeatureSerializer::Deserialize(featuresNode, renderSettings.Features);
			}
		}
		scene.SetRenderSettings(renderSettings);

		// Missing: the Global lights are the ambient light and there is no fog.
		scene.SetEnvironment(RenderProfileSerializer::DeserializeEnvironment(data["Environment"]));
		scene.SetPostProcess(RenderProfileSerializer::DeserializePostProcess(data["PostProcess"]));

		// Missing: no profile, the scene's own values.
		SceneLook look;
		YAML::Node lookNode = data["Look"];
		if (lookNode && lookNode.IsMap())
		{
			if (auto profileNode = lookNode["ProfileHandle"])
			{
				look.Profile = AssetHandle(profileNode.as<uint64_t>(0));
			}
			if (auto environmentSource = lookNode["Environment"])
			{
				look.Environment = RenderProfileSerializer::LookSourceFromString(environmentSource.as<std::string>("Scene"));
			}
			if (auto postProcessSource = lookNode["PostProcess"])
			{
				look.PostProcess = RenderProfileSerializer::LookSourceFromString(postProcessSource.as<std::string>("Scene"));
			}
		}
		// Loaded now (a profile that can't be loaded is logged by the manager), so the renderer finds it.
		// The handle is kept either way: the scene's own values are drawn until the file is back.
		if ((uint64_t)look.Profile != 0)
		{
			AssetManager::GetAsset<RenderProfile>(look.Profile);
		}
		scene.SetLook(look);
	}
}
