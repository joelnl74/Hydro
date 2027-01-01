// Standalone C++17 test. Run with the path of a new, disposable directory.
#include "Hydro/Utils/FileSystem.h"
#include "Utilities/SceneRecovery.h"

#include <cassert>
#include <chrono>
#include <fstream>
#include <iterator>
#if defined(__unix__) || defined(__APPLE__)
#include <csignal>
#include <sys/resource.h>
#endif

static std::string Read(const std::filesystem::path& path)
{
	std::ifstream file(path);
	return { std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>() };
}

int main(int argc, char** argv)
{
	using namespace Hydro;
	if (argc != 2)
	{
		return 1;
	}
	const std::filesystem::path root = argv[1];
	if (std::filesystem::create_directory(root) == false)
	{
		return 1;
	}

	const auto scene = root / "Scenes" / "Lake.hyscene";
	const auto recovery = SceneRecovery::PathFor(scene);
	assert(FileSystem::WriteTextFileAtomic(scene, "saved"));
	assert(SceneRecovery::IsNewer(scene) == false);
	assert(FileSystem::WriteTextFileAtomic(recovery, "unsaved"));
	assert(Read(scene) == "saved");
	const auto savedTime = std::filesystem::last_write_time(scene);
	std::filesystem::last_write_time(recovery, savedTime);
	assert(SceneRecovery::IsNewer(scene) == false);
	std::filesystem::last_write_time(recovery, savedTime + std::chrono::seconds(5));
	assert(SceneRecovery::IsNewer(scene));
	assert(Read(recovery) == "unsaved");

	// A previous interrupted write must not block a save or get mistaken for our temporary file.
	const auto stale = scene.parent_path() / "Lake.hyscene.tmp";
	std::ofstream(stale) << "stale";
	assert(FileSystem::WriteTextFileAtomic(scene, "updated"));
	assert(Read(scene) == "updated" && Read(stale) == "stale");
	const auto renamed = scene.parent_path() / "River.hyscene";
	assert(SceneRecovery::FollowRename(scene, renamed));
	assert(Read(SceneRecovery::PathFor(renamed)) == "unsaved");
	assert(FileSystem::WriteTextFileAtomic(recovery, "newer"));
	assert(SceneRecovery::FollowRename(renamed, scene) == false);
	assert(Read(recovery) == "newer" && Read(SceneRecovery::PathFor(renamed)) == "unsaved");
	assert(SceneRecovery::Discard(scene));
	assert(std::filesystem::exists(recovery) == false);

	// Force publication to fail, then a buffered write to fail on close.
	const auto blocked = root / "occupied";
	std::filesystem::create_directory(blocked);
	assert(FileSystem::WriteTextFileAtomic(blocked, "test") == false);
	assert(std::filesystem::is_directory(blocked));
	assert(std::filesystem::exists(root / "occupied.tmp") == false);
#if defined(__unix__) || defined(__APPLE__)
	std::signal(SIGXFSZ, SIG_IGN);
	struct rlimit limit = { 8, 8 };
	assert(setrlimit(RLIMIT_FSIZE, &limit) == 0);
	assert(FileSystem::WriteTextFileAtomic(scene, std::string(2048, 'x')) == false);
	assert(Read(scene) == "updated");
	assert(std::filesystem::exists(scene.parent_path() / "Lake.hyscene.tmp1") == false);
#endif
	std::filesystem::remove_all(root);
	return 0;
}
