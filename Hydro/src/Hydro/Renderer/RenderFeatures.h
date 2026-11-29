#pragma once
#include <cstdint>
#include <string>

namespace Hydro
{
	enum class DepthMode : uint8_t
	{
		Off = 0,
		Shared
	};

	enum class SpriteSortMode : uint8_t
	{
		SortOrder = 0, // SortOrder, then Z, then standing sprites far to near (the 2D order)
		ViewDepth      // by distance to the camera; SortOrder only breaks ties (3D)
	};

	enum class LightingMode : uint8_t
	{
		None = 0,
		LightBuffer2D, // 2D lights drawn into a light buffer multiplied over the view
		Forward        // directional, point and spot lights in the sprite and mesh shaders
	};

	// Without shared depth everything is drawn Translucent, except Additive.
	enum class SpriteDrawMode : uint8_t
	{
		Translucent = 0, // depth test, no depth write, alpha blended, after the cut-out sprites (particles, effects)
		Decal,           // the same, but before the cut-out sprites: ground, roads, flat decals in painter's order
		Cutout,          // depth test and write; pixels with alpha under 0.5 are discarded (standing sprites)
		FadedCutout,     // Cutout with the quad's alpha as a screen-door fade (Opacity below 1); after the cut-outs
		Additive         // colour times alpha added onto what is behind: among the translucent ones, depth tested, unlit
	};

	enum class SpriteAlphaDefault : uint8_t
	{
		Translucent = 0,
		Cutout
	};

	// Needs forward lighting and shared depth.
	enum class ShadowMode : uint8_t
	{
		Off = 0,
		Sun // one shadow map for the main directional light, fitted around what the camera looks at
	};

	// Every lit sprite receives them.
	enum class SpriteShadowMode : uint8_t
	{
		None = 0, // sprites cast no shadow (meshes still do)
		AsDrawn,  // the quad as the camera sees it: cheap, but thin when the sun comes from the side
		FaceSun   // the quad turned about its feet to face the sun, so its shadow is always as wide as the sprite
	};

	enum class UprightSpriteMode : uint8_t
	{
		LeanToCamera = 0, // lean back with the camera's tilt so the quad faces it fully
		Vertical          // stand straight up and only turn about Z, like a cardboard standee; under 30 degrees of tilt
		                  // they still lean, so they never turn edge-on
	};

	struct RenderFeatureSettings
	{
		DepthMode Depth = DepthMode::Off;
		SpriteSortMode SpriteSorting = SpriteSortMode::SortOrder;
		LightingMode Lighting = LightingMode::LightBuffer2D;
		SpriteAlphaDefault DefaultSpriteAlpha = SpriteAlphaDefault::Translucent;
		bool Meshes = false; // MeshComponents are drawn; needs Depth = Shared
		ShadowMode Shadows = ShadowMode::Off; // needs Lighting = Forward and Depth = Shared
		SpriteShadowMode SpriteShadows = SpriteShadowMode::FaceSun; // only read with Shadows on
		UprightSpriteMode UprightSprites = UprightSpriteMode::LeanToCamera;
		// The scene renders into RGBA16F and a Tonemap pass writes the view's sRGB colour.
		bool HDR = false;
		// Needs HDR.
		bool Bloom = false;
		// Needs HDR and Depth = Shared.
		bool DepthOfField = false;
		// The Game camera moves in whole screen pixels and lighting is taken at texel centres (that half needs Lighting = Forward).
		bool PixelSnap = false;

		bool operator==(const RenderFeatureSettings& other) const
		{
			return Depth == other.Depth && SpriteSorting == other.SpriteSorting && Lighting == other.Lighting
				&& DefaultSpriteAlpha == other.DefaultSpriteAlpha && Meshes == other.Meshes
				&& Shadows == other.Shadows && SpriteShadows == other.SpriteShadows && UprightSprites == other.UprightSprites
				&& HDR == other.HDR && Bloom == other.Bloom && DepthOfField == other.DepthOfField
				&& PixelSnap == other.PixelSnap;
		}
		bool operator!=(const RenderFeatureSettings& other) const { return (*this == other) == false; }

		// Painter's order, the 2D light buffer, no depth.
		static RenderFeatureSettings Preset2D() { return {}; }
		static RenderFeatureSettings Preset3D()
		{
			RenderFeatureSettings settings;
			settings.Depth = DepthMode::Shared;
			settings.SpriteSorting = SpriteSortMode::ViewDepth;
			settings.Lighting = LightingMode::Forward;
			settings.DefaultSpriteAlpha = SpriteAlphaDefault::Cutout;
			settings.Meshes = true;
			settings.Shadows = ShadowMode::Sun;
			settings.SpriteShadows = SpriteShadowMode::FaceSun;
			settings.HDR = true;
			settings.Bloom = true;
			settings.DepthOfField = true;
			settings.PixelSnap = true;
			return settings;
		}
		// "2D", "3D" or "Custom".
		const char* GetPresetName() const
		{
			if (*this == Preset2D())
			{
				return "2D";
			}
			if (*this == Preset3D())
			{
				return "3D";
			}
			return "Custom";
		}
	};

	// Saved in the scene and copied on Play.
	struct SceneRenderSettings
	{
		// false: the scene uses the project's RendererSettings::Features.
		bool OverrideProject = false;
		RenderFeatureSettings Features;
	};

	enum class RenderValidationSeverity : uint8_t
	{
		Warning = 0, // the feature is kept
		Error        // the feature is left out; the frame still draws
	};

	struct RenderValidationMessage
	{
		RenderValidationSeverity Severity = RenderValidationSeverity::Warning;
		std::string Feature;
		std::string Text;
	};
}
