#pragma once
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <cstdint>
#include <iostream>
#include <string>

#define GLM_ENABLE_EXPERIMENTAL
#include <Hydro/Core/Base.h>
#include <Hydro/Core/UUID.h>
#include <Hydro/Renderer/SceneCamera.h>
#include <Hydro/Asset/Asset.h>
#include <Hydro/Renderer/Image.h>
#include <Hydro/Renderer/Material.h>
#include <Hydro/Renderer/TextLayout.h>

#include <vector>
#include <glm/gtx/quaternion.hpp>

namespace Hydro
{
	class Entity;
	class Scene;
	class UUID;

	// The ground is the XY plane and +Z is up: a top-down camera sees every facing as a flat quad.
	enum class SpriteFacing : uint8_t
	{
		// Lies on the ground (XY), as it is authored: ground, roads, decals, water, bridges
		Flat = 0,
		// Stands on its bottom edge and turns to face the camera (yaw and pitch, never roll): trees, buildings, props, characters
		Upright,
		// Turns about its centre to face the camera fully: particles, glows, icons, world-space UI
		Billboard
	};

	// Without shared depth every sprite is translucent and drawn in sort order.
	enum class SpriteAlphaMode : uint8_t
	{
		// The view's RenderFeatureSettings::DefaultSpriteAlpha (translucent in the 2D preset)
		Default = 0,
		// Pixels under half alpha are dropped, the rest are opaque: depth test and write, no blending
		Cutout,
		// Alpha blended: depth test, no depth write, sorted back to front (glows, water, effects)
		Translucent,
		// Light added onto what is behind, unlit, sorted with the translucent ones; works without shared depth too (light shafts, glows)
		Additive
	};

	struct SpriteRendererComponent
	{
		glm::vec4 Color{ 1.0f, 1.0f, 1.0f, 1.0f };
		// 0 = none. Drawn only once loaded: game code calls AssetManager::GetAsset<Texture2D>(handle) once.
		AssetHandle Texture = 0;
		// Single textures only
		float TilingFactor = 1.0f;
		// Higher draws on top. Ties: Flat first (lower z first), then standing ones far to near, then scene order.
		int32_t SortOrder = 0;
		// Out of range draws 0. A playing SpriteAnimatorComponent sets it every frame.
		uint32_t SpriteIndex = 0;
		bool FlipX = false;
		bool FlipY = false;
		SpriteFacing Facing = SpriteFacing::Flat;
		SpriteAlphaMode AlphaMode = SpriteAlphaMode::Default;
		// Drawn in the overlay pass after the lighting: unlit, never depth tested.
		bool Overlay = false;
		// Cut-out Upright or Billboard sprites only; turn off for grass and flowers.
		bool CastShadows = true;
		// Added after the lighting, so flames and lit windows glow in the dark. Linear; above 1 it blooms.
		glm::vec3 EmissionColor{ 1.0f, 1.0f, 1.0f };
		float EmissionIntensity = 0.0f;
		// Cut-out sprites below 1 are screen-door faded, translucent ones blended; the sun shadow is kept.
		float Opacity = 1.0f;

		SpriteRendererComponent() = default;
		SpriteRendererComponent(const SpriteRendererComponent&) = default;
		SpriteRendererComponent(const glm::vec4& color)
			: Color(color) {
		}
	};

	// Z-up, standing on its position.
	enum class MeshShape : uint8_t
	{
		Box = 0,
		Plane,
		Ramp,
		Stairs,
		Cylinder
	};

	// Inline is used when there is no asset or its file is missing.
	struct MeshMaterialSlot
	{
		// a MaterialAsset; 0 = use Inline
		AssetHandle Material = 0;
		MaterialData Inline;
	};

