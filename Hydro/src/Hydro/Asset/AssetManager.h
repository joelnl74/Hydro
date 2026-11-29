#pragma once
#include "Hydro/Asset/AssetRegistry.h"
#include "Hydro/Core/Base.h"

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <type_traits>

namespace Hydro
{
	struct AssetScanInfo
	{
		size_t AssetCount = 0;       // files registered, missing ones not included
		size_t NewHandles = 0;
		size_t DuplicateHandles = 0;
		size_t MissingAssets = 0;
		size_t OrphanSidecars = 0;
	};

	enum class AssetLoadState : uint8_t
	{
		NotLoaded,
		Loaded,
		Failed,    // logged once; retried when the file changes
		Missing
	};

	class AssetManager
	{
	public:
		static void Init();
		static void Shutdown();

		static void OnProjectOpened(const std::filesystem::path& assetDirectory);
		static void OnProjectClosed();
		static bool IsProjectOpen();
		// Empty when no project is open.
		static const std::filesystem::path& GetAssetDirectory();

		// A duplicate handle (a copy) gets a new one; files that are gone stay registered as missing.
		static AssetScanInfo Rescan();

		// Registers `file` when it is in the asset folder; 0 for non-assets and images that don't exist.
		static AssetHandle ImportAsset(const std::filesystem::path& file);

		// Keeps every handle. Fails (logged, nothing changed) when `to` exists, a path is outside the folder or the type changes.
		static bool MoveAsset(const std::filesystem::path& from, const std::filesystem::path& to);
		static bool MoveAsset(AssetHandle handle, const std::filesystem::path& to);

		// The handle stays registered as missing, so references report a missing asset instead of showing "none".
		static bool DeleteAsset(const std::filesystem::path& file);
		static bool DeleteAsset(AssetHandle handle);

		static void BindHandle(Asset& asset, const std::filesystem::path& file);

		// 0 when not registered.
		static AssetHandle FindHandle(const std::filesystem::path& file);
		static const AssetMetadata* GetMetadata(AssetHandle handle);
		static bool IsAssetHandleValid(AssetHandle handle);
		static std::filesystem::path GetAbsolutePath(AssetHandle handle);

		static const AssetRegistry& GetRegistry();

		// Reads the disk: for scene loading and the editor, never per frame. nullptr when missing, unreadable or not a T.
		template<typename T>
		static Ref<T> GetAsset(AssetHandle handle)
		{
			static_assert(std::is_base_of<Asset, T>::value, "AssetManager::GetAsset: T must derive from Asset");
			return std::static_pointer_cast<T>(LoadAsset(handle, T::GetStaticType()));
		}

		// Never touches the disk or logs: the one for render code.
		template<typename T>
		static Ref<T> GetLoadedAsset(AssetHandle handle)
		{
			static_assert(std::is_base_of<Asset, T>::value, "AssetManager::GetLoadedAsset: T must derive from Asset");
			return std::static_pointer_cast<T>(FindLoadedAsset(handle, T::GetStaticType()));
		}

		// Holders of the old object keep it. nullptr on failure.
		template<typename T>
		static Ref<T> ReloadAsset(AssetHandle handle)
		{
			static_assert(std::is_base_of<Asset, T>::value, "AssetManager::ReloadAsset: T must derive from Asset");
			return std::static_pointer_cast<T>(LoadAsset(handle, T::GetStaticType(), true));
		}

		// Records the new file version so the next GetAsset doesn't reload the editor's own write.
		static void MarkSaved(AssetHandle handle);

		// Made in code, no file: never scanned, reloaded or saved. 0 without a project.
		static AssetHandle AddMemoryAsset(const Ref<Asset>& asset);
		static void RemoveMemoryAsset(AssetHandle handle);
		static bool IsMemoryAsset(AssetHandle handle);

		static AssetLoadState GetLoadState(AssetHandle handle);
		static size_t GetLoadedAssetCount();

	private:
		static Ref<Asset> LoadAsset(AssetHandle handle, AssetType type, bool force = false);
		static Ref<Asset> FindLoadedAsset(AssetHandle handle, AssetType type);
	};
}
