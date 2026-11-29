#pragma once

namespace XBase::Host {

using Callback = void (*)();

struct Callbacks {
    Callback onGameInit = nullptr;
    Callback onProcess = nullptr;
};

bool Install(const Callbacks& callbacks);
void Shutdown();
bool IsInstalled();

// Shows a transient XBase toast on the ImGui overlay. Messages may contain
// UTF-8 text and can be posted from any thread. They never touch the game HUD
// font pipeline, which is not safe for arbitrary multilingual text.
bool ShowMessage(const char* message);
// Queues a toast without blocking. The render callback consumes the queue and
// expires each message automatically.
bool QueueMessage(const char* message);

} // namespace XBase::Host
