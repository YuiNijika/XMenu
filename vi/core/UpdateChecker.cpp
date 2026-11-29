#include "core/UpdateChecker.hpp"

#include <XBase/Json.h>
#include <XBase/Log.h>
#include <XBase/Platform.h>

#include <algorithm>
#include <atomic>
#include <cctype>
#include <condition_variable>
#include <cstdlib>
#include <ctime>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace xmv::UpdateChecker {
namespace {

constexpr std::time_t kCacheTtlSeconds = 24 * 60 * 60;
constexpr const char* kGtamodxApiUrl =
    "https://api.miomoe.cn/modx/mod/xmenu";
constexpr const char* kGithubApiUrl =
    "https://api.github.com/repos/YuiNijika/XMenu/releases/latest";
constexpr const char* kGithubReleasesUrl =
    "https://github.com/YuiNijika/XMenu/releases";
constexpr const char* kGtamodxPageUrl = "https://gtamodx.com/mods/xmenu";

struct Cache {
    long long timestamp = 0;
    std::string latestVersion;
    std::string releaseUrl;
    std::string source;
};

struct Prompt {
    long long remindAfter = 0;
    std::string skippedVersion;
};

std::mutex g_mutex;
std::mutex g_workerMutex;
std::condition_variable g_workerCv;
std::thread g_worker;
bool g_workerStop = false;
bool g_workerWake = false;
bool g_workerBusy = false;
bool g_pendingUseCache = false;
std::string g_pendingVersion;

std::atomic<bool> g_checking{false};
std::atomic<bool> g_started{false};

Info g_info;
Cache g_cache;
Prompt g_prompt;

std::string StatePath() {
    return XBase::Platform::ModDirectory("XMenu") + "vi.update.json";
}

std::string Trim(const std::string& value) {
    std::size_t begin = 0;
    while (begin < value.size() &&
        std::isspace(static_cast<unsigned char>(value[begin]))) {
        ++begin;
    }
    std::size_t end = value.size();
    while (end > begin &&
        std::isspace(static_cast<unsigned char>(value[end - 1]))) {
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
    return dash == std::string::npos
        ? normalized : normalized.substr(0, dash);
}

std::string PreRelease(const std::string& version) {
    const std::string normalized = NormalizeVersion(version);
    const std::size_t dash = normalized.find('-');
    return dash == std::string::npos
        ? std::string() : normalized.substr(dash + 1);
}

std::vector<int> VersionNumbers(const std::string& version) {
    std::vector<int> numbers;
    std::string current;
    for (const char ch : MainVersion(version)) {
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

std::string StatusName(const std::string& current,
    const std::string& latest) {
    if (current.empty() || latest.empty()) return "unknown";
    const int comparison = CompareVersions(current, latest);
    if (comparison < 0) return "remoteNewer";
    if (comparison > 0) return "localNewer";
    return "equal";
}

void LoadStateLocked() {
    const std::string path = StatePath();
    if (!XBase::Platform::FileExists(path)) return;
    const XBase::Json::Value root = XBase::Json::Value::Load(path);
    if (!root.IsObject()) return;

    const XBase::Json::Value& cache = root["cache"];
    g_cache.timestamp = static_cast<long long>(
        cache["timestamp"].AsNumber(0.0));
    g_cache.latestVersion = cache["latestVersion"].AsString();
    g_cache.releaseUrl = cache["releaseUrl"].AsString();
    g_cache.source = cache["source"].AsString();

    const XBase::Json::Value& prompt = root["prompt"];
    g_prompt.remindAfter = static_cast<long long>(
        prompt["remindAfter"].AsNumber(0.0));
    g_prompt.skippedVersion = prompt["skippedVersion"].AsString();
}

void SaveStateLocked() {
    XBase::Json::Value cache;
    cache.Set("timestamp", static_cast<double>(g_cache.timestamp));
    cache.Set("latestVersion", g_cache.latestVersion);
    cache.Set("releaseUrl", g_cache.releaseUrl);
    cache.Set("source", g_cache.source);

    XBase::Json::Value prompt;
    prompt.Set("remindAfter", static_cast<double>(g_prompt.remindAfter));
    prompt.Set("skippedVersion", g_prompt.skippedVersion);

    XBase::Json::Value root;
    root.Set("cache", cache);
    root.Set("prompt", prompt);

    XBase::Platform::EnsureDirectory(
        XBase::Platform::ModDirectory("XMenu"));
    if (!XBase::Json::Value::Save(root, StatePath())) {
        XBase::Log::Warn("VI: 更新检查状态保存失败");
    }
}

void ApplyVersionLocked(const std::string& current,
    const std::string& latest, const std::string& releaseUrl,
    const std::string& source) {
    g_info.currentVersion = current;
    g_info.latestVersion = latest;
    g_info.releaseUrl = releaseUrl;
    g_info.source = source;
    g_info.status = StatusName(current, latest);
    g_info.available = g_info.status == "remoteNewer";
}

bool LoadFreshCacheLocked() {
    if (g_cache.timestamp <= 0 || g_cache.latestVersion.empty()) return false;
    const std::time_t cachedAt =
        static_cast<std::time_t>(g_cache.timestamp);
    const std::time_t now = std::time(nullptr);
    if (now <= 0 || cachedAt <= 0 || now - cachedAt > kCacheTtlSeconds) {
        return false;
    }
    ApplyVersionLocked(g_info.currentVersion, g_cache.latestVersion,
        g_cache.releaseUrl, g_cache.source.empty() ? "GitHub" : g_cache.source);
    return true;
}

std::string ExtractGtamodxVersion(const XBase::Json::Value& root) {
    const XBase::Json::Value& data = root["data"];
    if (!data.IsObject()) return {};
    return data["version"].AsString();
}

void CheckLatest(const std::string& current, bool useCache) {
    g_checking.store(true, std::memory_order_release);

    if (useCache) {
        std::lock_guard lock(g_mutex);
        if (LoadFreshCacheLocked()) {
            XBase::Log::Info("VI: 使用缓存的云端版本 "
                + g_info.latestVersion + "（" + g_info.source + "）");
            g_checking.store(false, std::memory_order_release);
            return;
        }
    }

    std::string latest;
    std::string releaseUrl;
    std::string source;
    std::string response;

    if (XBase::Platform::DownloadText(kGtamodxApiUrl, response)) {
        const XBase::Json::Value root = XBase::Json::Value::Parse(response);
        latest = ExtractGtamodxVersion(root);
        if (!latest.empty()) {
            source = "GTAMODX";
            releaseUrl = kGtamodxPageUrl;
        }
    }

    if (latest.empty()) {
        response.clear();
        if (XBase::Platform::DownloadText(kGithubApiUrl, response)) {
            const XBase::Json::Value root = XBase::Json::Value::Parse(response);
            latest = root["tag_name"].AsString();
            releaseUrl = root["html_url"].AsString();
            if (!latest.empty()) {
                source = "GitHub";
                if (releaseUrl.empty()) {
                    releaseUrl = kGithubReleasesUrl;
                }
            }
        }
    }

    {
        std::lock_guard lock(g_mutex);
        if (!latest.empty()) {
            g_cache.timestamp = static_cast<long long>(std::time(nullptr));
            g_cache.latestVersion = latest;
            g_cache.releaseUrl = releaseUrl;
            g_cache.source = source;
            ApplyVersionLocked(current, latest, releaseUrl, source);
            SaveStateLocked();
            XBase::Log::Info("VI: 更新检查完成 [" + source + "] 本地 "
                + current + "，云端 " + latest);
        } else {
            XBase::Log::Warn("VI: 更新检查失败，GTAMODX 与 GitHub 均不可用");
        }
    }

    g_checking.store(false, std::memory_order_release);
}

void WorkerLoop() {
    std::unique_lock lock(g_workerMutex);
    while (!g_workerStop) {
        g_workerCv.wait(lock, [] {
            return g_workerStop || g_workerWake;
        });
        if (g_workerStop) break;
        g_workerWake = false;
        g_workerBusy = true;
        const std::string version = g_pendingVersion;
        const bool useCache = g_pendingUseCache;
        lock.unlock();

        CheckLatest(version, useCache);

        lock.lock();
        g_workerBusy = false;
        g_workerCv.notify_all();
    }
}

bool RequestCheck(const std::string& version, bool useCache) {
    std::lock_guard lock(g_workerMutex);
    if (g_workerStop || !g_worker.joinable()) return false;
    if (g_workerBusy || g_workerWake) return false;
    g_pendingVersion = version;
    g_pendingUseCache = useCache;
    g_workerWake = true;
    g_checking.store(true, std::memory_order_release);
    g_workerCv.notify_all();
    return true;
}

} // namespace

int CompareVersions(const std::string& left, const std::string& right) {
    const std::vector<int> leftNumbers = VersionNumbers(left);
    const std::vector<int> rightNumbers = VersionNumbers(right);
    const std::size_t count = (std::max)(leftNumbers.size(),
        rightNumbers.size());
    for (std::size_t index = 0; index < count; ++index) {
        const int leftNumber =
            index < leftNumbers.size() ? leftNumbers[index] : 0;
        const int rightNumber =
            index < rightNumbers.size() ? rightNumbers[index] : 0;
        if (leftNumber != rightNumber) {
            return leftNumber > rightNumber ? 1 : -1;
        }
    }

    const std::string leftPre = PreRelease(left);
    const std::string rightPre = PreRelease(right);
    if (leftPre.empty() && rightPre.empty()) return 0;
    if (leftPre.empty()) return 1;
    if (rightPre.empty()) return -1;
    if (leftPre == rightPre) return 0;
    return leftPre > rightPre ? 1 : -1;
}

void Start(const char* currentVersion) {
    if (!currentVersion || !currentVersion[0]) return;
    if (g_started.exchange(true, std::memory_order_acq_rel)) return;

    {
        std::lock_guard lock(g_mutex);
        g_info = {};
        g_cache = {};
        g_prompt = {};
        g_info.currentVersion = currentVersion;
        LoadStateLocked();
        LoadFreshCacheLocked();
    }

    {
        std::lock_guard lock(g_workerMutex);
        g_workerStop = false;
        g_workerBusy = false;
        g_workerWake = false;
        g_worker = std::thread(WorkerLoop);
    }
    RequestCheck(currentVersion, true);
}

void Shutdown() {
    {
        std::lock_guard lock(g_workerMutex);
        g_workerStop = true;
        g_workerWake = false;
        g_workerCv.notify_all();
    }
    if (g_worker.joinable()) g_worker.join();
    g_checking.store(false, std::memory_order_release);
    g_started.store(false, std::memory_order_release);
}

void Refresh() {
    std::string current;
    {
        std::lock_guard lock(g_mutex);
        current = g_info.currentVersion;
    }
    if (!current.empty()) RequestCheck(current, false);
}

Info Get() {
    std::lock_guard lock(g_mutex);
    Info copy = g_info;
    copy.checking = g_checking.load(std::memory_order_acquire);
    const bool skipped = !g_prompt.skippedVersion.empty()
        && g_prompt.skippedVersion == copy.latestVersion;
    const std::time_t now = std::time(nullptr);
    const bool snoozed = g_prompt.remindAfter > 0 && now > 0
        && now < static_cast<std::time_t>(g_prompt.remindAfter);
    copy.prompt = copy.available && !copy.checking && !skipped && !snoozed;
    return copy;
}

bool SkipCurrentVersion() {
    std::lock_guard lock(g_mutex);
    if (g_info.latestVersion.empty()) return false;
    g_prompt.skippedVersion = g_info.latestVersion;
    SaveStateLocked();
    return true;
}

bool SnoozeHours(int hours) {
    hours = std::clamp(hours, 1, 24 * 30);
    std::lock_guard lock(g_mutex);
    const std::time_t now = std::time(nullptr);
    if (now <= 0) return false;
    g_prompt.remindAfter =
        static_cast<long long>(now) + static_cast<long long>(hours) * 3600;
    SaveStateLocked();
    return true;
}

} // namespace xmv::UpdateChecker
