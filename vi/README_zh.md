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

## 启动器兼容

Victory（`victory.exe`）这类加载器会把游戏映像当作 DLL 映射进自己的进程，此时进程主模块是启动器而不是游戏。XBase 会先在进程模块列表中按版本档案（PE 时间戳 + 映像大小）定位游戏映像，再安装 Native hook；因此注入目标应当选择启动器窗口对应的进程。

会话页的“映像基址 / PE 时间戳 / 映像大小”显示的是定位到的游戏模块，不是启动器模块。如果这三项与 `Scarlett 1.0.2.1` 一致，说明定位正确。

## 界面令牌

配色沿用 GTA6 菜单原来的深紫暗色，VI 与 React 深色面板共用同一组语义槽位。主题 `0` 为 XMenu 深色，主题 `1` 为午夜蓝，配置编号与旧版保持一致。

| 语义 | 默认主题 | 用途 |
|---|---|---|
| background | `#121417` | 窗口与内容区底色 |
| surface | `#181A1F` | 侧栏、卡片、弹出面板 |
| control | `#21242E` | 输入框与控件底色 |
| text | `#EBEDF5` | 正文与标题 |
| textMuted | `#8F96A8` | 说明文字、未选中导航 |
| accent | `#A380DB` | 勾选、滑杆、焦点 |
| selected | `#5C427F` | 选中导航 |
| primaryText | `#FFF5FF` | 选中导航上的文字 |
| success | `#6BE09A` | 就绪、可用、操作成功 |
| warning | `#F29E6B` | 未就绪、不可用 |
| notice | `#F5C766` | 注意事项与警告日志 |
| danger | `#FF7575` | 错误与失败状态 |

默认主题圆角为窗口 `10px`、子面板 `8px`、控件 `6px`、滑杆抓取点 `5px`；窗口内边距 `18×16px`，控件间距 `10×10px`。导航项高度 `40px`，侧栏宽度 `172px`。

## 页面

| 页面 | 内容 |
|---|---|
| 会话 | PID、版本档、映像基址、PE 时间戳、映像大小、handler 数、Hook 状态、日志与配置路径 |
| 玩家 | 本地角色无敌、血量设置与回满、补满体力、0–6 星通缉与冻结、标点/坐标传送、现金查看/设置/增加 |
| 武器 | 20 把武器发放、背包数量回读、所选武器无限弹药、库存弹药调整（实验性） |
| 载具 | 当前载具无敌、维修、点火/熄火、扶正、外观预设、改装配方、额外件、脏污、标点传送 |
| 世界 | 读取当前时间、设置时分秒、前进 1 小时、暂停/恢复世界时钟（优先原生，线程 TLS 不可用时直接同步时钟对象） |
| Native | handler 总数、hash 查询、本版绑定 Native 的可用状态 |
| 设置 | 中英文、主题、呼出按键、窗口尺寸、未知版本诊断、栈回溯、保存配置、双源更新检测 |
| 日志 | `XBase\Mods\XMenu\debug.log` 最近内容 |
| 关于 | 版本、作者、项目地址与单人模式说明 |

角色无敌、生命值、通缉和传送只作用于本地 Ped。载具无敌与状态/外观操作只作用于当前乘坐载具：切换载具时先还原上一辆的无敌状态，下车后不会继续影响场景车辆。通缉星级上限固定为 6。

菜单隐藏后仍会继续调用 `XBase::VI::Refresh()`，因此切换载具、离开载具或角色重生时，持久开关会继续跟随当前对象，而不是只在菜单打开时生效。

武器使用 GTA VI 的库存/物品类 Native，属于实验性能力：离线模式或后续版本可能拒绝执行。`SET_INVENTORY_ITEM_COUNT` 会先检查物品定义的 `[def+0x19] == 1`，武器条目不满足该条件时会被静默跳过，这正是旧版“界面成功但背包没有武器”的原因。现在发放时会先调用 `GIVE_ITEM` 登记物品，再直接调用同一套库存读写函数设置数量，并在写入后回读背包数量；只有回读数量大于零才返回成功。弹药修改同样会回读目标值，数量被游戏限制或物品定义不匹配时会返回明确错误，不再显示假成功。武器页会显示 `GIVE_ITEM` / `SET_INVENTORY_ITEM_COUNT` / 库存回读 / 无限弹药 Native 的可用状态，目录读取失败时提供重试按钮。

