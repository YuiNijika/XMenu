import assert from "node:assert/strict";
import { readdirSync, readFileSync, statSync } from "node:fs";
import { dirname, join } from "node:path";
import test from "node:test";
import { fileURLToPath } from "node:url";

const testDirectory = dirname(fileURLToPath(import.meta.url));
const repoRoot = join(testDirectory, "..");

function read(relativePath) {
    return readFileSync(join(repoRoot, relativePath), "utf8");
}

test("InitXMenu chains XMenu callbacks into the shared runtime host", () => {
    const main = read("src/main.cpp");
    const header = read("src/plugins/XMenuPluginHost.h");
    const host = read("src/plugins/XMenuPluginHost.cpp");

    assert.match(main, /XMenuPluginHost::Install\(&OnGameInit, &OnProcess\)/);
    assert.match(header, /bool Install\(\s*void \(\*onGameInit\)\(void\*\),\s*void \(\*onProcess\)\(void\*\),\s*void\* userData = nullptr\);/s);
    assert.ok(host.includes("if (!onGameInit || !onProcess)"));
    assert.ok(host.includes("g_modGameInit = onGameInit;"));
    assert.ok(host.includes("g_modProcess = onProcess;"));
    assert.ok(host.includes("if (g_modGameInit) g_modGameInit(g_modUserData);"));
    assert.ok(host.includes("if (g_modProcess) g_modProcess(g_modUserData);"));
});

test("host bridge flushes queued messages and locks input while the panel is visible", () => {
    const host = read("src/plugins/XMenuPluginHost.cpp");

    assert.ok(host.includes("XBase::Host::FlushPendingMessage();"));
    assert.ok(host.includes("XBase::Hooks::SetBackgroundInputActive(visible);"));
    assert.ok(host.includes("XBase::Hooks::SetBackgroundInputActive(false);"));
    assert.match(host, /if \(g_runtime && g_runtime->panelIsVisible\)/);
});

test("background rendering stays enabled for plugins and the shared panel", () => {
    const host = read("src/plugins/XMenuPluginHost.cpp");
    const menu = read("src/ui/Menu.cpp");

    assert.match(host, /return g_pluginsWantRender \|\| g_panelVisible;/);
    assert.match(
        menu,
        /XBase::Hooks::SetBackgroundRenderActive\([\s\S]*XMenuPluginHost::WantsBackgroundRender\(\)\);/,
    );
});

test("plugin overlays render inside XMenu's single draw callback", () => {
    const main = read("src/main.cpp");
    const callback = main.match(/RegisterDrawCallback\(\[\]\(\) \{([\s\S]*?)\}\);/);
    assert.ok(callback, "draw callback was not found");
    const menuDraw = callback[1].indexOf("Menu::Draw();");
    const renderPlugins = callback[1].indexOf("XMenuPluginHost::RenderPlugins();");
    assert.ok(menuDraw >= 0, "Menu::Draw is missing from the draw callback");
    assert.ok(renderPlugins > menuDraw, "plugin overlays must render after the menu");
});

test("host polls plugin activity on a fixed interval", () => {
    const host = read("src/plugins/XMenuPluginHost.cpp");

    assert.ok(host.includes("g_pluginsPollAt >= 500"));
    assert.ok(host.includes("g_pluginsWantRender = AnyPluginActive();"));
    assert.ok(host.includes("pluginsListJson"));
    assert.ok(host.includes('plugins[i]["active"].AsBool(false)'));
});

test("菜单每帧重新下发任务计时器冻结状态", () => {
    const menu = read("src/ui/Menu.cpp");
    assert.ok(menu.includes("Controllers::Scene::ProcessHost();"));

    const scene = read("src/controllers/Scene.cpp");
    assert.ok(scene.includes("XBase::Scene::SetMissionTimerFrozen(MenuState::SceneMissionTimerFrozen)"));
    assert.ok(scene.includes("XBase::FeatureCapability::SceneMissionTimer"));
});

test("任务页提供冻结计时器、中止与强制通过入口", () => {
    const page = read("src/ui/pages/Scene.cpp");
    assert.ok(page.includes('T("scene.freezeMissionTimer")'));
    assert.ok(page.includes('T("scene.abortMission")'));
    assert.ok(page.includes('T("scene.passMission")'));
    assert.ok(page.includes("Controllers::Scene::AbortMission()"));
    assert.ok(page.includes("Controllers::Scene::PassMission()"));

    const schema = read("src/data/ui-schema.json");
    assert.ok(schema.includes('"missionControl"'));
    assert.ok(schema.includes('"scene.freezeMissionTimer"'));
    assert.ok(schema.includes('"SceneMissionTimerFrozen"'));
});

test("界面动作分发表接入任务中止与强制通过", () => {
    const uiSchema = read("src/ui/UiSchema.cpp");
    assert.ok(uiSchema.includes('id == "scene.abortMission"'));
    assert.ok(uiSchema.includes('id == "scene.passMission"'));
    assert.ok(uiSchema.includes('{"SceneMissionTimerFrozen", &MenuState::SceneMissionTimerFrozen}'));
    assert.ok(uiSchema.includes('{"SceneMissionTimer", XBase::FeatureCapability::SceneMissionTimer}'));
});

test("四种语言的场景文案都包含任务计时与任务编辑项", () => {
    const keys = ["scene.freezeMissionTimer", "scene.abortMission", "scene.passMission"];
    for (const language of ["zh", "en", "jp", "ru"]) {
        const scene = read(`src/data/i18n/${language}/scene.json`);
        for (const key of keys) {
            assert.ok(scene.includes(`"${key}"`), `${language} 缺少 ${key}`);
        }
    }
    const zh = read("src/data/i18n/zh/scene.json");
    assert.match(zh, /"scene.freezeMissionTimer":\s*"[^"]*[\u4e00-\u9fff]/);
    assert.match(zh, /"scene.abortMission":\s*"[^"]*[\u4e00-\u9fff]/);
    assert.match(zh, /"scene.passMission":\s*"[^"]*[\u4e00-\u9fff]/);
});

test("XMenu 不依赖 CLEO 的脚本私有布局与入口", () => {
    const stack = [join(repoRoot, "src")];
    const forbidden = ["0x439500", "0x4386C0", "0x4382E0", "0x438460", "0x438809", "0x43882A"];
    while (stack.length > 0) {
        const directory = stack.pop();
        for (const entry of readdirSync(directory)) {
            const path = join(directory, entry);
            if (statSync(path).isDirectory()) {
                stack.push(path);
                continue;
            }
            if (!/\.(cpp|h)$/i.test(entry)) continue;
            const source = readFileSync(path, "utf8");
            assert.ok(!/\bCScript\b/.test(source), `${path} 不应引用 CLEO 的 CScript`);
            assert.ok(!source.includes("pActiveScriptsList"), `${path} 不应写 CLEO 的脚本列表`);
            for (const address of forbidden) {
                assert.ok(!source.includes(address), `${path} 不应修改 CLEO 脚本入口 ${address}`);
            }
        }
    }
});

test("宿主接管分发后仍启用 WebView 域", () => {
    const bridge = read("src/integration/XBaseBridge.h");
    const init = bridge.match(/inline constexpr XBase::Core::DomainMask GameplayDomains =([\s\S]*?);/);
    assert.ok(init, "GameplayDomains 定义缺失");
    assert.ok(!init[1].includes("Domain::WebView"), "WebView 域不能被排除，否则浏览器不会创建");
    assert.ok(init[1].includes("Domain::Overlay"), "Overlay 仍应由宿主自己绘制");
});
