#include "core/Config.hpp"
#include "core/Ipc.hpp"
#include "data/Text.hpp"

#include <cstdio>
#include <cstring>
#include <string>

namespace {

int g_checks = 0;
int g_failures = 0;

void Check(bool condition, const char* name) {
    ++g_checks;
    if (!condition) {
        ++g_failures;
        std::printf("[FAIL] %s\n", name);
    }
}

void TestText() {
    const int count = static_cast<int>(xmv::Text::Count);
    for (int index = 0; index < count; ++index) {
        const auto key = static_cast<xmv::Text>(index);
        const char* zh = xmv::T(key, xmv::Language::Chinese);
        const char* en = xmv::T(key, xmv::Language::English);
        Check(zh && std::strcmp(zh, "!missing!") != 0, "Chinese translation exists");
        Check(en && std::strcmp(en, "!missing!") != 0, "English translation exists");
    }
    Check(xmv::ParseLanguage("en") == xmv::Language::English, "parse en");
    Check(xmv::ParseLanguage("zh") == xmv::Language::Chinese, "parse zh");
    Check(std::strcmp(xmv::LanguageCode(xmv::Language::English), "en") == 0, "language code");
    Check(xmv::W(xmv::Text::AppTitle, xmv::Language::Chinese)[0] != L'\0', "wide translation");
}

void TestIpc() {
    const std::wstring name = xmv::ipc::Name(42, L".state");
    Check(name == L"Local\\XMenuVI.v1.42.state", "ipc name");
    Check(sizeof(xmv::ipc::Session) < 1024, "ipc session is compact");
}

void TestConfig() {
    const std::string path = xmv::ConfigPath();
    std::remove(path.c_str());
    const xmv::Config defaults = xmv::Load();
    Check(defaults.language == "zh", "default language");
    Check(defaults.width >= 640 && defaults.height >= 480, "default window size");

    xmv::Config config;
    config.language = "en";
    config.theme = 1;
    config.hotkey = "F7";
    config.width = 4096;
    config.height = 32;
    config.playerGod = true;
    config.vehicleGod = true;
    config.wantedLevel = 99;
    config.allowUnknownProfile = true;
    config.stackTrace = false;
    config.lastPage = "native";
    Check(xmv::Save(config), "config saves");

    const xmv::Config loaded = xmv::Load();
    Check(loaded.language == "en", "config language roundtrip");
    Check(loaded.theme == 1, "config theme roundtrip");
    Check(loaded.hotkey == "F7", "config hotkey roundtrip");
    Check(loaded.width == 1920, "config width clamps");
    Check(loaded.height == 480, "config height clamps");
    Check(loaded.playerGod && loaded.vehicleGod, "config toggles roundtrip");
    Check(loaded.wantedLevel == 10, "config wanted clamps");
    Check(loaded.allowUnknownProfile, "config unknown profile roundtrip");
    Check(!loaded.stackTrace, "config stack trace roundtrip");
    Check(loaded.lastPage == "native", "config page roundtrip");
    std::remove(path.c_str());
}

} // namespace

int main() {
    TestText();
    TestIpc();
    TestConfig();
    std::printf("XMenuVI tests: %d checks, %d failures\n", g_checks, g_failures);
    return g_failures == 0 ? 0 : 1;
}
