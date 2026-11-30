<div align="center">

# XMenu for GTA III / Vice City / San Andreas / VI

一个简单但功能比较全面的 GTA 菜单，覆盖三部曲与 GTA VI。  
By **鼠子(YuiNijika)**

A simple yet feature-rich menu for GTA III, GTA Vice City, GTA San Andreas, and GTA VI.

[![GitHub](https://img.shields.io/badge/GitHub-XMenu-181717?style=for-the-badge&logo=github)](https://github.com/YuiNijika/XMenu)
[![GTAMODX](https://img.shields.io/badge/GTAMODX-XMenu-2ea44f?style=for-the-badge)](https://gtamodx.com/mods/xmenu)
[![Bilibili](https://img.shields.io/badge/Bilibili-Tomoriゞ-00A1D6?style=for-the-badge&logo=bilibili&logoColor=white)](https://space.bilibili.com/435502585)

![XMenu](./images/poster.webp)

</div>


**English** | [简体中文](README_zh.md)

---


> Default hotkey: `M` to open / close the menu

## About

XMenu is a simple yet feature-rich menu for GTA III, GTA Vice City, GTA San Andreas, and GTA VI.  
It is designed to be easy to install and easy to use. The three classic titles share one ASI menu; GTA VI uses a separate x64 build documented below.

You can install manually or use the bundled installer.  
Version string is `XMENU_VERSION` in source. In-game and installer update checks are available.

Author: **鼠子(YuiNijika)**

## Features

- Player: health, armor, money, wanted level, god mode, free fly, state toggles
- Vehicle: spawn, repair, speed, doors, damage, neon, vehicle state
- Weapon: grants, ammo, safe mode, scroll-wheel cycling, custom fire rate, wireframe and skeleton ESP, bullet tracking, wallhack
- World: time, weather, game speed, environment, freecam, top-down cam, random cheats
- Teleport: city / area locations, quick map / marker, forward teleport, continuous forward teleport
- Ped: spawn tools, data lists, no-fire control, spawn population limits
- Scene: animation, particle, cutscene tools
- Visual: visual / weather options
- UI: panel mode, list mode, popup numeric entry, shared themes
- Hotkeys: menu hotkey, action hotkeys, overlay, command window
- Settings: zh / en / jp / ru, config import/export, overlay, startup restore
- Updates: prefer [GTAMODX](https://gtamodx.com/mods/xmenu), fall back to GitHub Releases

### Weapon assist

- **Drawing**: ped / vehicle bounds, ColModel wireframes, ped skeleton
- **Bullet tracking**: configurable lock range and max targets; redirects bullet destination only, **does not rotate the camera**
- **Wallhack**: ignores buildings on the local player fire path
- **Custom fire rate**: independent from rapid-fire; can be saved to config
- **Safe mode**: blocks invalid weapon IDs by default
- GTA III is a stub for now; full tracking is for SA / VC

### UI modes

- **Panel mode**: classic window layout
- **List mode**: list navigation with keyboard, wheel, and mouse; popup numeric entry; collapsible groups
- Shared theme palette in settings

> GTA III's exclusive fullscreen swap chain covers HWND overlays, so the WebUI is available only in
> windowed or borderless mode. III defaults to borderless + ImGui; switch to WebUI and restart the game.
> In exclusive fullscreen it falls back to ImGui automatically.

### San Andreas

Neon, freecam, top-down camera, random cheats, and many scene tools are SA-oriented. III / VC expose what each build implements.

### Per-game capability differences

| Capability | SA | VC | III |
| --- | :-: | :-: | :-: |
| Player basics (health / armor / money / god mode / sprint, etc.) | ✅ | ✅ | ✅ |
| Weapon (grant / drop / fire rate / stat overrides) | ✅ | ✅ | ✅ |
| World (time / weather / gravity / game speed / FPS / freeze time / faster clock / disable replay & cheats) | ✅ | ✅ | ✅ |
| Teleport | ✅ | ✅ | ✅ |
| Visual (HUD / radar / weather filter) | ✅ | ✅ | ✅ |
| Ped (spawn / attributes / big head) | ✅ | ✅ | ✅ |
| Bullet tracking / wallhack | ✅ | ✅ | ✖ |
| Ped / vehicle collision wireframe & skeleton drawing | ◐ | ◐ | ✖ |
| World pickups (spawn pickup) | ◐ | ◐ | ◐ |
| Player runtime effects / vehicle basics & colors | ✅ | ◐ | ◐ |
| Vehicle neon, freecam / top-down camera, random cheats, scene particles & cutscenes | ✅ | ✖ | ✖ |

> GTA III bullet tracking is a stub; on VC / III, ◐ means the page is available but some actions are limited.

## Supported games

| Game | Rendering path | Notes |
| --- | --- | --- |
| GTA III | D3D8to9 + D3D9 | D3D8to9 required |
| GTA Vice City | D3D8to9 + D3D9 | D3D8to9 required |
| GTA San Andreas | D3D9 | Native D3D9 |
| GTA VI | WebView2 + React (separate menu window) | x64 external injection; ASI Loader is not used |

### GTA VI

The GTA VI menu lives in `vi`. Its outputs are `XMenuVI.dll` and `XMenuVILoader.exe`. The menu uses a separate Win32 host window with WebView2 rendering a React interface and does not replace the game renderer. Runtime access is provided by XBase's `XBase::VI` backend. Pages cover player state, health and stamina rates, cash viewing/editing and transactional cash rewards, wanted levels up to six stars with a configurable limit, ragdoll/invisible/breath/bulletproof-tyre/noclip protections, armour refill, staged teleports and saved locations, weapons and ammo with inventory read-back verification, current-weapon ammo refill, current-vehicle repair/appearance/fuel/nitro, a searchable 329-model vehicle catalog with forward spawning, character attributes plus relationship and criminal records, world clock, time scale, loaded-weather switching, Native diagnostics, logs, and the same dual-source update check, version skipping and reminder snoozing as the trilogy.

| File | Purpose |
| --- | --- |
| `XMenuVI.dll` | Injected menu module |
| `XMenuVILoader.exe` | Window picker, injector, show and eject helper |
| `XMenuVITests.exe` | Config, translation and IPC tests |
| `XMenuVITestHost.exe` | Injection smoke-test host |

Build order:

```bat
cd /d F:\GTA\DEV\XBase
BuildVI.bat Release --no-pause

cd /d F:\GTA\DEV\XMenu
BuildVI.bat Release --no-pause
```

Run `XMenuVILoader.exe`, choose the game window and inject. Press `M` in game to open the menu and `Esc` to close it. Use `XMenuVILoader.exe --show <PID>` to show an existing instance or `--eject <PID>` to unload it.

Configuration is stored at `<game>\XBase\Mods\XMenu\vi.config.json`; logs are written to `<game>\XBase\Mods\XMenu\debug.log`. The verified build is `Scarlett 1.0.2.1`; unknown builds stay diagnostic-only by default.

See [vi/README_zh.md](./vi/README_zh.md) for the full Chinese guide.

## Requirements

- [DirectX End-User Runtime](https://www.microsoft.com/en-us/download/details.aspx?id=35)
- [Visual C++ Redistributable 2022 x86](https://aka.ms/vs/17/release/vc_redist.x86.exe)
- [Ultimate ASI Loader](https://github.com/ThirteenAG/Ultimate-ASI-Loader/releases)
- [SilentPatch](https://gtaforums.com/topic/669045-silentpatch/) recommended
- [D3D8to9](https://github.com/crosire/d3d8to9/releases) GTA III / Vice City only

## Installation

### Option A: Installer

1. Prepare the game install.
2. Run `XMenuInstaller.exe` and follow the wizard.
3. Optional components: ASI Loader, SilentPatch, D3D8to9, or XMenu only.
4. Before writing files, the installer validates `XBase\Mods\XMenu\package.json`, `engines.xbase`, the shared runtimes, the Panel bundle, and the WebUI against the current XBase layout.
5. Version info prefers GTAMODX; packages come from GitHub Releases.
6. Start the game and press `M`.

### Option B: Manual copy

1. Install requirements.
2. Copy `XMenuSA.asi` (matching your game: `XMenuVC.asi` / `XMenuIII.asi`) into the game's `plugins` folder (or game root).
3. Copy the `XBase` folder into the game root. It holds `Library\` (shared runtime and the WebView2 loader) and `Mods\XMenu\` (data, `ui.html`, and `package.json`).
4. For GTA III / Vice City, also copy `d3d8.dll`.
5. Start the game and press `M`.

Recommended layout:

```text
GameRoot/
├─ plugins/
│  ├─ XMenuSA.asi      (use the asi matching your game)
│  ├─ XMenuVC.asi
│  └─ XMenuIII.asi
├─ XBase/
│  ├─ Library/
│  │  ├─ XBaseSA.dll / XBaseVC.dll / XBaseIII.dll
│  │  └─ WebView2Loader.dll
│  └─ Mods/
│     └─ XMenu/
│        ├─ package.json    mod manifest, validated before mount
│        ├─ ui.html         React UI entry
│        └─ data/
│           ├─ sa/
│           ├─ vc/
│           ├─ iii/
│           └─ i18n/
└─ d3d8.dll
```

Runtime files:

```text
XBase/Mods/XMenu/config.json
XBase/Mods/XMenu/debug.log
```

`config.json` stores menu state, hotkeys, weapon assist, fire rate, and more.  
Startup is staged across frames; resource JSON loads on demand.

## Add a new language

Language files:

```text
XBase/Mods/XMenu/data/i18n/<language>/
```

Source:

```text
src/data/i18n/<language>/
```

Copy an existing language folder, update `index.json`, and translate JSON **values** only. Keep keys unchanged. Then rebuild or copy into the game folder.

## Build

Visual Studio, MSVC, Win32; [plugin-sdk](https://github.com/DK22Pac/plugin-sdk) via `PLUGIN_SDK_DIR`; `tools/premake5.exe`.

XBase headers and libs are staged into `include/XBase` and `lib` by XBase's own `Build.bat Release`; both sides must come from the same source and configuration.

The web UI needs Node.js: run `pnpm install && pnpm run build` inside `react/` first, it produces `react/dist/ui.html`.

```bat
Build.bat Release --no-pause
```

Optional: `Debug` / `Release`, `--toolset v143|v145`, `--no-pause`.  
`Setup.bat` helps with first-time setup.

Batch files must keep CRLF endings; `cmd` cannot find `call :label` targets when they are LF. `.gitattributes` pins `*.bat` to CRLF, re-checkout or convert before building if the local copy was changed.

A missing `react/dist` only warns and skips the web UI, the asi is still produced, but the React interface will not open.

Output:

```text
build/bin/XMenuSA.asi
build/bin/XMenuVC.asi
build/bin/XMenuIII.asi
build/bin/XMenuInstaller.exe
build/bin/XBase/Library/XBase{SA,VC,III}.dll
build/bin/XBase/Mods/XMenu/package.json
build/bin/XBase/Mods/XMenu/ui.html
build/bin/XBase/Mods/XMenu/data/**
build/bin/XBase/Mods/XMenu/data/i18n/**
```

| Path | Purpose |
| --- | --- |
| `tools/build_i18n_split.py` | Maintain i18n data |
| `tools/check_ui_registry.py` | Validate registry ids against bridge methods, run it after editing `ui-schema.json` |
| `tools/dataEditor/` | Python data editor |
| `tools/build_plugin_sdk.bat` | Build plugin-sdk |
| `tools/resolve_vc_toolset.ps1` | Resolve MSVC toolset |

## Source layout

```text
XMenu/
├─ src/
│  ├─ app/            startup and lifecycle orchestration
│  ├─ controllers/    UI registry, bridge, feature logic
│  ├─ ui/             ImGui pages and sections
│  ├─ integration/    XBase adapter layer
│  ├─ game/ universal/ utils/ resources/
│  ├─ data/           i18n, per-game resources, ui-schema.json, package.json
│  └─ main.cpp
├─ react/             React web UI source
├─ installer/
├─ include/XBase/     XBase public headers (staged by XBase build)
├─ lib/               XBase and plugin-sdk static libs
├─ tools/
├─ Build.bat / Setup.bat / premake5.lua
└─ images/
```

`src/data/ui-schema.json` is the single description shared by the ImGui and React surfaces. Run `tools/check_ui_registry.py` after changing it.

## Links

- GitHub: [YuiNijika/XMenu](https://github.com/YuiNijika/XMenu)
- GTAMODX: [XMenu page](https://gtamodx.com/mods/xmenu)
- Bilibili: [Tomoriゞ](https://space.bilibili.com/435502585)
- QQ Group: [GTAMODX QQ Group](https://gtamodx.com/qqun)

> XMenu is free. Reselling or commercial redistribution is not allowed.
