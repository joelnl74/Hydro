#pragma once
#include "Hydro/Asset/Asset.h"
#include "Hydro/Core/Base.h"
#include "Hydro/Renderer/Lighting.h"
#include "Hydro/Renderer/PostProcess.h"

#include <cstdint>
#include <filesystem>

namespace Hydro
{
	struct RenderProfileData
	{
		// Override off: the Global lights are the ambient, no fog.
		SceneEnvironment Environment;
		ScenePostProcess PostProcess;
		bool operator==(const RenderProfileData& other) const { return Environment == other.Environment && PostProcess == other.PostProcess; }
		bool operator!=(const RenderProfileData& other) const { return (*this == other) == false; }
	};

	enum class RenderLookSource : uint8_t
	{
		// The scene's own values (Scene::GetEnvironment / GetPostProcess)
		Scene = 0,
		// The scene's render profile; its own values while the profile isn't loaded
		Profile
	};

	// The default uses none (the scene's own values).
	struct SceneLook
	{
		// a RenderProfile (.hyrender); 0 = none
		AssetHandle Profile = 0;
		RenderLookSource Environment = RenderLookSource::Scene;
		RenderLookSource PostProcess = RenderLookSource::Scene;
		bool operator==(const SceneLook& other) const { return Profile == other.Profile && Environment == other.Environment && PostProcess == other.PostProcess; }
		bool operator!=(const SceneLook& other) const { return (*this == other) == false; }
	};

	// Resolved by the scene every frame, so SetData changes every scene using it at once.
	class RenderProfile : public Asset
	{
	public:
		explicit RenderProfile(const RenderProfileData& data)
			: m_Data(data) {}

		RenderProfile(const RenderProfile&) = delete;
		RenderProfile& operator=(const RenderProfile&) = delete;

		// nullptr (logged) when it can't be read.
		static Ref<RenderProfile> LoadUncached(const std::filesystem::path& path);

		static AssetType GetStaticType() { return AssetType::RenderProfile; }
		AssetType GetType() const override { return GetStaticType(); }

		const RenderProfileData& GetData() const { return m_Data; }
		void SetData(const RenderProfileData& data) { m_Data = data; }

	private:
		RenderProfileData m_Data;
	};
}
