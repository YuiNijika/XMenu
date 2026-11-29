#pragma once

#include <functional>
#include <string>

#include "Json.h"

// GTA VI 的网页桥接。
//
// XBase 负责 vi.* 能力与日志/剪贴板等公共方法；菜单、窗口和配置相关方法由
// XMenuVI 通过 RegisterMethod 注册。网页侧统一使用 window.xbase.call。
namespace XBase::VIWebBridge {

using MethodHandler = std::function<Json::Value(const Json::Value& params)>;

bool RegisterMethod(const std::string& method, MethodHandler handler);
void UnregisterMethod(const std::string& method);

void Install();
void Shutdown();
[[nodiscard]] bool IsInstalled();

bool Emit(const std::string& event, const Json::Value& payload);

} // namespace XBase::VIWebBridge