	struct MeshComponent
	{
		// 0 = the built-in Shape.
		AssetHandle Model = 0;
		MeshShape Shape = MeshShape::Box;
		// Width (X), depth (Y), height (Z) in metres, before scale.
		glm::vec3 Size{ 1.0f };
		// Stairs
		uint32_t Steps = 4;
		// Cylinder
		uint32_t Segments = 16;
		// A model's slots missing here use the model's own imported materials.
		std::vector<MeshMaterialSlot> Materials{ MeshMaterialSlot{} };
		// Into the sun's shadow map (RenderFeatureSettings::Shadows = Sun)
		bool CastShadows = true;
		// Dithered below 1 so depth and sorting stay right. Its shadow is kept.
		float Opacity = 1.0f;
	};

	struct TagComponent
	{
		std::string Tag;

		TagComponent() = default;
		TagComponent(const TagComponent& other) = default;
		TagComponent(const std::string& tag)
			: Tag(tag) {
		}

		operator std::string& () { return Tag; }
		operator const std::string& () const { return Tag; }
	};

	struct IDComponent
	{
		UUID Id = {};

		IDComponent() = default;
		IDComponent(const IDComponent&) = default;
		IDComponent(const UUID& id)
			: Id(id) {
		}
	};

	// Roots have no component. Change it only through Scene::SetParent / MoveEntity, which keep the entity list depth-first.
	struct RelationshipComponent
	{
		UUID Parent = 0;

		RelationshipComponent() = default;
		RelationshipComponent(const RelationshipComponent&) = default;
		explicit RelationshipComponent(const UUID& parent)
			: Parent(parent) {
		}
	};

	struct TransformComponent
	{
		glm::vec3 Translation = { 0.0f, 0.0f, 0.0f };
		glm::vec3 Scale = { 1.0f, 1.0f, 1.0f };
		glm::vec3 Rotation = { 0.0f, 0.0f, 0.0f };

		TransformComponent() = default;
		TransformComponent(const TransformComponent&) = default;
		TransformComponent(const glm::vec3& translation)
			: Translation(translation) {
		}
		TransformComponent(const glm::vec3& translation, const glm::vec3 scale)
			: Translation(translation), Scale(scale) {
		}
		TransformComponent(const glm::vec3& translation, const glm::vec3 scale, const glm::vec3 rotation)
			: Translation(translation), Scale(scale), Rotation(rotation) {
		}

		glm::mat4 GetTransform() const
		{
			glm::mat4 rotation = glm::toMat4(glm::quat(Rotation));

			return glm::translate(glm::mat4(1.0f), Translation)
				* rotation
				* glm::scale(glm::mat4(1.0f), Scale);
		}
	};

	// Derived: written only by Scene::ResolveTransforms, never saved. As of the last resolve.
	struct WorldTransformComponent
	{
		glm::mat4 Matrix{ 1.0f };
		// Decomposed once so readers don't each decompose it (a mirror is a negative Scale.x).
		glm::vec3 Translation{ 0.0f, 0.0f, 0.0f };
		glm::quat Rotation{ 1.0f, 0.0f, 0.0f, 0.0f };
		glm::vec3 Scale{ 1.0f, 1.0f, 1.0f };

		WorldTransformComponent() = default;
		WorldTransformComponent(const WorldTransformComponent&) = default;
	};

	// Scale is ignored. SceneRenderer::RenderRuntime uses the first camera with Primary set.
	struct CameraComponent
	{
		SceneCamera Camera;
		bool Primary = true;

		CameraComponent() = default;
		CameraComponent(const CameraComponent&) = default;
	};

	// Not saved, reset when the game starts. Read it through SpriteAnimator.
	struct SpriteAnimatorState
	{
		// -1 = nothing started yet
		int32_t ClipIndex = -1;
		uint32_t FrameIndex = 0;
		// Seconds into the current frame
		float FrameTime = 0.0f;
		// PingPong direction: 1 forwards, -1 backwards
		int8_t Step = 1;
		bool Playing = false;
		// a Once clip reached its last frame
		bool Finished = false;
	};

	// Control it with SpriteAnimator; it advances in play mode only.
	struct SpriteAnimatorComponent
	{
		AssetHandle Animations = 0;
		// Played when the game starts; empty = the set's default clip
		std::string StartClip;
		bool PlayOnStart = true;
		// 2 = twice as fast
		float Speed = 1.0f;

