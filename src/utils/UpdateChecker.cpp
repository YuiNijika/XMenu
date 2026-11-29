#include "UpdateChecker.h"
#include "utils/AppConfig.h"
#include "utils/Log.h"
#include <XBase/Platform.h>
#include <atomic>
#include <cctype>
#include <condition_variable>
#include <ctime>
#include <cstdio>
#include <mutex>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

extern const bool XMENU_DEBUG_MODE;
#include "../Identity.h"
extern const char* XMENU_GITHUB;

namespace {
    constexpr std::time_t CacheTtlSeconds = 24 * 60 * 60;
    constexpr const char* GtamodxApiUrl = "https://api.miomoe.cn/modx/mod/xmenu";
    constexpr const char* GithubApiUrl = "https://api.github.com/repos/YuiNijika/XMenu/releases/latest";
    constexpr const char* GithubReleasesUrl = "https://github.com/YuiNijika/XMenu/releases";
    constexpr const char* GtamodxPageUrl = "https://gtamodx.com/mods/xmenu";

    void DebugUpdate(const std::string& message) {
        if (XMENU_DEBUG_MODE) {
            Log::Info(std::string("更新检查调试：") + message);
        }
    }

    std::mutex updateMutex;
    std::mutex fileMutex;
    std::mutex workerMutex;
    std::condition_variable workerCv;
    std::thread worker;
    bool workerStop = false;
    bool workerWake = false;
    bool workerBusy = false;
    std::string pendingVersion;
    std::string configuredCurrentVersion;
    bool pendingUseCache = false;
    std::atomic<bool> checking{ false };
    std::atomic<bool> started{ false };
    std::atomic<bool> dismissed{ false };
    std::atomic<bool> debugUpdateDialog{ false };
    UpdateChecker::UpdateInfo updateInfo;
    UpdateChecker::PromptPolicy promptPolicy;
    std::atomic<bool> forcePrompt{ false };

    void LoadPromptPolicy() {
        std::lock_guard<std::mutex> fileLock(fileMutex);
        AppConfig::UpdatePromptState state;
        AppConfig::LoadUpdatePromptState(state);
        promptPolicy.remindAfter = state.remindAfter;
        promptPolicy.skippedVersion = state.skippedVersion;
        promptPolicy.remindersDisabled = state.remindersDisabled;
    }

    void SavePromptPolicy() {
        std::lock_guard<std::mutex> fileLock(fileMutex);
        AppConfig::UpdatePromptState state;
        state.remindAfter = promptPolicy.remindAfter;
        state.skippedVersion = promptPolicy.skippedVersion;
        state.remindersDisabled = promptPolicy.remindersDisabled;
        AppConfig::SaveUpdatePromptState(state);
    }

    std::string Trim(const std::string& value) {
        std::size_t begin = 0;
        while (begin < value.size() && std::isspace(static_cast<unsigned char>(value[begin]))) {
            ++begin;
        }

        std::size_t end = value.size();
        while (end > begin && std::isspace(static_cast<unsigned char>(value[end - 1]))) {
            --end;
        }

        return value.substr(begin, end - begin);
    }

    std::string NormalizeVersion(std::string value) {
        value = Trim(value);
        if (!value.empty() && (value[0] == 'v' || value[0] == 'V')) {
            value.erase(value.begin());
        }
        return value;
    }

    std::string MainVersion(const std::string& version) {
        const std::string normalized = NormalizeVersion(version);
        const std::size_t dash = normalized.find('-');
        return dash == std::string::npos ? normalized : normalized.substr(0, dash);
    }

    std::string PreRelease(const std::string& version) {
        const std::string normalized = NormalizeVersion(version);
        const std::size_t dash = normalized.find('-');
        return dash == std::string::npos ? std::string() : normalized.substr(dash + 1);
    }

    std::vector<int> ExtractVersionNumbers(const std::string& version) {
        std::vector<int> numbers;
        std::string current;

        for (const char ch : version) {
            if (std::isdigit(static_cast<unsigned char>(ch))) {
                current.push_back(ch);
                continue;
            }

            if (!current.empty()) {
                numbers.push_back(std::atoi(current.c_str()));
                current.clear();
            }
        }

        if (!current.empty()) {
            numbers.push_back(std::atoi(current.c_str()));
        }

        return numbers;
    }

