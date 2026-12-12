#pragma once

namespace XBase::Scene {

struct AnimationOptions {
    bool loop = false;
    bool secondary = false;
    bool onTargetPed = false;
};

void Process();
void NotifyGameInit();
void Shutdown();
bool PlayAnimation(const char* group, const char* name, bool loop);
bool PlayAnimation(const char* group, const char* name, const AnimationOptions& options);
bool StopAnimation();

// 让主角掏出手机。SA 调用原生手机任务并在 durationMs 后收起；
// VC 切到手持引爆器（模型可由模组资源替换），III 不支持。
bool UseMobilePhone(int durationMs);

bool PlayParticle(const char* name);
bool RemoveAllParticles();
bool RemoveLatestParticle();
bool StartCutscene(const char* name);
bool StartCutscene(const char* name, int interior);
bool StopCutscene();
bool IsCutsceneRunning();

const char* GetMissionStatus();
bool FailMission();
bool StartMission(int missionId);
bool AbortMission();
bool PassMission();
bool SetMissionTimerFrozen(bool frozen);
bool IsMissionTimerFrozen();
bool SetFightingStyle(int style);
bool SetWalkingStyle(int style);

} // namespace XBase::Scene