		SpriteAnimatorState State;

		SpriteAnimatorComponent() = default;
		SpriteAnimatorComponent(const SpriteAnimatorComponent&) = default;
	};

	enum class Light2DType : uint8_t
	{
		// Lights the area around the entity, out to Radius
		Point = 0,
		// Lights the whole view equally: the ambient light
		Global,
		// Forward lighting only: a cone along the entity's -Z, out to Radius
		Spot
	};

	// Global lights are the ambient colour (unlit parts are black without one). Give it the Z of the sprites it lights.
	struct Light2DComponent
	{
		Light2DType Type = Light2DType::Point;
		// Linear RGB
		glm::vec3 Color{ 1.0f, 1.0f, 1.0f };
		// Multiplies Color; values above 1 over-brighten (up to 2x the sprite's colour)
		float Intensity = 1.0f;
		// Point only: how far the light reaches, in world units
		float Radius = 5.0f;
		// Point only: height above its ground position, measured up an Upright sprite. 0 = on the ground.
		float Height = 0.0f;
		// Spot only: cone half angles in degrees. It points along the transform's -Z.
		float InnerAngle = 20.0f;
		float OuterAngle = 30.0f;

		Light2DComponent() = default;
		Light2DComponent(const Light2DComponent&) = default;
	};

	// Parallel light along the transform's -Z. The one marked IsMainLight is used, else the first.
	struct DirectionalLightComponent
	{
		// Linear RGB
		glm::vec3 Color{ 1.0f, 0.95f, 0.85f };
		float Intensity = 1.0f;
		bool IsMainLight = false;
		// Only the main light casts shadows, when the render features have Shadows = Sun.
		bool CastShadows = true;
		// 0 = no shadow, 1 = no direct sun at all in the shadow (ambient stays)
		float ShadowStrength = 1.0f;
		// How far from what the camera looks at shadows reach, in metres
		float ShadowDistance = 24.0f;
		// Scales how far receivers are pushed out of their own shadow (acne vs gaps)
		float ShadowBias = 1.0f;

		DirectionalLightComponent() = default;
		DirectionalLightComponent(const DirectionalLightComponent&) = default;
	};

	// Size is in world units and ignores scale; it does not move with the lights.
	struct Shadow2DComponent
	{
		// World units from the entity's position (0 when the sprite's pivot is at its feet)
		glm::vec2 Offset{ 0.0f, 0.0f };
		// Ellipse width and height, world units (not scaled)
		glm::vec2 Size{ 1.5f, 0.5f };
		// 0 = no shadow, 1 = black at the centre
		float Strength = 0.5f;

		Shadow2DComponent() = default;
		Shadow2DComponent(const Shadow2DComponent&) = default;
	};

	enum class Rigidbody2DType : uint8_t
	{
		// Never moves; other bodies collide with it
		Static = 0,
		// Moved by forces, gravity and collisions
		Dynamic,
		// Moved only by the game (velocity or teleport); pushes dynamic bodies but is not pushed
		Kinematic
	};

	struct PhysicsMaterial2D
	{
		// Mass per unit area (a 1 x 1 box of density 1 weighs 1)
		float Density = 1.0f;
		// 0 = ice; values around 0.2 to 1 are usual
		float Friction = 0.3f;
		// bounciness: 0 = none, 1 = keeps all its speed
		float Restitution = 0.0f;
	};

	// Colliders without it are static.
	struct Rigidbody2DComponent
	{
		Rigidbody2DType Type = Rigidbody2DType::Dynamic;
		// Collisions never turn it
		bool FixedRotation = false;
		// Continuous collision, for fast small bodies (projectiles)
		bool IsBullet = false;
		float GravityScale = 1.0f;
		// Slows its movement over time
		float LinearDamping = 0.0f;
		// Slows its turning over time
		float AngularDamping = 0.0f;

		Rigidbody2DComponent() = default;
		Rigidbody2DComponent(const Rigidbody2DComponent&) = default;
	};

