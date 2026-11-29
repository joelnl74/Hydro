#pragma once
#include <Hydro/Asset/Asset.h>
#include <Hydro/Core/Base.h>
#include <Hydro/Renderer/Texture2D.h>

namespace Hydro
{
	struct Thumbnail
	{
		// Null while pending and when the file can't be read.
		Ref<Texture2D> Texture;
		bool Pending = false;
		bool IsSheet = false;
	};

	// Keyed by handle and baked to .hydro/thumbnails so they aren't decoded again. A changed image rebakes.
	class ThumbnailManager
	{
	public:
		// Call it every frame the thumbnail is shown. Non-images give an empty Thumbnail.
		static const Thumbnail& Get(AssetHandle handle);

		// The files stay.
		static void Clear();
	};
}
