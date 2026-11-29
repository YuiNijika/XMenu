#pragma once

namespace XMenuPluginHost {

// 取得共享运行时并注册宿主服务；必须在游戏初始化前调用。
// onGameInit/onProcess 是 XMenu 自身的逻辑回调，由共享运行时在同一宿主事件链里驱动，
// 因此调用方不要再单独调用 XBase::Host::Install，否则会覆盖共享运行时的分发器。
bool Install(
    void (*onGameInit)(void*),
    void (*onProcess)(void*),
    void* userData = nullptr);
void Shutdown();

// 在 XMenu 自己唯一的渲染帧里驱动插件 Overlay
void RenderPlugins();

// 插件持有 onRender 或 XBase 面板可见时，XMenu 需要保持后台渲染帧，
// 否则插件 Overlay 不会执行。面板可见期间的游戏输入由宿主统一接管。
bool WantsBackgroundRender();

} // namespace XMenuPluginHost
