#pragma once

// 共享运行时与 mod 侧共用这份契约。
// 双方都只把它当作纯数据结构使用，不需要导入导出宏，
// mod 侧按名字取函数地址拿到函数表，共享库以 C 链接方式暴露唯一的入口函数

#include <cstddef>
#include <cstdint>

#define XBASE_ABI_VERSION 6u
#define XBASE_GET_RUNTIME_NAME "xbaseGetRuntime"

// 面板段的起点。共享库可能比 mod 的头文件旧，调用方拿这个偏移判断表里有没有这一段，
// 判断比直接读函数指针安全，缺字段时读出来的是别人的函数
#define XBASE_ABI_PANEL_OFFSET offsetof(XBaseRuntime, panelMount)
// 宿主服务 / 插件段起点。宿主用该偏移定位 setHostServices 段。
#define XBASE_ABI_PLUGINS_OFFSET offsetof(XBaseRuntime, setHostServices)
// v1 基础段的最小 size。新头文件编译的 mod 接旧运行时时，达到该 size 且 abiVersion >= 1 即可安全调用 v1 字段，
// 更高版本字段（panel / plugins / logWithPath 等）继续用 table->size 或对应 OFFSET 判断是否存在。
#define XBASE_ABI_V1_SIZE (offsetof(XBaseRuntime, drawText) + sizeof(void*))

// 只有共享运行时工程会定义 XBASE_RUNTIME_DLL，其余工程把入口当成普通声明
#if defined(XBASE_RUNTIME_DLL)
#define XBASE_ABI_EXPORT __declspec(dllexport)
#else
#define XBASE_ABI_EXPORT
#endif