现金读取使用已验证的本地玩家库存、现金物品定义与物品集合回调，写入后立即回读 `+0x18` 的 64 位数量并校验一致性。现金只作用于本地玩家，允许范围为 `0 - 1,000,000,000,000`；“设为”会替换当前现金，“增加”会在当前值上累加并限制在合法范围内。

网页桥接的每个请求都有 8 秒超时和清理逻辑；页面在控制器就绪前发出的请求即使被宿主丢弃，也会以错误结束并允许重试，不会让 Promise 永久挂起。世界页的时钟暂停只停止世界时间，不会冻结任务脚本计时器。

暂停时钟在调用 `PAUSE_CLOCK` 前会先用与游戏内部相同的脚本线程路径探测世界时钟对象。脚本更新队列在 `update_all` 返回后执行，当前线程 TLS 可能已清空，此时 XBase 会遍历脚本线程表定位 `[thread + 0x378]` 的世界时钟对象，并按原生同样的逻辑直接同步 `clock+0x123` 暂停位和全局暂停标记，不再调用会解引用空指针的 `PAUSE_CLOCK`。只有世界时钟尚未建立（主菜单、加载、任务转场）时才安全拒绝；该预期状态只记录一次单行警告，不再输出完整调用栈。退出菜单时只会恢复本库实际持有的暂停状态；用户主动取消暂停后不会在卸载时再次暂停。

## 更新检测

VI 菜单与三部曲使用同一套双源策略：先请求 GTAMODX 的 `data.version`，失败后回退 GitHub Releases 的 `tag_name`。检测在独立后台线程执行，不会阻塞菜单或游戏脚本线程；结果缓存 24 小时，手动“检查更新”会跳过缓存强制请求。

设置页会显示本地版本、云端版本、检测来源与版本状态，并提供“检查更新”“打开下载页”“跳过此版本”以及 1 / 3 / 7 天后提醒。发现新版本时，菜单顶部会显示提醒；跳过或延后策略会写入本地状态文件，新版本号出现后自动恢复提醒。

## 配置与日志

| 内容 | 路径 |
|---|---|
| 配置 | `<游戏根目录>\XBase\Mods\XMenu\vi.config.json` |
| 日志 | `<游戏根目录>\XBase\Mods\XMenu\debug.log` |
| 更新状态 | `<游戏根目录>\XBase\Mods\XMenu\vi.update.json` |

