#pragma once
#include <cstdint>

namespace Hydro
{
	enum class ImageFormat
	{
		None = 0,
		RGB,
		RGBA,
		RGBA16F,
		RGBA32F,
		RG32F,
		// One half float per pixel (the depth of field's circle of confusion)
		R16F,

		SRGB,

		// One signed 32-bit integer per pixel (entity IDs)
		R32I,

		DEPTH32F,
		DEPTH24STENCIL8,

		Depth = DEPTH24STENCIL8
	};

	enum class ImageUsage
	{
		None = 0,
		Texture,
		Attachment
	};

	enum class TextureWrap
	{
		None = 0,
		Clamp,
		Repeat
	};

	enum class TextureFilter
	{
		None = 0,
		Linear,
		Nearest
	};

	enum class TextureType
	{
		None = 0,
		Texture2D,
		TextureCube
	};

	// sRGB is part of the image (ImageSpecification::Format), not of this.
	struct TextureProperties
	{
		TextureWrap SamplerWrap = TextureWrap::Repeat;
		TextureFilter SamplerFilter = TextureFilter::Linear;
		// Not applied yet: textures have a single mip level.
		bool GenerateMips = false;
	};

	struct ImageSpecification
	{
		ImageFormat Format = ImageFormat::RGBA;
		ImageUsage Usage = ImageUsage::Texture;
		uint32_t Width = 0;
		uint32_t Height = 0;
		uint32_t Mips = 1;
		uint32_t Layers = 1;
	};
}
