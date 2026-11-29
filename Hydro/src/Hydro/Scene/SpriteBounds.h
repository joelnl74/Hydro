#pragma once

#include <glm/glm.hpp>

#include <cstdint>

namespace Hydro
{
	class Entity;
	class Texture2D;

	class SpriteBounds
	{
	public:
		// Before its facing turns it.
		static glm::mat4 GetQuad(const glm::mat4& transform, const Texture2D* texture, uint32_t spriteIndex);
		// As of the last ResolveTransforms. False for Flat and Overlay sprites and entities without a sprite.
		static bool GetStanding(Entity entity, glm::vec3& foot, float& width, float& height);
	};
}