VI 配置与更新状态使用独立文件名，不会覆盖 32 位 XMenu 的 `config.json`。日志与 32 位 XMenu 共用 `debug.log`，启动时会追加会话记录。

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
    "wantedFrozen": false,
    "healthValue": 200,
    "infiniteAmmo": false,
    "weaponIndex": 0,
    "weaponQuantity": 1,
    "weaponAmmo": 500,
    "teleportVehicle": true
  },
  "vehicle": {
    "godMode": false,
    "presetIndex": 0,
    "recipe": 0,
    "extra": 0,
    "extraEnabled": true,
    "dirt": 0.0
  },
  "world": {
    "hour": 12,
    "minute": 0,
    "second": 0,
    "paused": false
  }
}
```

## 限制

- 只支持 x64 GTA VI，不能放进 32 位三部曲的 `plugins` / `scripts`。
- 当前已验证版本档为 `Scarlett 1.0.2.1`，PE 时间戳 `0x6AF783D4`，映像大小 `0x0B06D000`。
- 未知版本需要开启“允许未知版本（仅诊断）”，且仍需通过 `.text` 特征码与线程结构校验。
- 当前开放的 Native hash、参数顺序与返回值均按 `Scarlett 1.0.2.1` 的 handler 反汇编核对；其他版本即使开放诊断模式也不保证行为一致。
- 通缉等级最多 6 星。设置通缉时会同时调用 `SET_MAX_WANTED_LEVEL(6)`，避免原版上限覆盖菜单设置。
- 武器与库存 Native 可能受离线模式、任务状态和物品定义限制；菜单会标明“实验性”，失败会回读校验并返回明确原因，不会崩溃或影响其他功能。启用无限弹药后，XBase 会随玩家快照重发所选武器的标记。
- 现金功能依赖 `Scarlett 1.0.2.1` 的库存函数 RVA；版本不匹配、库存未加载或现金物品不存在时会明确拒绝，不会写入错误地址。
- 载具维修、点火、外观预设、改装配方、额外件、脏污和扶正都只读取当前乘坐载具，不会遍历或修改周围车辆。
- 翻转载具只校正 X/Y 旋转并保留朝向；不会自动清空速度或把载具瞬移到玩家脚下。
- 世界时钟暂停不等同于任务计时器冻结；当前版本不修改任务脚本计时器。暂停前会探测世界时钟对象；当前线程 TLS 不可用时会从脚本线程表定位时钟对象并直接同步暂停位，主菜单、加载或任务转场中不会调用 `PAUSE_CLOCK`。
- GTA VI 的 Native handler 使用 RAGE 的 `scrNativeCallContext` 布局（`+0x00` 参数指针、`+0x08` 返回指针、`+0x10` 参数个数），已按真实 handler 反汇编校验；不要套用 GTA V 的字段顺序。
- 每个 handler 调用都由 SEH 隔离：单个 Native 触发访问违例时只会禁用该 hash 并写入日志，不会带走游戏进程。
- 卸载时如果脚本更新 Hook 无法安全移除，DLL 会保持加载，避免游戏跳到已释放内存。
- 卸载前会排队恢复本库施加的玩家/载具无敌并清除无限弹药；若游戏脚本线程长时间不更新，日志会记录恢复超时警告。

## 测试

```bat
cd /d F:\GTA\DEV\XBase
BuildVI.bat Release --no-pause

cd /d F:\GTA\DEV\XMenu
BuildVI.bat Release --no-pause -Smoke
```

预期输出：

```text
XBaseVI tests: 44 checks, 0 failures
XMenuVI tests: 383 checks, 0 failures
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
| 菜单初始化失败 | WebView2 Runtime / x64 Loader 是否缺失，或 React 资源 `ui.html` 是否存在 |
| 按 M 没反应 | 游戏是否在前台；呼出键是否在设置页被改过 |
| Native 不可用 | 版本档、特征码和 handler 扫描是否通过；会话页的 PE 时间戳/映像大小是否与游戏 exe 一致（不是启动器的） |
| 用 Victory 启动器时版本档不匹配 | 确认注入的是启动器进程；日志中应出现“按版本档案在进程模块中定位游戏映像” |
| 功能按钮不可用 | 是否进入游戏世界、是否乘坐载具、是否设置地图标点 |
| 武器操作提示失败 | 属于实验性库存 Native；错误会带上具体原因，例如物品定义缺失、库存未就绪或回读为零 |
| 武器发放后背包仍未出现 | 现在会回读真实数量并直接报错；日志中应包含 `VI: 武器 ... 数量=...，回读=...`，可据此确认是物品定义不匹配还是库存服务拒绝 |
| 现金显示不可用 | 是否已进入游戏世界；当前版本档是否为 `Scarlett 1.0.2.1`；日志中是否有库存函数缺失或现金物品定义缺失 |
| 更新检测失败 | 检查网络与代理；GTAMODX 与 GitHub 都不可用时日志会记录双源失败，已有缓存在 24 小时内仍可显示 |
| 载具设置没有生效 | 确认仍乘坐目标载具；所有载具操作只作用于当前载具 |
| 卸载后仍显示已加载 | Hook 移除失败，DLL 被固定加载；重启游戏后再更新 |