	// Size is the full width and height at scale 1. A sensor detects overlaps but blocks nothing.
	struct BoxCollider2DComponent
	{
		glm::vec2 Offset{ 0.0f, 0.0f };
		glm::vec2 Size{ 1.0f, 1.0f };
		PhysicsMaterial2D Material;
		bool IsSensor = false;

		BoxCollider2DComponent() = default;
		BoxCollider2DComponent(const BoxCollider2DComponent&) = default;
	};

	// The larger of the XY scales multiplies Radius and Offset.
	struct CircleCollider2DComponent
	{
		glm::vec2 Offset{ 0.0f, 0.0f };
		float Radius = 0.5f;
		PhysicsMaterial2D Material;
		bool IsSensor = false;

		CircleCollider2DComponent() = default;
		CircleCollider2DComponent(const CircleCollider2DComponent&) = default;
	};

	// The entity's first collider decides. Trigger blocks nothing; colliders with IsTrigger are always on it.
	enum class PhysicsLayer : uint8_t
	{
		World = 0,
		Player,
		Npc,
		Trigger
	};

	// Offset is its centre and Size its full extent, before scale. Static, or kinematic when the entity has native scripts.
	struct BoxColliderComponent
	{
		glm::vec3 Offset{ 0.0f, 0.0f, 0.5f };
		glm::vec3 Size{ 1.0f, 1.0f, 1.0f };
		PhysicsLayer Layer = PhysicsLayer::World;
		// Detects characters walking in and out; blocks nothing
		bool IsTrigger = false;
	};

	// The largest scale multiplies Radius.
	struct SphereColliderComponent
	{
		glm::vec3 Offset{ 0.0f, 0.0f, 0.5f };
		float Radius = 0.5f;
		PhysicsLayer Layer = PhysicsLayer::World;
		bool IsTrigger = false;
	};

	// Along Z; Height spans both end caps. XY scale multiplies the radius, Z the height.
	struct CapsuleColliderComponent
	{
		glm::vec3 Offset{ 0.0f, 0.0f, 0.9f };
		float Radius = 0.3f;
		float Height = 1.8f;
		PhysicsLayer Layer = PhysicsLayer::World;
		bool IsTrigger = false;
	};

	// Along Z.
	struct CylinderColliderComponent
	{
		glm::vec3 Offset{ 0.0f, 0.0f, 1.0f };
		float Radius = 0.3f;
		float Height = 2.0f;
		PhysicsLayer Layer = PhysicsLayer::World;
		bool IsTrigger = false;
	};

	// Built-in shapes as themselves (Stairs as a ramp, Plane as a thin slab); models through "_COL" / "_WALK" nodes, else their box.
	struct MeshColliderComponent
	{
		PhysicsLayer Layer = PhysicsLayer::World;
	};

	// A capsule on the entity's feet. Move it with CharacterBody::Move.
	struct CharacterBodyComponent
	{
		float Radius = 0.25f;
		// Feet to the top of the head
		float Height = 1.4f;
		// Steeper is a wall
		float MaxSlopeDegrees = 50.0f;
		// The highest step it walks up or down without falling
		float StepHeight = 0.35f;
		// Stops at drops higher than StepHeight instead of falling.
		bool StaysOnLedges = false;
		PhysicsLayer Layer = PhysicsLayer::Player;
	};

	// Its corner (0, 0) is at the entity's position; rotation and scale are ignored.
	struct TerrainComponent
	{
		// a Terrain (.hyterrain); 0 = none
		AssetHandle Terrain = 0;
		// Into the sun's shadow map (RenderFeatureSettings::Shadows = Sun)
		bool CastShadows = true;
		// The layer of its collision
		PhysicsLayer Layer = PhysicsLayer::World;
	};

	enum class ParticleBlend : uint8_t
	{
		// Like sprites: smoke, dust, leaves
		Alpha = 0,
		// Adds light: sparks, embers, magic
		Additive
	};

	// Unlit + Additive stays bright at night.
	enum class ParticleLighting : uint8_t
	{
		// Multiplied by the view's light buffer, like sprites
		Lit = 0,
		// Not darkened by scene lighting
		Unlit
	};

