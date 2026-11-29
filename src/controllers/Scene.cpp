#include "Scene.h"
#include <XBase/Capabilities.h>
#include <XBase/Scene.h>
#include "integration/XBaseBridge.h"
#include "ui/MenuState.h"

#include <cerrno>
#include <climits>
#include <cstdlib>

namespace Controllers::Scene {
    namespace {
        bool ParseInterior(const char* value, int& interior) {
            if (!value || !value[0]) {
                interior = 0;
                return true;
            }

            errno = 0;
            char* end = nullptr;
            const long parsed = std::strtol(value, &end, 10);
            if (errno != 0 || end == value || *end != '\0' || parsed < 0 || parsed > UCHAR_MAX) {
                return false;
            }
            interior = static_cast<int>(parsed);
            return true;
        }
    }

    bool PlayPlayerAnimation() {
        XBase::Scene::AnimationOptions options;
        options.loop = MenuState::SceneAnimLoop;
        options.secondary = MenuState::SceneAnimSecondary;
        options.onTargetPed = MenuState::SceneAnimOnPed;
        const bool ok = XBase::Scene::PlayAnimation(
            MenuState::SceneAnimGroup,
            MenuState::SceneAnimName,
            options);
        MenuState::ShowNotice(ok ? "动画播放中" : "动画不可用", 1.8);
        return ok;
    }

    void StopPlayerAnimation() {
        XBase::Scene::StopAnimation();
        MenuState::ShowNotice("动画已停止", 1.5);
    }

    bool SpawnParticleAtPlayer() {
        const bool ok = XBase::Scene::PlayParticle(MenuState::SceneParticleName);
        MenuState::ShowNotice(ok ? "粒子已生成" : "粒子不可用", 1.8);
        return ok;
    }

    bool StartCutscene() {
        int interior = 0;
        const bool ok = ParseInterior(MenuState::SceneCutsceneInterior, interior)
            && XBase::Scene::StartCutscene(MenuState::SceneCutsceneName, interior);
        MenuState::ShowNotice(ok ? "过场已开始" : "过场不可用", 1.8);
        return ok;
    }

    void StopCutscene() {
        XBase::Scene::StopCutscene();
    }

    bool IsCutsceneRunning() {
        return XBase::Scene::IsCutsceneRunning();
    }

    const char* GetMissionStatus() {
        return XBase::Scene::GetMissionStatus();
    }

    bool StartMission(int missionId) {
        const bool ok = XBase::Scene::StartMission(missionId);
        MenuState::ShowNotice(ok ? "任务已开始" : "任务无法启动", 1.8);
        return ok;
    }

    void FailMission() {
        XBase::Scene::FailMission();
        MenuState::ShowNotice("已失败当前任务", 1.5);
    }

    void AbortMission() {
        const bool ok = XBase::Scene::AbortMission();
        MenuState::ShowNotice(ok ? "已中止当前任务" : "当前没有进行中的任务", 1.8);
    }

    bool PassMission() {
        const bool ok = XBase::Scene::PassMission();
        MenuState::ShowNotice(ok ? "已强制通过当前任务" : "当前没有可完成的任务", 1.8);
        return ok;
    }

    void ProcessHost() {
        // 任务计时器冻结是持续状态，每帧按界面开关重新下发，避免被任务脚本覆盖
        if (!XBaseBridge::HasCapability(XBase::FeatureCapability::SceneMissionTimer)) {
            MenuState::SceneMissionTimerFrozen = false;
            return;
        }
        XBase::Scene::SetMissionTimerFrozen(MenuState::SceneMissionTimerFrozen);
    }

    void SetFightingStyle(int styleIndex) {
        XBase::Scene::SetFightingStyle(styleIndex);
    }

    void SetWalkingStyle(int styleIndex) {
        XBase::Scene::SetWalkingStyle(styleIndex);
    }

    void RemoveAllParticles() {
        XBase::Scene::RemoveAllParticles();
    }

    void RemoveLatestParticle() {
        XBase::Scene::RemoveLatestParticle();
    }
}