    int CompareVersion(const std::string& left, const std::string& right) {
        const std::vector<int> leftNumbers = ExtractVersionNumbers(MainVersion(left));
        const std::vector<int> rightNumbers = ExtractVersionNumbers(MainVersion(right));
        const std::size_t count = leftNumbers.size() > rightNumbers.size() ? leftNumbers.size() : rightNumbers.size();

        for (std::size_t i = 0; i < count; ++i) {
            const int leftNumber = i < leftNumbers.size() ? leftNumbers[i] : 0;
            const int rightNumber = i < rightNumbers.size() ? rightNumbers[i] : 0;
            if (leftNumber != rightNumber) {
                return leftNumber > rightNumber ? 1 : -1;
            }
        }

        const std::string leftPre = PreRelease(left);
        const std::string rightPre = PreRelease(right);
        if (leftPre.empty() && rightPre.empty()) {
            return 0;
        }
        if (leftPre.empty()) {
            return 1;
        }
        if (rightPre.empty()) {
            return -1;
        }
        if (leftPre == rightPre) {
            return 0;
        }
        return leftPre > rightPre ? 1 : -1;
    }

    UpdateChecker::VersionStatus BuildStatus(const std::string& currentVersion, const std::string& latestVersion) {
        if (currentVersion.empty() || latestVersion.empty()) {
            return UpdateChecker::VersionStatus::Unknown;
        }

        const int comparison = CompareVersion(currentVersion, latestVersion);
        if (comparison > 0) {
            return UpdateChecker::VersionStatus::LocalNewer;
        }
        if (comparison < 0) {
            return UpdateChecker::VersionStatus::RemoteNewer;
        }
        return UpdateChecker::VersionStatus::Equal;
    }

    const char* SourceNameOf(UpdateChecker::UpdateSource source) {
        switch (source) {
        case UpdateChecker::UpdateSource::GTAMODX:
            return "GTAMODX";
        case UpdateChecker::UpdateSource::GitHub:
            return "GitHub";
        case UpdateChecker::UpdateSource::Unknown:
        default:
            return "Unknown";
        }
    }

    UpdateChecker::UpdateSource SourceFromName(const std::string& name) {
        if (name == "GTAMODX") {
            return UpdateChecker::UpdateSource::GTAMODX;
        }
        if (name == "GitHub") {
            return UpdateChecker::UpdateSource::GitHub;
        }
        return UpdateChecker::UpdateSource::Unknown;
    }

    void ApplyVersionInfo(
        const std::string& currentVersion,
        const std::string& latestVersion,
        const std::string& releaseUrl,
        UpdateChecker::UpdateSource source
    ) {
        std::lock_guard<std::mutex> lock(updateMutex);
        updateInfo.currentVersion = currentVersion;
        updateInfo.latestVersion = latestVersion;
        updateInfo.releaseUrl = releaseUrl;
        updateInfo.source = source;
        updateInfo.sourceName = SourceNameOf(source);
        updateInfo.status = BuildStatus(currentVersion, latestVersion);
        updateInfo.available = updateInfo.status == UpdateChecker::VersionStatus::RemoteNewer;
    }

    std::string DecodeJsonString(const std::string& value) {
        std::string decoded;
        decoded.reserve(value.size());

        for (std::size_t i = 0; i < value.size(); ++i) {
            if (value[i] != '\\' || i + 1 >= value.size()) {
                decoded.push_back(value[i]);
                continue;
            }

            const char escaped = value[++i];
            switch (escaped) {
            case 'n': decoded.push_back('\n'); break;
            case 'r': decoded.push_back('\r'); break;
            case 't': decoded.push_back('\t'); break;
            case '"': decoded.push_back('"'); break;
            case '\\': decoded.push_back('\\'); break;
            case '/': decoded.push_back('/'); break;
            default: decoded.push_back(escaped); break;
            }
        }

        return decoded;
    }

