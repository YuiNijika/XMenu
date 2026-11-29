#include "core/Config.hpp"
#include "core/Ipc.hpp"
#include "core/UpdateChecker.hpp"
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
    config.healthValue = 9999;
    config.infiniteAmmo = true;
    config.weaponIndex = 3;
    config.weaponQuantity = 99999;
    config.weaponAmmo = 999999;
    config.vehiclePresetIndex = 2;
    config.vehicleRecipe = -42;
    config.vehicleExtra = 99;
    config.vehicleExtraEnabled = false;
    config.vehicleDirt = 4.0f;
    config.clockHour = 42;
    config.clockMinute = 90;
    config.clockSecond = 90;
    config.clockPaused = true;
    config.wantedFrozen = true;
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
    Check(loaded.wantedLevel == 6, "config wanted clamps to six");
    Check(loaded.healthValue == 1000, "config health clamps");
    Check(loaded.infiniteAmmo, "config infinite ammo roundtrip");
    Check(loaded.weaponIndex == 3, "config weapon index roundtrip");
    Check(loaded.weaponQuantity == 1000, "config weapon quantity clamps");
    Check(loaded.weaponAmmo == 100000, "config ammo clamps");
    Check(loaded.vehiclePresetIndex == 2, "config vehicle preset roundtrip");
    Check(loaded.vehicleRecipe == -42, "config vehicle recipe roundtrip");
    Check(loaded.vehicleExtra == 31, "config vehicle extra clamps");
    Check(!loaded.vehicleExtraEnabled, "config vehicle extra state roundtrip");
    Check(loaded.vehicleDirt == 1.0f, "config vehicle dirt clamps");
    Check(loaded.clockHour == 23, "config clock hour clamps");
    Check(loaded.clockMinute == 59, "config clock minute clamps");
    Check(loaded.clockSecond == 59, "config clock second clamps");
    Check(loaded.clockPaused, "config clock pause roundtrip");
    Check(loaded.wantedFrozen, "config wanted freeze roundtrip");
    Check(loaded.allowUnknownProfile, "config unknown profile roundtrip");
    Check(!loaded.stackTrace, "config stack trace roundtrip");
    Check(loaded.lastPage == "native", "config page roundtrip");
    std::remove(path.c_str());
}

void TestUpdateChecker() {
    Check(xmv::UpdateChecker::CompareVersions("v0.1.0-vi", "v0.1.1") < 0,
        "newer patch version wins");
    Check(xmv::UpdateChecker::CompareVersions("v0.2.0", "v0.1.9") > 0,
        "newer minor version wins");
    Check(xmv::UpdateChecker::CompareVersions("v0.1.0", "v0.1.0") == 0,
        "equal versions match");
    Check(xmv::UpdateChecker::CompareVersions("v0.1.0-vi", "v0.1.0") < 0,
        "pre-release sorts before release");
    Check(xmv::UpdateChecker::CompareVersions("v0.1.1-vi", "v0.1.0") > 0,
        "pre-release still compares numeric version");
}

} // namespace

int main() {
    TestText();
    TestIpc();
    TestConfig();
    TestUpdateChecker();
    std::printf("XMenuVI tests: %d checks, %d failures\n", g_checks, g_failures);
    return g_failures == 0 ? 0 : 1;
}
