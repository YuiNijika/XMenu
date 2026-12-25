/**
 * --------------------------------------------------------------------------------------------
 * XMenu
 * 作者：鼠子(YuiNijika)
 * 版本：@XMENU_VERSION
 * 网站：https://gtamodx.com/mods/xmenu
 * GitHub：https://github.com/YuiNijika/XMenu
 * QQ群：https://gtamodx.com/qqun
 * 声明：永久免费禁止倒卖，禁止用于商业用途。
 * 若有任何问题, 请加入QQ群或前往GitHub发布issue反馈。
 * --------------------------------------------------------------------------------------------
 */

#include <cstring>
#include <string>

#include "app/Startup.h"
#include "controllers/BulletAssist.h"
#include "integration/XBaseBridge.h"
#include "ui/Menu.h"
#include "utils/AppConfig.h"
#include "utils/I18n.h"
#include "utils/Log.h"
#include "ui/MenuState.h"
#include "controllers/ReactUi.h"
#include "Identity.h"
#include "utils/UpdateChecker.h"

#include <XBase/Hooks.h>
#include <XBase/WebBridge.h>
#include <XBase/WebView.h>
#include <XBase/Host.h>
#include <XBase/Input.h>
#include <XBase/Runtime.h>
#include <XBase/Targeting.h>
#include <XBase/Panel.h>
#include "controllers/Targeting.h"
#include "controllers/Mods.h"

extern const bool XMENU_DEBUG_MODE = false;
// 名称版本作者统一来自 package.json，由 ModIdentity::Load 覆盖
const char* XMENU_GITHUB = "https://github.com/YuiNijika/XMenu";
const char* XMENU_BILIBILI = "https://space.bilibili.com/435502585";
const char* XMENU_GITHUB_API = "https://api.github.com/repos/YuiNijika/XMenu/releases/latest";
const char* XMENU_TECH_STACK = "C++ / XBase Runtime API";
const char* XMENU_OPEN_SOURCE_LIBS = "XBase";