    std::string ExtractJsonString(const std::string& json, const char* key, std::size_t start = 0) {
        const std::string pattern = std::string("\"") + key + "\"";
        const std::size_t keyPosition = json.find(pattern, start);
        if (keyPosition == std::string::npos) {
            return {};
        }

        const std::size_t colon = json.find(':', keyPosition + pattern.size());
        if (colon == std::string::npos) {
            return {};
        }

        const std::size_t valueStart = json.find('"', colon + 1);
        if (valueStart == std::string::npos) {
            return {};
        }

        std::size_t valueEnd = valueStart + 1;
        bool escaped = false;
        while (valueEnd < json.size()) {
            const char current = json[valueEnd];
            if (current == '"' && !escaped) {
                break;
            }
            escaped = current == '\\' && !escaped;
            if (current != '\\') {
                escaped = false;
            }
            ++valueEnd;
        }

        if (valueEnd >= json.size()) {
            return {};
        }

        return DecodeJsonString(json.substr(valueStart + 1, valueEnd - valueStart - 1));
    }

    // GTAMODX: data.version
    std::string ExtractGtamodxVersion(const std::string& json) {
        const std::size_t dataPos = json.find("\"data\"");
        if (dataPos == std::string::npos) {
            return {};
        }
        const std::size_t objectStart = json.find('{', dataPos);
        if (objectStart == std::string::npos) {
            return {};
        }
        return ExtractJsonString(json, "version", objectStart);
    }

    bool LoadCache(std::string& latestVersion, std::string& releaseUrl, UpdateChecker::UpdateSource& source) {
        std::lock_guard<std::mutex> fileLock(fileMutex);
        AppConfig::UpdateCache cache;
        if (!AppConfig::LoadUpdateCache(cache)) {
            DebugUpdate(std::string("缓存不存在：") + AppConfig::GetConfigPath());
            return false;
        }

        const std::time_t cachedAt = static_cast<std::time_t>(cache.timestamp);
        const std::time_t now = std::time(nullptr);
        if (cachedAt <= 0 || now <= 0 || now - cachedAt > CacheTtlSeconds || cache.tagName.empty()) {
            DebugUpdate(std::string("缓存无效或过期：") + AppConfig::GetConfigPath());
            return false;
        }

        latestVersion = cache.tagName;
        releaseUrl = cache.htmlUrl;
        source = SourceFromName(cache.source);
        if (source == UpdateChecker::UpdateSource::Unknown) {
            source = UpdateChecker::UpdateSource::GitHub;
        }
        DebugUpdate(std::string("缓存命中：") + latestVersion + " @ " + SourceNameOf(source));
        return true;
    }

    void SaveCache(const std::string& latestVersion, const std::string& releaseUrl, UpdateChecker::UpdateSource source) {
        std::lock_guard<std::mutex> fileLock(fileMutex);
        AppConfig::UpdateCache cache;
        cache.timestamp = static_cast<long long>(std::time(nullptr));
        cache.tagName = latestVersion;
        cache.htmlUrl = releaseUrl;
        cache.source = SourceNameOf(source);
        AppConfig::SaveUpdateCache(cache);
    }

    bool DownloadText(const char* url, std::string& output, const char* label) {
        if (!XBase::Platform::DownloadText(url, output)) {
            Log::Warn(std::string("更新检查失败：无法请求 ") + label);
            return false;
        }
        return true;
    }

    bool TryGtamodx(std::string& latestVersion, std::string& releaseUrl) {
        std::string response;
        if (!DownloadText(GtamodxApiUrl, response, "GTAMODX API")) {
            return false;
        }

        latestVersion = ExtractGtamodxVersion(response);
        if (latestVersion.empty()) {
            Log::Warn("更新检查失败：GTAMODX 响应缺少 data.version");
            return false;
        }

        releaseUrl = GtamodxPageUrl;
        if (!ModIdentity::Url.empty()) {
            releaseUrl = ModIdentity::Url;
        }
        return true;
    }