	// They are simulated in 2D either way.
	enum class ParticleSpace : uint8_t
	{
		// On the ground plane: dust, leaves, fireflies, splashes
		Ground = 0,
		// In the plane facing the camera: X right, Y up the screen, so bursts spray and fall as they do top-down (sparks, impacts, magic)
		View
	};

	// A cone is a Point with a narrow Spread.
	enum class EmitterShape : uint8_t
	{
		Point = 0,
		// Inside a circle of radius ShapeSize.x
		Circle,
		// Inside a ShapeSize.x x ShapeSize.y box
		Box
	};

	// Inclusive; picked once per particle.
	struct FloatRange
	{
		float Min = 1.0f;
		float Max = 1.0f;
	};

	struct ParticleEmitter2DComponent
	{
		static constexpr uint32_t MaxParticlesLimit = 4096;

		bool PlayOnStart = true;
		bool Looping = true;
		// Seconds per loop
		float Duration = 1.0f;
		// Particles per second
		float Rate = 10.0f;
		// Emitted at once at the start of every loop
		uint32_t BurstCount = 0;
		// Alive at once, at most (1 to MaxParticlesLimit)
		uint32_t MaxParticles = 64;
		// 0 = a new random seed each playback; otherwise repeatable
		uint32_t Seed = 0;
		EmitterShape Shape = EmitterShape::Point;
		// Circle: x = radius; Box: width, height (world units)
		glm::vec2 ShapeSize{ 0.5f, 0.5f };

		// seconds
		FloatRange Lifetime{ 0.5f, 1.0f };
		// World units per second
		FloatRange Speed{ 1.0f, 2.0f };
		// Degrees, 0 = right, 90 = up
		float Direction = 90.0f;
		// Degrees either side of Direction (180 = every way)
		float Spread = 30.0f;
		// World units
		FloatRange StartSize{ 0.1f, 0.2f };
		// degrees
		FloatRange StartRotation{ 0.0f, 0.0f };
		// Degrees per second
		FloatRange AngularVelocity{ 0.0f, 0.0f };

		// Size at death = start size * this
		float EndSizeScale = 1.0f;
		glm::vec4 StartColor{ 1.0f, 1.0f, 1.0f, 1.0f };
		glm::vec4 EndColor{ 1.0f, 1.0f, 1.0f, 0.0f };
		// World units / s^2
		glm::vec2 Gravity{ 0.0f, 0.0f };
		// Slows particles down; 0 = none
		float Drag = 0.0f;
		// Random push, world units / s^2 (wandering fireflies)
		float Turbulence = 0.0f;

		// 0 = a soft round dot
		AssetHandle Texture = 0;
		// For a sprite sheet texture
		uint32_t SpriteIndex = 0;
		ParticleBlend Blend = ParticleBlend::Alpha;
		ParticleLighting Lighting = ParticleLighting::Lit;
		// With a tilted camera: on the ground or facing the camera
		ParticleSpace Space = ParticleSpace::Ground;
		// Sorted with sprites (higher = on top)
		int32_t SortOrder = 0;
		// a particle's colour times this is added after the lighting (sparks, embers)
		float EmissionIntensity = 0.0f;

		// Radius 0 = none.
		float LightRadius = 0.0f;
		float LightIntensity = 1.0f;
		// The youngest particles that get a light
		uint32_t MaxLights = 0;

		bool DestroyWhenFinished = false;

		ParticleEmitter2DComponent() = default;
		ParticleEmitter2DComponent(const ParticleEmitter2DComponent&) = default;
	};

	// Elements are descendants of a UICanvasComponent entity with a UIRectComponent (canvas pixels, Y up).
	enum class UIScaleMode : uint8_t
	{
		// The largest whole multiple of ReferenceResolution that fits, at least 1; leftover space widens the canvas
		IntegerScale = 0,
		// a fractional scale that fits ReferenceResolution (smooth UI)
		ScaleWithScreen,
		// 1 canvas pixel = 1 view pixel
		ConstantPixelSize
	};

