workspace "Man520_SDL"
    architecture "x64"

    configurations
    {
        "Debug",
        "Release",
        "Distribution"
    }

outputdir = "{%cgf.buildcfg}-%{cfg.system}-%{cfg.architecture}"

project "sdl2_gameframework"
    location "sdl2_gameframework"
    kind "ConsoleApp"
    language "c++"

    targetdir("bin/%{cfg.buildcfg}")

    files
    {
        "../../../engine/**.h",
        "../../../engine/**.cpp",
        "../../../sandbox/**.cpp",
        "../../../sandbox/**.h",
        "../../../lib/glad/src/glad.c",
        "../../../lib/stb/stb_image.cpp",
        "../../../lib/imgui/*.cpp"
    }
    
    includedirs
    {
        "../../../engine/**",
        "../../../lib/spdlog/include",
        "../../../lib/stb",
        "../../../lib/glad/include",
        "../../../lib/entt/include",
        "../../../lib/imgui"
    }
     
    filter "system:macOS"
        cppdialect "C++17"
        staticruntime "On"
        systemversion "lastest"
        buildoptions { "-g -std=c++17 -D MAN520_DEBUG" }
        linkoptions { "`sdl2-config --libs`" }
    filter "configurations:Debug"
        symbols "On"
     
    filter "configurations:Release"
        optimize "On"

    filter "configurations:Distribution"
        optimize "On"