    bool TryGithub(std::string& latestVersion, std::string& releaseUrl) {
        std::string response;
        if (!DownloadText(GithubApiUrl, response, "GitHub Releases API")) {
            return false;
        }

        latestVersion = ExtractJsonString(response, "tag_name");
        releaseUrl = ExtractJsonString(response, "html_url");
        if (latestVersion.empty()) {
            Log::Warn("更新检查失败：GitHub Releases API 响应缺少 tag_name");
            return false;
        }

        if (releaseUrl.empty()) {
            releaseUrl = GithubReleasesUrl;
        }
        return true;
    }

    void CheckLatestRelease(std::string currentVersion, bool useCache) {
        checking = true;
        DebugUpdate(std::string("开始双源检查，本地=") + currentVersion + (useCache ? "，允许缓存" : "，强制刷新"));

        std::string latestVersion;
        std::string releaseUrl;
        UpdateChecker::UpdateSource source = UpdateChecker::UpdateSource::Unknown;

        if (useCache && LoadCache(latestVersion, releaseUrl, source)) {
            ApplyVersionInfo(currentVersion, latestVersion, releaseUrl, source);
            Log::Info(std::string("使用缓存的云端版本：") + latestVersion + "（源：" + SourceNameOf(source) + "）");
            checking = false;
            return;
        }

        // 第一步优先取 GTAMODX 数据里的版本字段
        if (TryGtamodx(latestVersion, releaseUrl)) {
            source = UpdateChecker::UpdateSource::GTAMODX;
            SaveCache(latestVersion, releaseUrl, source);
            ApplyVersionInfo(currentVersion, latestVersion, releaseUrl, source);
            Log::Info(std::string("更新检查完成 [GTAMODX]：本地 ") + currentVersion + "，云端 " + latestVersion);
            checking = false;
            return;
        }

        // 第二步回退到 GitHub 的标签名
        if (TryGithub(latestVersion, releaseUrl)) {
            source = UpdateChecker::UpdateSource::GitHub;
            SaveCache(latestVersion, releaseUrl, source);
            ApplyVersionInfo(currentVersion, latestVersion, releaseUrl, source);
            Log::Info(std::string("更新检查完成 [GitHub]：本地 ") + currentVersion + "，云端 " + latestVersion);
            checking = false;
            return;
        }

        Log::Warn("更新检查失败：GTAMODX 与 GitHub 均不可用");
        checking = false;
    }

    void WorkerLoop() {
        std::unique_lock<std::mutex> lock(workerMutex);
        while (!workerStop) {
            workerCv.wait(lock, [] {
                return workerStop || workerWake;
            });
            if (workerStop) break;
            workerWake = false;
            workerBusy = true;
            const std::string version = pendingVersion;
            const bool useCache = pendingUseCache;
            lock.unlock();

            CheckLatestRelease(version, useCache);

            lock.lock();
            workerBusy = false;
            workerCv.notify_all();
        }
    }

    bool RequestCheck(const std::string& version, bool useCache) {
        std::lock_guard<std::mutex> lock(workerMutex);
        if (workerStop || !worker.joinable()) return false;
        if (workerBusy || workerWake) return false;
        pendingVersion = version;
        pendingUseCache = useCache;
        workerWake = true;
        workerCv.notify_all();
        return true;
    }
}

namespace UpdateChecker {
    const char* SourceDisplayName(UpdateSource source) {
        return SourceNameOf(source);
    }

    void Start(const char* currentVersion) {
        if (!currentVersion || started.exchange(true) || worker.joinable()) {
            return;
        }

        {
            std::lock_guard<std::mutex> lock(updateMutex);
            LoadPromptPolicy();
            configuredCurrentVersion = currentVersion;
        }
        ApplyVersionInfo(currentVersion, "", "", UpdateSource::Unknown);

        {
            std::lock_guard<std::mutex> lock(workerMutex);
            workerStop = false;
            worker = std::thread(WorkerLoop);
        }
        RequestCheck(currentVersion, true);
    }

