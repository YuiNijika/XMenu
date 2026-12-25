#pragma once

#include <cstddef>
#include <string>
#include <vector>

namespace XBase::Log {

enum class Level { Debug, Info, Warn, Error };

struct Entry {
    Level level;
    std::string text;
    std::string timestamp;
};

// 初始化框架日志（默认 <游戏根目录>\XBase\Logs\XBase.log）并绑定为当前模块默认通道。
// 同一进程首次打开某日志文件时，已存在的旧文件会先改名为 <名>.previous.log，不截断丢失上次崩溃前的日志。
void Init(const char* filePath = nullptr);

// 模组日志默认写到 XBase\Logs\Mods\<模组名>\debug.log（同样保留 .previous.log 一代历史）。
// 传 filePath 可覆盖为自定义输出位置（传 nullptr 用默认）。filePath 应是完整文件路径。
void InitForMod(const char* modName, const char* filePath = nullptr);

// 关闭当前模块默认日志通道并写关闭记录；全局崩溃/退出日志钩子保留到进程退出（或 DLL 显式卸载），
// 避免某个模组 Shutdown 后其他模组或进程崩溃时失去日志。
void Shutdown();
bool IsInitialized();

void Write(Level level, const char* message);
void Write(Level level, const std::string& message);

void Debug(const char* message);
void Info(const char* message);
void Warn(const char* message);
void Error(const char* message);

void Debug(const std::string& message);
void Info(const std::string& message);
void Warn(const std::string& message);
void Error(const std::string& message);

// 栈回溯：开启后每条 Error 日志自动附带调用栈，用于追踪崩溃前的调用链。
// Trace / ErrorWithTrace 无论开关状态都会主动输出一次栈。
void SetStackTraceEnabled(bool enabled);
bool IsStackTraceEnabled();
void Trace(const char* message);
void Trace(const std::string& message);
void ErrorWithTrace(const char* message);
void ErrorWithTrace(const std::string& message);

// 把任意地址还原成 "模块!函数 (段+偏移)"，可用于解析崩溃转储里的裸地址
std::string ResolveAddress(const void* address);

std::vector<Entry> GetEntries();
std::size_t GetTotalCount();
std::string GetText();
std::string GetLogFilePath();
std::string GetLogDirectory();

} // namespace XBase::Log
