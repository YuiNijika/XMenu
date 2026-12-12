#pragma once

#include <XBase/UI.h>
#include <XBase/WebView.h>

#include <string>

// React 界面，网页面板承载前端页面，通过网页桥接调用 XBase
namespace Controllers::ReactUi {

void Install();
void Process();

bool IsActive();
bool Enable(bool enable);

// 启用前先跑这一套检查，包括系统版本、网页视图能力、运行时和页面文件
bool IsAvailable(std::string& reason);

// 面板在屏幕上的位置与大小，网页端拖动与缩放时用
XBase::Rect PanelBounds();

// 网页面板所在的 WebView 实例。绘制抓帧与转发输入必须按这个实例操作，
// 无参重载作用于默认实例，而 XMenu 的面板建在自己的实例上
XBase::WebView::WebViewId Instance();

// 存档不能从界面线程直接触发，挂到游戏线程那一帧去执行
void QueueSaveGame();

} // namespace Controllers::ReactUi
