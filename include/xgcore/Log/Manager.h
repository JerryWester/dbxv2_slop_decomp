#pragma once
#include "XG/Api.h"
#include "XG/Singleton.h"
#include "XG/Monitor.h"
#include <list>
#include <map>
#include <string>

namespace XG {
namespace Log {

class Logger;

// GUESS: name and virtual signature from XG::Log::OutputString (0x1800d4250).
class IAppender {
public:
    virtual ~IAppender() {}
    virtual void Output(Logger* logger, const char* str) = 0;
};

// GUESS: layout from OutputString / ClearBuffer / ClearAllBuffers.
class Logger {
public:
    std::list<IAppender*> m_appenders;  // 0x00..0x0f
    void* m_buffer;                     // 0x10 (cleared via sub_1800d5580)
    Monitor m_monitor;                  // 0x18..0x3f
};

class XGCORE_API Manager : public Singleton<Manager> {
public:
    Manager();
    virtual ~Manager();

    Logger* CreateLogger(const char* name);
    Logger* GetLogger(const char* name);

    const std::map<std::string, Logger*>& GetLoggers() const { return m_loggers; }  // GUESS: name
    std::map<std::string, Logger*>& GetLoggers() { return m_loggers; }

private:
    std::map<std::string, Logger*> m_loggers;  // 0x08..0x17
    unsigned char m_unk18[0x10];               // 0x18..0x27 (embedded output/singleton object)
    Monitor m_monitor;                         // 0x28..0x4f
};

XGCORE_API void OutputString(const char* name, const char* fmt, ...);
XGCORE_API void ClearBuffer(const char* name);
XGCORE_API void ClearAllBuffers();

}  // namespace Log
}  // namespace XG
