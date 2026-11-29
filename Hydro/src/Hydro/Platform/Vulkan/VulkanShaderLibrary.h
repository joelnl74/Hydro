#pragma once
#include "VulkanShader.h"

#include <string>
#include <vector>

namespace Hydro
{
	// Pipelines don't keep a shader: whoever built one rebuilds it when ReloadChanged names its shader.
	class VulkanShaderLibrary
	{
	public:
		static void Init();
		static void Shutdown();

		// Relative paths are engine resources. Throws std::runtime_error when it doesn't compile; the library is left as it was.
		static VulkanShader& Load(const std::string& name, const std::string& vertexPath, const std::string& fragmentPath);
		static VulkanShader* Get(const std::string& name);

		// Returns the names whose new version took over; a shader that doesn't compile keeps its old version.
		static std::vector<std::string> ReloadChanged();
	};
}
