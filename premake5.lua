workspace "Man520_SDL"
    architecture "x64"

    configurations
    {
        "Debug",
        "Release",
        "Distribution"
    }

    -- Allow overriding SDL2 path via environment variable
    local sdl2_root = (os.getenv("SDL2_PATH") or "C:/dev/sdl2-2.32.10"):gsub("%s+$", "")
    local outputdir = "{%cgf.buildcfg}-%{cfg.system}-%{cfg.architecture}"

    project "sdl2_gameframework"
        location "sdl2_gameframework"
        kind "ConsoleApp"
        language "C++"
        cppdialect "C++17"
        staticruntime "Off"

        targetdir("bin/" .. outputdir .. "/%{prj.name}")
        objdir("bin-int" .. outputdir .. "/%{prj.name}")

        files
        {
            "engine/**/*.h",
            "engine/**/*.cpp",
            "sandbox/2D/src/*.cpp",
            "sandbox/2D/include/*.h",
            "sandbox/3D/src/*.cpp",
            "sandbox/3D/include/*.h",
            "lib/glad/src/glad.c",
            "lib/stb/stb_image.cpp",
            "lib/imgui/*.cpp"
        }

        includedirs
        {
            ".",
            "engine",
            "engine/core",
            "engine/renderer",
            "engine/platform/openGL",
            "engine/imgui",
            "sandbox/2D/include",
            "sandbox/3D/include",
            "lib/glad/include",
            "lib/glm",
            "lib/stb",
            "lib/spdlog/include",
            "lib/entt/include",
            "lib/imgui",
            sdl2_root .. "/include"
        }

        filter "system:windows"
            cppdialect "C++20"
            -- Force-include mzpch.h to fix 'assert' and return type errors in 3rd party libs (ImGui, etc.) without editing them
            buildoptions { "/FI\"engine/mzpch.h\"" }
            libdirs { sdl2_root .. "/lib/x64" }
            links { "SDL2", "SDL2main", "SDL2_image" }

        filter "configurations:Debug"
            symbols "On"
            defines { "MAN520_DEBUG" }

        filter "configurations:Release"
            optimize "On"

        filter "configurations:Distribution"
            optimize "On"
