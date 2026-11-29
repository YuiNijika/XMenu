#pragma once

#include <functional>
#include <string>

// 不在这里包含 <Windows.h>：WebView2.h 必须先于 Windows.h 被包含，
// 否则 MIDL 生成的 interface 宏会被打乱。
#ifndef _WINDEF_
struct HWND__;
using HWND = HWND__*;
#endif

// GTA VI 专用的 x64 WebView2 宿主。
//
// 与三部曲的 XBase::WebView 不同，这里不依赖 D3D9 抓帧、游戏渲染钩子或
// plugin-sdk；窗口和消息循环由调用方（XMenuVI）持有，本模块只负责浏览器
// 环境、控制器、虚拟主机映射和 JSON 消息通道。
namespace XBase::VIWebView {

struct Bounds {
    int x = 0;
    int y = 0;
    int width = 1;
    int height = 1;
};

using MessageHandler = std::function<void(const std::string& json)>;

// WebView2 Runtime 与 x64 WebView2Loader 是否可用。
bool IsRuntimeAvailable();

// 必须在拥有消息循环的线程调用。hostWindow 由调用方创建并持有，
// pageDirectory 通常是 XBase\Mods\XMenu，pageFile 为 ui.html。
bool Initialize(
    HWND hostWindow,
    const std::string& pageDirectory,
    const std::string& pageFile = "ui.html");

// 释放浏览器与控制器；宿主窗口仍由调用方销毁。
void Shutdown();

// 在消息循环中每帧调用，处理尺寸同步与延迟创建。
void Process();

[[nodiscard]] bool IsInitialized();
[[nodiscard]] bool IsReady();
[[nodiscard]] HWND Window();

void SetBounds(const Bounds& bounds);
[[nodiscard]] Bounds GetBounds();

void SetVisible(bool visible);
[[nodiscard]] bool IsVisible();

void SetMessageHandler(MessageHandler handler);

// 原生向网页投递 JSON，网页用 chrome.webview 的 message 事件接收。
bool PostJson(const std::string& json);
// 注入在页面脚本之前执行的代码，可在控制器创建前登记。
bool InjectScript(const std::string& script);
// 把本地目录映射为虚拟 https 主机。
bool MapFolder(const std::string& hostName, const std::string& folderPath);
bool Navigate(const std::string& url);
bool Reload();
void SetZoom(float factor);

[[nodiscard]] const char* LastError();
[[nodiscard]] std::string CurrentUrl();
[[nodiscard]] std::string CurrentTitle();

} // namespace XBase::VIWebView
