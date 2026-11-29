#pragma once

namespace XBase::Bounce {

struct Settings {
    bool enabled = false;
    bool otherVehicles = false;
    bool people = false;
    float bpm = 135.0f;
    float amplitude = 0.20f;
    int easing = 1;
};

bool SetSettings(const Settings& settings);
Settings GetSettings();
void Init();
void NotifyGameInit();
void Process();
void Shutdown();

} // namespace XBase::Bounce
