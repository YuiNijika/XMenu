-- XMenuVI：GTA VI 的 x64 外部注入菜单。
-- 游戏能力全部来自 XBaseVI.lib 的 XBase::VI 接口，这里只负责界面、配置与注入。

workspace "XMenuVI"
    configurations { "Debug", "Release" }
    platforms { "x64" }
    architecture "x64"
    language "C++"
    cppdialect "C++20"
    characterset "MBCS"
    staticruntime "On"
    toolset "msc"
    location "../build/vi"
    targetdir "../build/bin/vi"
    objdir "../build/vi/obj/%{prj.name}/%{cfg.buildcfg}"
    buildoptions { "/utf-8", "/FS" }

    defines {
        "WIN32_LEAN_AND_MEAN",
        "NOMINMAX",
        "_CRT_SECURE_NO_WARNINGS",
        "_CRT_NON_CONFORMING_SWPRINTFS"
    }

    filter "configurations:Debug"
        defines { "DEBUG" }
        optimize "Off"
        symbols "On"
    filter "configurations:Release"
        defines { "NDEBUG" }
        optimize "Speed"
        symbols "On"
    filter {}

project "XMenuVI"
    kind "SharedLib"
    targetname "XMenuVI"
    targetextension ".dll"
    language "C++"

    files {
        "entry.cpp",
        "core/**.hpp",
        "core/**.cpp",
        "data/**.hpp",
        "data/**.cpp",
        "menu/**.hpp",
        "menu/**.cpp",
        "../../XBase/include/imgui/imgui.cpp",
        "../../XBase/include/imgui/imgui_draw.cpp",
        "../../XBase/include/imgui/imgui_tables.cpp",
        "../../XBase/include/imgui/imgui_widgets.cpp",
        "../../XBase/include/imgui/imgui_impl_win32.cpp",
        "../../XBase/include/imgui/imgui_impl_dx11.cpp"
    }

    includedirs {
        ".",
        "../include",
        "../../XBase/include",
        "../../XBase/include/imgui"
    }

    libdirs { "../lib" }
    links {
        "XBaseVI",
        "d3d11",
        "dxgi",
        "dwmapi",
        "d3dcompiler",
        "winhttp",
        "urlmon",
        "shell32",
        "ole32",
        "user32",
        "gdi32"
    }

project "XMenuVILoader"
    kind "ConsoleApp"
    targetname "XMenuVILoader"
    targetextension ".exe"
    language "C++"

    files {
        "loader/Loader.cpp",
        "core/Ipc.hpp"
    }

    includedirs {
        "."
    }

project "XMenuVITests"
    kind "ConsoleApp"
    targetname "XMenuVITests"
    targetextension ".exe"
    language "C++"

    files {
        "tests/vi_menu_tests.cpp",
        "core/Config.cpp",
        "data/Text.cpp"
    }

    includedirs {
        ".",
        "../../XBase/include"
    }

    libdirs { "../lib" }
    links {
        "XBaseVI",
        "winhttp",
        "urlmon",
        "shell32",
        "ole32",
        "user32",
        "gdi32"
    }

project "XMenuVITestHost"
    kind "WindowedApp"
    targetname "XMenuVITestHost"
    targetextension ".exe"
    language "C++"

    files {
        "tests/host.cpp"
    }
