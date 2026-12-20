#include "Log/Manager.h"
#include "XG/Heap.h"
#include <windows.h>
#include <stdarg.h>
#include <stdio.h>

void sub_1800d5580(void* buffer);

namespace XG {
namespace Log {

namespace {

struct ScopedCsLock {
    CRITICAL_SECTION* cs;
    explicit ScopedCsLock(Monitor& m) : cs(reinterpret_cast<CRITICAL_SECTION*>(&m)) { EnterCriticalSection(cs); }
    ~ScopedCsLock() { LeaveCriticalSection(cs); }
};

}  // namespace

void OutputString(const char* name, const char* fmt, ...) {
    char buf[1024];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof(buf) - 1, fmt, ap);
    va_end(ap);

    Logger* logger = Manager::GetInstancePtr()->GetLogger(name);
    if (!logger) {
        logger = Manager::GetInstancePtr()->CreateLogger(name);
        if (!logger) return;
    }
    for (std::list<IAppender*>::iterator it = logger->m_appenders.begin(); it != logger->m_appenders.end(); ++it) {
        (*it)->Output(logger, buf);
    }
}

void ClearBuffer(const char* name) {
    Logger* logger = Manager::GetInstancePtr()->GetLogger(name);
    if (logger) {
        ScopedCsLock lock(logger->m_monitor);
        sub_1800d5580(logger->m_buffer);
    }
}

void ClearAllBuffers() {
    Manager* mgr = Manager::GetInstancePtr();
    std::map<std::string, Logger*>& loggers = mgr->GetLoggers();
    for (std::map<std::string, Logger*>::iterator it = loggers.begin(); it != loggers.end(); ++it) {
        Logger* logger = it->second;
        ScopedCsLock lock(logger->m_monitor);
        sub_1800d5580(logger->m_buffer);
    }
}

// NON_MATCHING: embedded object at +0x18 (dual-vtable Singleton) not yet recovered.
Manager::Manager() {}

// NON_MATCHING: deletes Logger* via XG::g_heap.Free (#267) and destroys embedded +0x18 object.
Manager::~Manager() {
    for (std::map<std::string, Logger*>::iterator it = m_loggers.begin(); it != m_loggers.end(); ++it) {
        if (it->second) {
            delete reinterpret_cast<unsigned char*>(it->second);
        }
    }
}

// NON_MATCHING: allocates Logger via XG_NEW (#267) and inserts into m_loggers.
Logger* Manager::CreateLogger(const char* name) {
    ScopedCsLock lock(m_monitor);
    Logger* logger = GetLogger(name);
    if (logger) return logger;
    logger = XG_NEW Logger();
    if (logger) {
        m_loggers[name] = logger;
    }
    return logger;
}

Logger* Manager::GetLogger(const char* name) {
    std::map<std::string, Logger*>::iterator it = m_loggers.find(name);
    if (it != m_loggers.end()) {
        return it->second;
    }
    return nullptr;
}

}  // namespace Log
}  // namespace XG
