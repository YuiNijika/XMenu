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

void Init(const char* filePath = nullptr);

// 模组日志默认写到 XBase\Logs\Mods\<模组名>\debug.log；
// 传 filePath 可覆盖为自定义输出位置（传 nullptr 用默认）。filePath 应是完整文件路径。
void InitForMod(const char* modName, const char* filePath = nullptr);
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
