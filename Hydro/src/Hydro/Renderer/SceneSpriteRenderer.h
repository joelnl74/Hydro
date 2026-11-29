#pragma once

#include "Hydro/Scene/Components/Components.h"
#include "Hydro/Scene/ParticleSimulation2D.h"
#include "Hydro/Renderer/RenderFeatures.h"
#include "Hydro/Renderer/Texture2D.h"

#include <entt.hpp>
#include <glm/glm.hpp>

#include <cmath>
#include <cstdint>
#include <vector>

namespace Hydro
{
	class Scene;

	struct SceneCameraBasis
	{
		glm::mat3 Rotation{ 1.0f };          // the camera's rotation: what a Billboard quad turns by
		glm::mat3 Upright{ 1.0f };           // yaw and lean without roll: what an Upright quad turns by
		glm::vec2 GroundForward{ 0.0f, 1.0f }; // "into the screen" along the ground (unit length)
		glm::vec3 Position{ 0.0f };          // the camera's position (set by RenderEditor / RenderRuntime)
		glm::vec3 Forward{ 0.0f, 0.0f, -1.0f }; // where it looks (unit length): view-depth sorting measures along it

		static SceneCameraBasis Make(const glm::mat3& rotation, UprightSpriteMode upright);

		// Looking straight down without turning: every facing draws as authored.
		bool IsTopDown() const
		{
			const glm::mat3 difference = Rotation - glm::mat3(1.0f);
			for (int column = 0; column < 3; column++)
			{
				for (int row = 0; row < 3; row++)
				{
					if (std::abs(difference[column][row]) > 1.0e-5f)
					{
						return false;
					}
				}
			}
			return true;
		}

		// Where the view meets the ground (z = 0). A camera looking level or up measures from itself.
		glm::vec3 GetGroundFocus() const
		{
			if (Forward.z < -0.05f)
			{
				return Position + Forward * (-Position.z / Forward.z);
			}
			return Position;
		}
	};

	class SceneSpriteRenderer
	{
	public:
		// Once per frame before the Submit calls.
		void BeginFrame(Scene& scene, const RenderFeatureSettings& features, const SceneCameraBasis& camera);

		void SubmitSprites();
		// After the lighting is composited, so night doesn't darken them.
		void SubmitUnlitParticles();
		void SubmitOverlaySprites();

		// Moved so a sprite sheet's pivot sits on the entity.
		static glm::mat4 GetSpriteQuadTransform(const glm::mat4& transform, const Texture2D* texture, uint32_t spriteIndex);
		static glm::mat4 ApplyFacing(const glm::mat4& quad, SpriteFacing facing, const SceneCameraBasis& camera);

	private:
		struct SunShadowCasting
		{
			bool Sprites = false;                      // cut-out standing sprites cast (the feature is on, the sun casts)
			SpriteShadowMode Mode = SpriteShadowMode::FaceSun;
			glm::mat3 SunUpright{ 1.0f };              // FaceSun: what turns a flat quad to stand facing the sun
		};
		// Queued and drawn after the sprites so it doesn't split their draw calls.
		struct ShadowCasterQuad
		{
			glm::mat4 Transform{ 1.0f };
			Ref<Texture2D> Texture;
			TextureRect Rect;
			glm::vec4 Color{ 1.0f };
		};
		struct SpriteDrawItem
		{
			int32_t SortOrder = 0;
			float Z = 0.0f;
			uint32_t Index = 0; // storage order, so equal keys keep a stable order
			entt::entity Entity = entt::null;
			bool IsEmitter = false; // a ParticleEmitter2DComponent instead of a sprite
			bool Standing = false;  // Upright, Billboard or particles: sorted by Depth instead of Z
			float Depth = 0.0f;     // along SceneCameraBasis::GroundForward: larger is further away
			float ViewDepth = 0.0f; // along SceneCameraBasis::Forward from the camera (SpriteSortMode::ViewDepth): larger is further
			bool Cutout = false;    // drawn as a cut-out with shared depth (its AlphaMode, or the view's default)
			bool Additive = false;  // SpriteDrawMode::Additive (AlphaMode Additive, or an additive lit particle emitter)
		};

		void PrepareSunShadowCasting();
		static void SubmitParticles(const ParticleEmitter2DComponent& emitter, const ParticleSimulation2D::EmitterRuntime& runtime,
			const glm::vec3& origin, const SceneCameraBasis& camera);
		void SubmitSprite(const glm::mat4& transform, const SpriteRendererComponent& sprite, const SceneCameraBasis& camera,
			bool shadowCaster = false);
		// Null = a plain colour quad.
		static Ref<Texture2D> GetSpriteImage(const SpriteRendererComponent& sprite, TextureRect& rect);

		Scene* m_Scene = nullptr;
		RenderFeatureSettings m_Features;
		SceneCameraBasis m_Camera;
		SunShadowCasting m_SunShadows;
		// Reused every frame (capacity kept), so sorting allocates nothing once the scene is drawn.
		std::vector<SpriteDrawItem> m_SpriteQueue;
		std::vector<ShadowCasterQuad> m_ShadowCasters;
	};
}
