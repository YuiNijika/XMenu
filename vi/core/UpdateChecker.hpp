#pragma once

#include <string>

namespace xmv::UpdateChecker {

struct Info {
    bool checking = false;
    bool available = false;
    bool prompt = false;
    std::string currentVersion;
    std::string latestVersion;
    std::string releaseUrl;
    std::string source;
    std::string status = "unknown";
};

void Start(const char* currentVersion);
void Shutdown();
void Refresh();
Info Get();

bool SkipCurrentVersion();
bool SnoozeHours(int hours);

// 返回 -1、0、1，分别表示左侧更旧、相同、更新。
int CompareVersions(const std::string& left, const std::string& right);

} // namespace xmv::UpdateChecker
