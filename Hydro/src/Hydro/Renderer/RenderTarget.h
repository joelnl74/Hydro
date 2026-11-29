#pragma once
#include "Hydro/Renderer/Image.h"

#include <glm/glm.hpp>

#include <cstdint>
#include <string>
#include <vector>

namespace Hydro
{
	// With dynamic rendering there are no render passes: pipelines are built from these formats.
	struct RenderTargetSpecification
	{
		uint32_t Width = 1;
		uint32_t Height = 1;
		// In attachment order. May be empty for a depth-only target.
		std::vector<ImageFormat> ColorFormats = { ImageFormat::SRGB };
		// ImageFormat::None: no depth attachment.
		ImageFormat DepthFormat = ImageFormat::None;
		// End moves it to SHADER_READ_ONLY_OPTIMAL (a shadow map, the depth of field).
		bool SampledDepth = false;
		// An extra R32I colour attachment after ColorFormats (Editor view only).
		bool EntityID = false;
		std::string DebugName = "RenderTarget";
	};

	enum class AttachmentLoadOp : uint8_t
	{
		// Filled with the clear value
		Clear = 0,
		// Kept from what was rendered into it before (this frame or earlier)
		Load,
		// undefined: everything will be drawn over
		DontCare
	};

	struct RenderTargetBeginInfo
	{
		// Every colour attachment except the entity ID
		AttachmentLoadOp ColorLoad = AttachmentLoadOp::Clear;
		// Linear RGBA
		glm::vec4 ClearColor = { 0.0f, 0.0f, 0.0f, 1.0f };
		AttachmentLoadOp DepthLoad = AttachmentLoadOp::Clear;
		float ClearDepth = 1.0f;
		AttachmentLoadOp EntityIDLoad = AttachmentLoadOp::Clear;
		int32_t ClearEntityID = -1;

		static RenderTargetBeginInfo Clear(const glm::vec4& color)
		{
			RenderTargetBeginInfo info;
			info.ClearColor = color;
			return info;
		}
	};
}