	enum class UICanvasSpace : uint8_t
	{
		// Covers the view
		Screen = 0,
		// a WorldSize box pinned to the entity's projected position, the same size on screen at any distance: labels, enemy info, prompts
		World
	};

	struct UICanvasComponent
	{
		// Canvas pixels the layout is designed for (sets the scale). 480 x 270 with IntegerScale suits pixel UI.
		glm::vec2 ReferenceResolution{ 1920.0f, 1080.0f };
		UIScaleMode ScaleMode = UIScaleMode::ScaleWithScreen;
		UICanvasSpace Space = UICanvasSpace::Screen;
		// World: the canvas's size in canvas pixels
		glm::vec2 WorldSize{ 320.0f, 80.0f };
		// World: the point of the box (0..1) that sits on the entity's position
		glm::vec2 WorldPivot{ 0.5f, 0.0f };
		// Canvases with a higher order draw on top
		int32_t SortOrder = 0;
		// False hides the canvas and everything on it
		bool Visible = true;
		// While visible, gameplay scripts don't get keyboard input
		bool BlocksGameplayInput = false;
		// Outlines of the canvas and its rects in the Game view
		bool DrawDebug = false;

		UICanvasComponent() = default;
		UICanvasComponent(const UICanvasComponent&) = default;
	};

	// Like Unity's RectTransform, Y up. Authored, never written by a system; the result is UIResolvedRectComponent.
	struct UIRectComponent
	{
		// Corners in the parent rect, 0..1 (0,0 = bottom-left)
		glm::vec2 AnchorMin{ 0.5f, 0.5f };
		glm::vec2 AnchorMax{ 0.5f, 0.5f };
		// The point AnchoredPosition places, as a fraction of the rect's size
		glm::vec2 Pivot{ 0.5f, 0.5f };
		// The pivot's offset from the anchors, canvas pixels
		glm::vec2 AnchoredPosition{ 0.0f, 0.0f };
		// The size added to the anchors' span (the size itself when the anchors meet)
		glm::vec2 SizeDelta{ 100.0f, 100.0f };
		// False hides the element and its subtree
		bool Visible = true;

		UIRectComponent() = default;
		UIRectComponent(const UIRectComponent&) = default;
	};

	// Derived: written only by Scene::ResolveUILayout, never saved.
	struct UIResolvedRectComponent
	{
		// Canvas pixels, Y up, whole pixels
		glm::vec2 Min{ 0.0f, 0.0f };
		glm::vec2 Max{ 0.0f, 0.0f };
		// Its own Visible, every ancestor's and the canvas's
		bool Visible = false;
		// The canvas it is drawn on; 0 = none (no canvas above it, or a nested one)
		UUID Canvas = 0;
		// The visible part, cut by scroll views above it (canvas pixels).
		glm::vec2 ClipMin{ -1.0e9f, -1.0e9f };
		glm::vec2 ClipMax{ 1.0e9f, 1.0e9f };

		UIResolvedRectComponent() = default;
		UIResolvedRectComponent(const UIResolvedRectComponent&) = default;
	};

	enum class UILayoutDirection : uint8_t { Vertical = 0, Horizontal };
	// Start = top (vertical) / left (horizontal)
	enum class UILayoutAlignment : uint8_t { Start = 0, Center, End };

	// Only the resolved rects change, so removing the group restores the authored layout.
	struct UILayoutGroupComponent
	{
		UILayoutDirection Direction = UILayoutDirection::Vertical;
		// Canvas pixels between children
		float Spacing = 2.0f;
		// Left, bottom, right, top, canvas pixels
		glm::vec4 Padding{ 0.0f, 0.0f, 0.0f, 0.0f };
		// Along the stack and, unstretched, across it
		UILayoutAlignment ChildAlignment = UILayoutAlignment::Start;
		// Children take the content's width (vertical) / height (horizontal)
		bool StretchCrossAxis = true;
		bool FitContent = false;

