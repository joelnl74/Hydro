#pragma once
#include <Hydro/Core/Base.h>
#include <Hydro/Renderer/RenderProfile.h>

#include <filesystem>
#include <string>

namespace Hydro
{
	class RenderLookUI
	{
	public:
		static bool DrawEnvironment(SceneEnvironment& environment);
		static bool DrawPostProcess(ScenePostProcess& postProcess);

		// An edit applies at once to every scene using it and marks it to be saved.
		static void EditProfile(const Ref<RenderProfile>& profile, bool environment = true, bool postProcess = true);
		// Call it once per frame from every window that edits profiles (`force`: write now).
		static void SaveEditedProfile(bool force);

		// 0 (logged) when it can't be written.
		static AssetHandle CreateProfile(const std::string& name, const RenderProfileData& data);
		static std::filesystem::path MakeUniqueProfilePath(const std::filesystem::path& folder, std::string name);
	};
}