    void Refresh() {
        if (checking) {
            DebugUpdate("刷新被跳过：当前已有检查任务");
            return;
        }

        std::string currentVersion;
        {
            std::lock_guard<std::mutex> lock(updateMutex);
            currentVersion = configuredCurrentVersion;
        }
        if (currentVersion.empty()) {
            DebugUpdate("刷新被跳过：更新检查尚未初始化");
            return;
        }

        Prompt();
        RequestCheck(currentVersion, false);
    }

    void Shutdown() {
        {
            std::lock_guard<std::mutex> lock(workerMutex);
            workerStop = true;
            workerWake = false;
            workerCv.notify_all();
        }
        if (worker.joinable()) worker.join();
        checking = false;
        started = false;
    }

    bool IsChecking() {
        return checking;
    }

    bool HasUpdate() {
        if (dismissed) {
            return false;
        }

        if (debugUpdateDialog) {
            std::lock_guard<std::mutex> lock(updateMutex);
            return updateInfo.available;
        }

        if (checking) {
            return false;
        }

        std::lock_guard<std::mutex> lock(updateMutex);
        return updateInfo.available;
    }

    UpdateInfo GetUpdateInfo() {
        std::lock_guard<std::mutex> lock(updateMutex);
        return updateInfo;
    }

    void Prompt() {
        forcePrompt = true;
        dismissed = false;
    }

    bool ShouldPrompt() {
        if (debugUpdateDialog) {
            return true;
        }
        if (checking || dismissed) {
            return false;
        }

        std::lock_guard<std::mutex> lock(updateMutex);
        if (!updateInfo.available) {
            return false;
        }
        if (forcePrompt) {
            return true;
        }
        if (promptPolicy.remindersDisabled) {
            return false;
        }
        if (!promptPolicy.skippedVersion.empty() && promptPolicy.skippedVersion == updateInfo.latestVersion) {
            return false;
        }
        const std::time_t now = std::time(nullptr);
        if (promptPolicy.remindAfter > 0 && now > 0 && now < promptPolicy.remindAfter) {
            return false;
        }
        return true;
    }

    PromptPolicy GetPromptPolicy() {
        std::lock_guard<std::mutex> lock(updateMutex);
        return promptPolicy;
    }

    void SnoozeHours(int hours) {
        if (hours <= 0) {
            return;
        }
        {
            std::lock_guard<std::mutex> lock(updateMutex);
            const std::time_t now = std::time(nullptr);
            promptPolicy.remindAfter = static_cast<long long>(now) + static_cast<long long>(hours) * 3600;
            SavePromptPolicy();
        }
        forcePrompt = false;
        dismissed = true;
        DebugUpdate("已设置稍后提醒：" + std::to_string(hours) + " 小时");
    }

    void SkipCurrentVersion() {
        {
            std::lock_guard<std::mutex> lock(updateMutex);
            promptPolicy.skippedVersion = updateInfo.latestVersion;
            SavePromptPolicy();
        }
        forcePrompt = false;
        dismissed = true;
        DebugUpdate("已跳过版本：" + updateInfo.latestVersion);
    }

    void DisableReminders() {
        {
            std::lock_guard<std::mutex> lock(updateMutex);
            promptPolicy.remindersDisabled = true;
            SavePromptPolicy();
        }
        forcePrompt = false;
        dismissed = true;
        DebugUpdate("已关闭自动更新提醒");
    }

    void RestoreReminders() {
        {
            std::lock_guard<std::mutex> lock(updateMutex);
            promptPolicy = PromptPolicy{};
            SavePromptPolicy();
        }
        forcePrompt = false;
        dismissed = false;
        DebugUpdate("已恢复自动更新提醒");
    }

    void ForceDebugUpdate() {
        std::string currentVersion;
        {
            std::lock_guard<std::mutex> lock(updateMutex);
            currentVersion = configuredCurrentVersion;
        }
        ApplyVersionInfo(
            currentVersion.empty() ? "v0.0.0" : currentVersion,
            "v999.999.999-debug",
            GithubReleasesUrl,
            UpdateSource::GitHub
        );
        debugUpdateDialog = true;
        dismissed = false;
        DebugUpdate("已注入调试更新状态，用于测试更新弹窗");
    }

    void Dismiss() {
        debugUpdateDialog = false;
        dismissed = true;
    }
}