extern "C" {

struct XBaseRuntime;

// 宿主服务桥。XMenu 拥有游戏逻辑与渲染时，用这张表把插件请求转发回宿主，
// 避免共享运行时再起一套 gameplay/UI。没有宿主注册时，运行时使用自身实现。
// 所有字符串均为 UTF-8；回调在游戏线程执行；只使用 C 类型，禁止跨 DLL 传 STL。
struct XBaseHostServices {
    std::uint32_t size;
    std::uint32_t abiVersion;
    const char* owner;
    void* userData;

    // 面板。留空表示由共享运行时自己的 Panel 接管。
    int (*panelMount)(const char* specJson, void* userData);
    void (*panelUnmount)(const char* modId, void* userData);
    int (*panelBindValue)(
        const char* controlId,
        double (*read)(void*),
        void (*write)(double, void*),
        void* callbackUserData,
        void* userData);
    int (*panelBindText)(
        const char* controlId,
        int (*read)(char*, std::uint32_t, void*),
        void (*write)(const char*, void*),
        void* callbackUserData,
        void* userData);
    int (*panelBindAction)(
        const char* controlId,
        void (*run)(void*),
        void* callbackUserData,
        void* userData);
    void (*panelNotifyChanged)(const char* controlId, double value, void* userData);
    void (*panelNotifyTextChanged)(const char* controlId, const char* value, void* userData);
    int (*panelAvailable)(void* userData);
    void (*panelShow)(const char* modId, void* userData);
    void (*panelHide)(void* userData);

    // 游戏只读快照与低频动作。写入或受限动作统一走 gameInvoke。
    // 缓冲区协议与 ABI 字符串一致：返回含结尾空字符的所需长度，容量不足不写入。
    int (*gameSnapshot)(char* buffer, std::uint32_t capacity, void* userData);
    int (*gameInvoke)(
        const char* command,
        const char* argsJson,
        char* outputBuffer,
        std::uint32_t capacity,
        void* userData);
    int (*isKeyDown)(int key, void* userData);

    float (*frameDelta)(void* userData);
    int (*worldReady)(void* userData);
    int (*menuVisible)(void* userData);
    void (*queueMessage)(const char* message, void* userData);

    // 插件 Overlay 绘制。宿主在自身 ImGui 帧内调用 pluginsRender 后，
    // 运行时会回调这组函数，保证只存在一个渲染上下文。
    void (*drawText)(float x, float y, std::uint32_t color, const char* value, void* userData);
    void (*drawRectFilled)(
        float x1, float y1, float x2, float y2, std::uint32_t color, void* userData);
    void (*drawRect)(
        float x1, float y1, float x2, float y2,
        std::uint32_t color, float thickness, void* userData);
    void (*drawLine)(
        float x1, float y1, float x2, float y2,
        std::uint32_t color, float thickness, void* userData);
    void (*getDisplaySize)(float* width, float* height, void* userData);
};

using XBaseGetRuntimeFn = const XBaseRuntime* (*)(std::uint32_t abiVersion);

// 版本不符或共享库未就绪时返回空指针，调用方据此提示用户，不要继续调用表内函数
XBASE_ABI_EXPORT const XBaseRuntime* xbaseGetRuntime(std::uint32_t abiVersion);

// 字段只能追加，禁止重排或改类型。新增一组能力时同时提升 XBASE_ABI_VERSION。
struct XBaseRuntime {
    std::uint32_t size;
    std::uint32_t abiVersion;

    // 生命周期，获取时递增引用计数，释放时递减，归零后不立即卸载，
    // 避免 mod 反复启停时重复创建 D3D 钩子。首次 acquire 默认只启用运行时的 Panel 与 WebView 域，
    // 避免与静态链接 XBase 的宿主模组重复驱动 gameplay 或重复挂 plugin::Events 钩子。
    int (*acquire)(const char* modName);
    int (*release)(const char* modName);

    // 路径查询，调用方提供缓冲区，返回写入字节数，缓冲区不足时返回需要的长度
    int (*gameDirectory)(char* buffer, std::uint32_t capacity);
    int (*xbaseDirectory)(char* buffer, std::uint32_t capacity);
    int (*modDirectory)(const char* modName, char* buffer, std::uint32_t capacity);
    int (*appDataDirectory)(char* buffer, std::uint32_t capacity);

    // 日志。level 取 0 信息 1 警告 2 错误。
    // 自 v26.12.25 重构版起，共享运行时会按调用方 asi 模块隔离日志文件与订阅：
    // logInitForMod 只绑定调用方模块的日志文件；logShutdown 只关闭该绑定，不影响其他模组与全局崩溃日志。
    void (*logInitForMod)(const char* modName);
    void (*logWrite)(int level, const char* message);
    void (*logShutdown)();

    // 配置。传入的键值由共享库复制，调用方可随时释放
    void (*configInitForMod)(const char* modName);
    int (*configGetString)(const char* key, char* buffer, std::uint32_t capacity);
    void (*configSetString)(const char* key, const char* value);
    int (*configGetInt)(const char* key, int defaultValue);
    void (*configSetInt)(const char* key, int value);
    int (*configGetBool)(const char* key, int defaultValue);
    void (*configSetBool)(const char* key, int value);
    void (*configSave)();

    // 宿主事件。回调在游戏逻辑线程触发，渲染回调里不要调用
    int (*hostInstall)(void (*onGameInit)(void*), void (*onProcess)(void*), void* userData);
    void (*hostShutdown)();
    void (*hostShowMessage)(const char* message);
    void (*hostQueueMessage)(const char* message);

    // 渲染与输入。共享库只钩一次 D3D，所有 mod 共用同一套键态
    int (*hooksInit)();
    void (*hooksShutdown)();
    std::uint64_t (*registerDrawCallback)(void (*draw)(void*), void* userData);
    void (*unregisterDrawCallback)(std::uint64_t callbackId);
    void (*setMenuVisible)(int visible);
    int (*isMenuVisible)();
    void (*maintainInputState)();
    float (*getFrameDeltaSeconds)();

    // 键码沿用 Input::Key 的数值，避免 mod 侧再映射一次
    int (*isKeyDown)(int key);
    int (*wasKeyPressed)(int key);
    void (*pollSystemKeys)();

    // 世界就绪。Core 的分发由共享库内部驱动，mod 不要再自己调 Process
    int (*isWorldReady)();

    // 界面。v1 只导出显示型 mod 需要的子集，其余界面能力后续追加。
    // 颜色统一按 0xAARRGGBB 打包
    void (*setNextWindowPosition)(float x, float y);
    void (*getDisplaySize)(float* width, float* height);
    void (*text)(const char* value);
    void (*textFormatted)(const char* format, float value);
    void (*textDisabled)(const char* value);
    void (*separator)();
    void (*sameLine)();
    void (*drawLine)(float x1, float y1, float x2, float y2, std::uint32_t color, float thickness);
    void (*drawRect)(float x1, float y1, float x2, float y2, std::uint32_t color, float thickness);
    void (*drawRectFilled)(float x1, float y1, float x2, float y2, std::uint32_t color);
    void (*drawText)(float x, float y, std::uint32_t color, const char* value);

    // v2 追加。版本查询。字符串写入调用方缓冲区并返回需要的长度，
    // 缓冲区不足时只报长度不写入；数字编码与 Version.h 的 kVersionNumber 同一约定。
    // mod 判断最低运行环境用 versionNumber，不要解析字符串
    int (*versionString)(char* buffer, std::uint32_t capacity);
    std::uint32_t (*versionNumber)();

    // v3 追加。通用网页面板，界面结构以 JSON 传入，控件读写走回调。
    // 值统一用 double：开关是 0 与 1，下拉是 options 下标，动作单独绑一个回调。
    // 这样 C 接口上不必传递任何 STL 容器，跨模块也就没有 CRT 堆不匹配的问题
    int (*panelMount)(const char* specJson);
    void (*panelUnmount)(const char* modId);
    int (*panelBindValue)(const char* controlId, double (*read)(void*), void (*write)(double, void*), void* userData);
    int (*panelBindAction)(const char* controlId, void (*run)(void*), void* userData);
    void (*panelNotifyChanged)(const char* controlId, double value);
    int (*panelAvailable)();
    void (*panelShow)(const char* modId);
    void (*panelHide)();
    int (*panelIsVisible)();
    void (*panelSetHotkey)(int key, unsigned int modifiers);

    // v4 追加。文本控件使用调用方缓冲区协议，避免跨 /MT DLL 传递 STL 字符串。
    int (*panelBindText)(const char* controlId, int (*read)(char*, std::uint32_t, void*), void (*write)(const char*, void*), void* userData);
    void (*panelNotifyTextChanged)(const char* controlId, const char* value);

    // v5 追加。
    // 宿主服务桥 setHostServices / clearHostServices 保留：宿主可借它接管面板与 Core 域所有权。
    // JS/TS 插件引擎已从运行时移除，其余 plugins* 字段保留原槽位并指向安全桩：
    // pluginsRender 为无操作；pluginsListJson 返回空 plugins 数组 JSON；pluginsStatusJson 返回 "{}"；
    // pluginsReload / pluginsSetEnabled / pluginsOpenLog 返回 0。字段未删不移，ABI v6 布局不变。
    int (*pluginsDirectory)(char* buffer, std::uint32_t capacity);
    int (*setHostServices)(const XBaseHostServices* services);
    void (*clearHostServices)();
    void (*pluginsRender)();
    int (*pluginsListJson)(char* buffer, std::uint32_t capacity);
    int (*pluginsStatusJson)(const char* pluginId, char* buffer, std::uint32_t capacity);
    int (*pluginsReload)(const char* pluginId);
    int (*pluginsSetEnabled)(const char* pluginId, int enabled);
    int (*pluginsOpenLog)(const char* pluginId);

    // v6 追加。结构化日志目录：框架日志在 XBase\Logs\，模组日志在 XBase\Logs\Mods\<名字>\。
    // logInitForModWithPath 传 filePath 覆盖默认输出位置（空用默认）；两个目录查询走调用方缓冲区协议。
    void (*logInitForModWithPath)(const char* modName, const char* filePath);
    int (*logDirectory)(char* buffer, std::uint32_t capacity);
    int (*modLogDirectory)(const char* modName, char* buffer, std::uint32_t capacity);
};

} // extern "C"
