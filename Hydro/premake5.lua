project "Hydro"
	kind "StaticLib"
	language "C++"
	cppdialect "C++17"
	staticruntime "off"

	targetdir (HydroWorkspaceDir .. "/bin/" .. outputdir .. "/%{prj.name}")
	objdir (HydroWorkspaceDir .. "/bin-int/" .. outputdir .. "/%{prj.name}")

	-- Runs the "Premake" utility project first, so new/removed source files
	-- are picked up automatically on build (no need to run Win-GenProjects.bat).
	dependson { "Premake" }

	pchheader "hypch.h"
	pchsource "src/hypch.cpp"

	files
	{
		"src/**.h",
		"src/**.cpp",
		"vendor/glm/glm/**.hpp",
		"vendor/glm/glm/**.inl",
		"vendor/VulkanMemoryAllocator/**.h",
		"vendor/VulkanMemoryAllocator/**.cpp",
		"vendor/stb_image/**.h",
		"vendor/stb_image/**.cpp",
		"vendor/entt/**.hpp",

		-- The engine's GLSL, checked by compiling it to SPIR-V as part of the build (see the filter below). The
		-- renderer compiles the sources itself at runtime (shaderc) from the copy next to the exe.
		"assets/shaders/**.vert",
		"assets/shaders/**.frag",
		"assets/shaders/**.comp",
		"assets/shaders/**.geom",
		"assets/shaders/**.tesc",
		"assets/shaders/**.tese"
	}

	defines
	{
		"_CRT_SECURE_NO_WARNINGS",
		"GLFW_INCLUDE_NONE",
		"YAML_CPP_STATIC_DEFINE"
	}

	includedirs
	{
		"src"
	}

	-- Vendored headers: no warnings from these (see ExternalIncludeDirs in Dependencies.lua).
	ExternalIncludeDirs
	{
		"%{IncludeDir.spdlog}",
		"%{IncludeDir.ImGui}",
		"%{IncludeDir.ImGui}/backends",
		"%{IncludeDir.GLFW}",
		"%{IncludeDir.glm}",
		"%{IncludeDir.VulkanSDK}",
		"%{IncludeDir.stb}",
		"%{IncludeDir.cgltf}",
		"%{IncludeDir.miniaudio}",
		"%{IncludeDir.entt}",
		"%{IncludeDir.yaml_cpp}",
		"%{IncludeDir.box2d}",
		"%{IncludeDir.JoltPhysics}",
		"%{IncludeDir.VMA}"
	}

	JoltDefines()

	warnings "Extra"
	FatalWarningsIfEnabled()

	links
	{
		"GLFW",
		"ImGui",
		"yaml-cpp",
		"box2d",
		"JoltPhysics",

		"%{Library.Vulkan}",
	}

	-- Each shader is a custom build item, recompiled only when its source changes: <name>.<stage>.spv next to it.
	filter "files:assets/shaders/**.vert or assets/shaders/**.frag or assets/shaders/**.comp or assets/shaders/**.geom or assets/shaders/**.tesc or assets/shaders/**.tese"
		buildmessage "Compiling shader %{file.relpath}"
		buildcommands
		{
			'"$(VULKAN_SDK)\\Bin\\glslc.exe" "%{file.relpath}" -o "%{file.relpath}.spv"'
		}
		buildoutputs { "%{file.relpath}.spv" }

	filter {}

	-- Vendored sources compiled into Hydro, including the ImGui backend copies in Platform/Vulkan.
	filter { "files:vendor/** or src/Hydro/Platform/Vulkan/imgui_impl_*.cpp" }
		warnings "Off"

	filter "system:windows"
		systemversion "latest"

		defines
		{
		}

	filter "configurations:Debug"
		defines "HY_DEBUG"
		runtime "Debug"
		symbols "on"

		links
		{
			-- shaderc is used through its C API, so the release DLL is safe with the debug CRT.
			-- The debug shaderc build comes from a separate (older) SDK download; avoiding it means
			-- only shaderc_shared.dll from the installed SDK is needed at runtime.
			"%{Library.ShaderC_Release}",
			"%{Library.SPIRV_Cross_Debug}",
			"%{Library.SPIRV_Cross_GLSL_Debug}"
		}

	filter "configurations:Release"
		defines "HY_RELEASE"
		runtime "Release"
		optimize "on"

		links
		{
			"%{Library.ShaderC_Release}",
			"%{Library.SPIRV_Cross_Release}",
			"%{Library.SPIRV_Cross_GLSL_Release}"
		}

	filter "configurations:Dist"
		defines "HY_DIST"
		runtime "Release"
		optimize "on"

		links
		{
			"%{Library.ShaderC_Release}",
			"%{Library.SPIRV_Cross_Release}",
			"%{Library.SPIRV_Cross_GLSL_Release}"
		}
