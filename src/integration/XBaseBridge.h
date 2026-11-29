#pragma once

#include <XBase/Capabilities.h>
#include <XBase/Core.h>

namespace XBaseBridge {

// 宿主接管分发后，同一帧只有这里的 Core::Process 会执行；
// WebView 必须留在域掩码里，否则浏览器永远不会进入创建阶段。
// Overlay 与 Panel 仍由宿主自己的界面实现，避免和 React 面板重复绘制。
inline constexpr XBase::Core::DomainMask GameplayDomains =
    XBase::Core::AllDomains
    & ~(XBase::Core::DomainBit(XBase::Core::Domain::Overlay)
        | XBase::Core::DomainBit(XBase::Core::Domain::Panel));

bool IsWorldReady();
void Init();
void Process();
void SetEnabledDomains(XBase::Core::DomainMask enabledDomains);
void NotifyGameInit();
void Shutdown();
XBase::CapabilitySupport GetCapabilitySupport(XBase::Capability capability);
XBase::CapabilitySupport GetCapabilitySupport(XBase::FeatureCapability capability);
bool HasCapability(XBase::Capability capability);
bool HasCapability(XBase::FeatureCapability capability);
bool IsDomainEnabled(XBase::Core::Domain domain);

} // namespace XBaseBridge