		UILayoutGroupComponent() = default;
		UILayoutGroupComponent(const UILayoutGroupComponent&) = default;
	};

	// A flat colour without a texture.
	struct UIImageComponent
	{
		// 0 = a flat colour; load it before assigning (the renderer never loads)
		AssetHandle Texture = 0;
		// For a sprite sheet texture
		uint32_t SpriteIndex = 0;
		glm::vec4 Color{ 1.0f, 1.0f, 1.0f, 1.0f };
		// Texture pixels: left, bottom, right, top; all 0 = stretch it all.
		glm::vec4 NineSlice{ 0.0f, 0.0f, 0.0f, 0.0f };
		bool FlipX = false;
		bool FlipY = false;

		UIImageComponent() = default;
		UIImageComponent(const UIImageComponent&) = default;
	};

	struct UITextComponent
	{
		// UTF-8; \n breaks a line
		std::string Text;
		// a Font asset (.fnt); load it before assigning (the renderer never loads)
		AssetHandle Font = 0;
		glm::vec4 Color{ 1.0f, 1.0f, 1.0f, 1.0f };
		// Whole multiples of the font's pixel size
		uint32_t Scale = 1;
		TextAlignH AlignH = TextAlignH::Left;
		TextAlignV AlignV = TextAlignV::Top;
		// At the rect's width, on spaces
		bool Wrap = true;
		// Times the font's line height
		float LineSpacing = 1.0f;
		// -1 = all; a typewriter counts this up (the layout never changes)
		int32_t VisibleCharacters = -1;
		// a drop shadow under the glyphs; alpha 0 = none
		glm::vec4 ShadowColor{ 0.0f, 0.0f, 0.0f, 0.0f };
		// Canvas pixels, Y up
		glm::vec2 ShadowOffset{ 2.0f, -2.0f };

		UITextComponent() = default;
		UITextComponent(const UITextComponent&) = default;
	};

	enum class UINavigation : uint8_t
	{
		// The nearest interactable button in that direction, on the same canvas
		Auto = 0,
		// Up / Down / Left / Right
		Explicit,
		None
	};

	// The state tints apply to its UIImageComponent and UITextComponent.
	struct UIButtonComponent
	{
		bool Interactable = true;
		// The name sent with Submit, e.g. "UseItem", "Attack"
		std::string Event;
		glm::vec4 NormalTint{ 1.0f, 1.0f, 1.0f, 1.0f };
		glm::vec4 FocusedTint{ 1.0f, 0.95f, 0.75f, 1.0f };
		glm::vec4 PressedTint{ 0.8f, 0.8f, 0.8f, 1.0f };
		glm::vec4 DisabledTint{ 1.0f, 1.0f, 1.0f, 0.4f };
		UINavigation Navigation = UINavigation::Auto;
		// By UUID (0 = none); Scene::RemapEntityReferences keeps them inside copies.
		UUID Up = 0;
		UUID Down = 0;
		UUID Left = 0;
		UUID Right = 0;

		UIButtonComponent() = default;
		UIButtonComponent(const UIButtonComponent&) = default;
	};

	// Children move up by ScrollPosition and are cut to its rect. ScrollPosition is saved as the starting position.
	struct UIScrollViewComponent
	{
		// Canvas pixels the content is moved up by
		float ScrollPosition = 0.0f;
		bool FollowFocus = true;
		// By UUID (0 = none); the layout sizes and moves it, hidden while everything fits.
		UUID Scrollbar = 0;

		UIScrollViewComponent() = default;
		UIScrollViewComponent(const UIScrollViewComponent&) = default;
	};

	// By the state of its button (itself or the nearest one above).
	enum class UIFocusVisibility : uint8_t
	{
		// While the button is focused or pressed
		Focused = 0,
		// While it isn't
		Unfocused
	};

	struct UIFocusVisibilityComponent
	{
		UIFocusVisibility Show = UIFocusVisibility::Focused;

		UIFocusVisibilityComponent() = default;
		UIFocusVisibilityComponent(const UIFocusVisibilityComponent&) = default;
	};
}
