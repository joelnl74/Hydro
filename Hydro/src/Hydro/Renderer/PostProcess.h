#pragma once

#include <glm/glm.hpp>

namespace Hydro
{
	// Saved only when it differs from the defaults. Read by views with HDR on.
	struct ScenePostProcess
	{
		// EV: the HDR colour is multiplied by 2^Exposure before the tonemap.
		float Exposure = 0.0f;

		// a quick off switch for comparisons; the feature stays on
		bool Bloom = true;
		// Linear HDR brightness (its brightest channel) where the glow starts
		float BloomThreshold = 1.0f;
		// 0..1 of the threshold: how softly it starts (no hard edge, no flicker)
		float BloomKnee = 0.5f;
		// How much of the glow is added
		float BloomIntensity = 0.6f;
		// How far each level spreads (the upsample filter's size), 0.5..2
		float BloomRadius = 1.0f;

		// Distances are metres along the view from where it meets the ground, on both sides.
		// a quick off switch for comparisons; the feature stays on
		bool DepthOfField = true;
		// Metres in front of the focus point that stay sharp
		float DofNearStart = 8.0f;
		// Metres behind the focus point that stay sharp
		float DofFarStart = 6.0f;
		// Metres beyond either start over which the blur grows to its largest
		float DofRange = 10.0f;
		// The largest blur radius, in percent of the view's height (0.6 = 6.5 px at 1080 lines)
		float DofMaxRadius = 0.6f;

		// The Editor view leaves it out unless Effects > Post-Processing is on.
		// How dark the corners get (0 = none, 1 = black)
		float VignetteIntensity = 0.0f;
		// Where the darkening starts: 0 = the centre, 1 = the corners
		float VignetteRadius = 0.55f;
		// Over how much further it reaches its full darkness
		float VignetteSoftness = 0.5f;

		// The defaults change nothing. White balance and contrast act before the roll-off; lift, gamma, gain and saturation after.
		// a quick off switch for comparisons
		bool Grading = true;
		// -1 (cooler, bluer) .. 1 (warmer, more orange)
		float Temperature = 0.0f;
		// -1 (greener) .. 1 (more magenta)
		float Tint = 0.0f;
		// 1 = as is; above 1 darker darks and brighter lights around middle grey
		float Contrast = 1.0f;
		// 0 = grey, 1 = as is, 2 = twice as colourful
		float Saturation = 1.0f;
		// Added to the darks (fades out towards white): -0.2 .. 0.2 per channel
		glm::vec3 Lift{ 0.0f };
		// The mid-tones: above 1 brighter, below 1 darker, per channel
		glm::vec3 Gamma{ 1.0f };
		// Multiplies everything (mostly the lights), per channel
		glm::vec3 Gain{ 1.0f };

		bool operator==(const ScenePostProcess& other) const
		{
			return Exposure == other.Exposure && Bloom == other.Bloom && BloomThreshold == other.BloomThreshold
				&& BloomKnee == other.BloomKnee && BloomIntensity == other.BloomIntensity && BloomRadius == other.BloomRadius
				&& DepthOfField == other.DepthOfField && DofNearStart == other.DofNearStart && DofFarStart == other.DofFarStart
				&& DofRange == other.DofRange && DofMaxRadius == other.DofMaxRadius && VignetteIntensity == other.VignetteIntensity
				&& VignetteRadius == other.VignetteRadius && VignetteSoftness == other.VignetteSoftness
				&& Grading == other.Grading && Temperature == other.Temperature && Tint == other.Tint && Contrast == other.Contrast
				&& Saturation == other.Saturation && Lift == other.Lift && Gamma == other.Gamma && Gain == other.Gain;
		}
		bool operator!=(const ScenePostProcess& other) const { return (*this == other) == false; }
	};
}