namespace {

bool xMenuActive = false;
XBase::Hooks::DrawCallbackId xMenuDrawCallbackId;

// 启动阶段依次为等待游戏初始化、配置、产品逻辑、渲染钩子、收尾与就绪
int bootstrapStage = -1;

void ShowRenderBackendFailedMessage() {
    XBase::Host::ShowMessage("XMenu: XBase 渲染后端初始化失败，菜单渲染不可用");
}

void AdvanceBootstrap() {
    if (bootstrapStage < 0 || bootstrapStage >= 4) return;

    static bool coreInited = false;
    if (bootstrapStage == 0) {
        if (!coreInited) {
            Log::Info("分帧初始化[0]: ModIdentity + I18n + AppConfig");
            ModIdentity::Load();
            I18n::Init();
            AppConfig::Init();
            coreInited = true;
        }
        bootstrapStage = 1;
        return;
    }

    if (bootstrapStage == 1) {
        Log::Info("分帧初始化[1]: XBase + UpdateChecker");
        UpdateChecker::Start(ModIdentity::Version.c_str());
        XBaseBridge::Init();
        Controllers::BulletAssist::Init();
        bootstrapStage = 2;
        return;
    }

    if (bootstrapStage == 2) {
        Log::Info("分帧初始化[2]: XBase 渲染后端");
        xMenuDrawCallbackId = XBase::Hooks::RegisterDrawCallback([]() {
            XBase::Targeting::Draw();
            Menu::Draw();
        });
        const bool hookReady = static_cast<bool>(xMenuDrawCallbackId) && XBase::Hooks::Init();
        if (hookReady) {
            // 网页页可以调用 XBase API，前端框架因此可以替代 ImGui 写界面
            XBase::WebBridge::Install();
            Controllers::ReactUi::Install();
            // 启用前先确认系统版本与网页视图都可用，不合格就写回 ImGui，避免每次启动都失败一次
            if (AppConfig::GetUiMode() == "react") {
                std::string reason;
                if (Controllers::ReactUi::IsAvailable(reason)) {
                    Controllers::ReactUi::Enable(true);
                } else {
                    Log::Warn(std::string("网页界面不可用，已改回 ImGui：") + reason);
                    MenuState::ReactUiFallbackReason = reason;
                    // III 只是当前处于独占全屏，用户选的仍是 WebUI；
                    // 不把回退写进配置，切到无边框重启后会自动恢复网页界面
                    const bool windowedRequired =
                        std::strcmp(XBase::Runtime::GetGameKey(), "iii") == 0
                        && XBase::Hooks::GetWindowMode() == XBase::Hooks::WindowMode::Fullscreen;
                    if (windowedRequired) {
                        MenuState::ReactUi = false;
                    } else {
                        AppConfig::SetUiMode("imgui");
                    }
                }
            }
        }

        if (hookReady) {
            xMenuActive = true;
            Log::Info("XBase 渲染后端初始化成功");
        } else {
            if (xMenuDrawCallbackId) {
                XBase::Hooks::UnregisterDrawCallback(xMenuDrawCallbackId);
                xMenuDrawCallbackId = {};
            }
            xMenuActive = false;
            XBase::Hooks::SetMenuVisible(false);
            ShowRenderBackendFailedMessage();
            Log::Error("XBase 渲染后端初始化失败；菜单渲染不可用，脚本逻辑继续执行");
        }
        bootstrapStage = 3;
        return;
    }

    bootstrapStage = 4;
    Log::Info("分帧初始化完成");
}

void OnGameInit() {
    XBase::Targeting::NotifyGameInit();
    Log::Info("游戏初始化事件触发（轻量阶段）");
    XBaseBridge::NotifyGameInit();
    bootstrapStage = 0;
}

void OnProcess() {
    // 面板打开时由宿主接管背景输入与后台渲染，沿用原面板可见性语义。
    static bool lastPanelVisible = false;
    const bool panelVisible = XBase::Panel::IsVisible();
    if (panelVisible != lastPanelVisible) {
        lastPanelVisible = panelVisible;
        XBase::Hooks::SetBackgroundInputActive(panelVisible);
    }

    if (bootstrapStage < 0) return;

    if (bootstrapStage < 4) {
        if (bootstrapStage >= 1 && !XBaseBridge::IsWorldReady()) return;
        AdvanceBootstrap();
        if (bootstrapStage < 4) return;
    }

    if (!XBaseBridge::IsWorldReady()) return;

    Menu::Process();
    XBaseBridge::Process();
    Controllers::Targeting::UpdateLabels();
    XBase::Targeting::Process();
    Controllers::Targeting::Process();
    XBase::Hooks::MaintainInputState();

    if (!xMenuActive) {
        if (XMENU_DEBUG_MODE && XBase::Hooks::HadInitFailure()) {
            static unsigned int hintCooldown = 0;
            if (hintCooldown++ % 1800 == 0) ShowRenderBackendFailedMessage();
        }
        return;
    }

    Controllers::ReactUi::Process();

    // 贴图模式下网页输入框获得焦点时按键要留给页面，不能把菜单热键抢回来
    // 焦点状态属于 XMenu 自己的 WebView 实例，无参重载查的是默认实例，永远为假
    if (!XBase::WebView::IsTextInputFocused(Controllers::ReactUi::Instance())
        && XBase::Input::WasPressed(AppConfig::GetMenuHotkey())) {
        XBase::Hooks::SetMenuVisible(!XBase::Hooks::IsMenuVisible());
    }

    // 目标链路只申请后台渲染，不接管全局输入。
    // 关闭菜单后仍由游戏处理镜头与鼠标，按鼠标中键进入看门狗式锁定。
}

bool InitXMenu() {
    Log::Info("注册 XBase Host 事件");
    return XBase::Host::Install({OnGameInit, OnProcess});
}

} // namespace

// 入口必须导出，Bootstrap 靠它判断是否走单文件形态，探测不到会退回两段式去加载外部 payload
extern "C" __declspec(dllexport) void XBasePayloadAttach() {
    Log::Init();
    Log::Info("DLL 已加载，开始启动校验");
    if (!Startup::Validate()) {
        Log::Error("启动校验失败，XMenu 已停止初始化");
        return;
    }

    // 显示模式必须在游戏创建设备之前决定，窗口期交换链只能在这一刻建立。
    // 即使是全屏也要调用：XBase 需要在这一刻挂上渲染钩子，晚于设备创建就永远等不到。
    const int startupWindowMode = AppConfig::PeekStoredWindowMode();
    const XBase::Hooks::WindowMode startupMode =
        startupWindowMode == 1 ? XBase::Hooks::WindowMode::Windowed
        : startupWindowMode == 2 ? XBase::Hooks::WindowMode::Borderless
                                 : XBase::Hooks::WindowMode::Fullscreen;
    XBase::Hooks::PrepareStartupWindowMode(startupMode);

    if (InitXMenu()) {
        Log::Info("启动校验与 Host 注册通过");
    } else {
        Log::Error("Host 注册失败，XMenu 已停止初始化");
    }
}

extern "C" __declspec(dllexport) void XBasePayloadDetach() {
    Controllers::Mods::Shutdown();
    Controllers::BulletAssist::Shutdown();
    UpdateChecker::Shutdown();
    XBase::Host::Shutdown();
    XBaseBridge::Shutdown();
    if (xMenuDrawCallbackId) {
        XBase::Hooks::UnregisterDrawCallback(xMenuDrawCallbackId);
        xMenuDrawCallbackId = {};
    }
    XBase::Targeting::Shutdown();
    XBase::WebBridge::Shutdown();
    XBase::Hooks::Shutdown();
    Log::Shutdown();
}
