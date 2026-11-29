# XMenu VI

> GTA VI 的 x64 外部注入菜单。界面、配置与热键在 XMenu 中，游戏能力全部由 XBase 的 `XBase::VI` 后端提供。

## 产物

| 文件 | 落点 | 用途 |
|---|---|---|
| `XMenuVI.dll` | 游戏目录或任意可读路径 | 菜单本体 |
| `XMenuVILoader.exe` | 与 DLL 同目录 | 窗口选择、注入、显示、卸载 |
| `XMenuVITests.exe` | 构建目录 | 单元测试 |
| `XMenuVITestHost.exe` | 构建目录 | 注入与卸载冒烟测试宿主 |

`XMenuVILoader.exe` 默认加载同目录的 `XMenuVI.dll`，也可以用 `--dll <路径>` 指定。

## 构建

先构建 XBase VI 静态库：

```bat
cd /d F:\GTA\DEV\XBase
BuildVI.bat Release --no-pause
```

产物：

```text
XBase\build\bin\vi\XBaseVI.lib
XBase\build\bin\vi\XBaseVITests.exe
```

再构建 XMenu VI：

```bat
cd /d F:\GTA\DEV\XMenu
BuildVI.bat Release --no-pause
```

产物：

```text
XMenu\build\bin\vi\XMenuVI.dll
XMenu\build\bin\vi\XMenuVILoader.exe
XMenu\build\bin\vi\XMenuVITests.exe
XMenu\build\bin\vi\XMenuVITestHost.exe
XMenu\build\vi\dist\
```

构建脚本会运行配置、文案与 IPC 测试。需要额外验证真实 DLL 注入与卸载时：

```bat
BuildVI.bat Release --no-pause -Smoke
```

冒烟测试会启动一个屏幕外的测试宿主窗口，注入 `XMenuVI.dll`，等待就绪后请求卸载。测试不依赖 GTA VI，也不需要操作游戏窗口。

## 使用

1. 启动 GTA VI，进入单人模式。
2. 运行 `XMenuVILoader.exe`。
3. 从列表选择游戏窗口，或使用 `--pid <PID>` 直接指定。
4. 回到游戏按 `M` 打开菜单，`Esc` 关闭。

常用命令：

```text
XMenuVILoader.exe                 交互式选择窗口
XMenuVILoader.exe --list          列出可见窗口
XMenuVILoader.exe --pid 1234      注入到指定 PID
XMenuVILoader.exe --show 1234     显示已加载菜单
XMenuVILoader.exe --eject 1234    请求卸载
XMenuVILoader.exe --dll D:\XMenuVI.dll
```

菜单窗口是独立顶层窗口，带 `WS_EX_TOPMOST`，显示时位于游戏窗口上方。隐藏时不强制切换游戏焦点。

## 页面

| 页面 | 内容 |
|---|---|
| 会话 | PID、版本档、映像基址、PE 时间戳、映像大小、handler 数、Hook 状态、日志与配置路径 |
| 玩家 | 本地角色无敌、补满体力、设置/清除通缉、传送到地图标点 |
| 载具 | 当前载具无敌、载具传送到地图标点、当前载具实体与坐标 |
| Native | handler 总数、hash 查询、本版绑定 Native 的可用状态 |
| 设置 | 中英文、主题、呼出按键、窗口尺寸、未知版本诊断、栈回溯、保存配置 |
| 日志 | `XBase\Mods\XMenu\debug.log` 最近内容 |
| 关于 | 版本、作者、项目地址与单人模式说明 |

角色无敌只作用于本地 Ped；载具无敌只作用于当前乘坐载具，切换或离开时还原上一辆。不会把效果扩散到行人和场景车辆。

菜单隐藏后仍会继续调用 `XBase::VI::Refresh()`，因此切换载具、离开载具或角色重生时，持久开关会继续跟随当前对象，而不是只在菜单打开时生效。

## 配置与日志

| 内容 | 路径 |
|---|---|
| 配置 | `<游戏根目录>\XBase\Mods\XMenu\vi.config.json` |
| 日志 | `<游戏根目录>\XBase\Mods\XMenu\debug.log` |

VI 配置使用独立文件名，不会覆盖 32 位 XMenu 的 `config.json`。日志与 32 位 XMenu 共用 `debug.log`，启动时会追加会话记录。

常用配置字段：

```json
{
  "general": {
    "language": "zh",
    "theme": 0,
    "hotkey": "M",
    "allowUnknownProfile": false,
    "stackTrace": true
  },
  "window": {
    "width": 820,
    "height": 680
  },
  "player": {
    "godMode": false,
    "wantedLevel": 0,
    "teleportVehicle": true
  },
  "vehicle": {
    "godMode": false
  }
}
```

## 限制

- 只支持 x64 GTA VI，不能放进 32 位三部曲的 `plugins` / `scripts`。
- 当前已验证版本档为 `Scarlett 1.0.2.1`，PE 时间戳 `0x6AF783D4`，映像大小 `0x0B06D000`。
- 未知版本需要开启“允许未知版本（仅诊断）”，且仍需通过 `.text` 特征码与线程结构校验。
- 没有验证过 Native hash 与签名的功能不会开放，包括生命值、现金、维修、改装与车辆不翻。
- 卸载时如果脚本更新 Hook 无法安全移除，DLL 会保持加载，避免游戏跳到已释放内存。
- 卸载前会排队恢复本库施加的玩家与载具无敌；若游戏脚本线程长时间不更新，日志会记录恢复超时警告。

## 测试

```bat
cd /d F:\GTA\DEV\XBase
BuildVI.bat Release --no-pause

cd /d F:\GTA\DEV\XMenu
BuildVI.bat Release --no-pause -Smoke
```

预期输出：

```text
XBaseVI tests: 16 checks, 0 failures
XMenuVI tests: 249 checks, 0 failures
XMenu VI is ready. Press M in the game.
XMenu VI unloaded from PID ...
XMenuVI smoke test passed.
```

## 排查

| 现象 | 检查 |
|---|---|
| 加载器找不到游戏窗口 | 游戏是否已启动；是否在交互式桌面会话；尝试用 `--list` 查看 |
| 注入失败 | 目标是否为 x64；`XMenuVI.dll` 是否为 x64；是否有权限打开目标进程 |
| 加载器显示启动失败 | 看 `XBase\Mods\XMenu\debug.log` 与加载器返回的会话消息 |
| 菜单初始化失败 | D3D11 设备创建、窗口创建或 ImGui 后端是否失败 |
| 按 M 没反应 | 游戏是否在前台；呼出键是否在设置页被改过 |
| Native 不可用 | 版本档、特征码和 handler 扫描是否通过；当前版本是否命中已验证档 |
| 功能按钮不可用 | 是否进入游戏世界、是否乘坐载具、是否设置地图标点 |
| 卸载后仍显示已加载 | Hook 移除失败，DLL 被固定加载；重启游戏后再更新 |
