#include "Log/Manager.h"
#include "XG/Heap.h"
#include "XG/MonitorImpl.h"
#include "XG/TextBufferImpl.h"
#include <windows.h>
#include <stdarg.h>
#include <stdio.h>

// Called in retail, not expanded.
extern template int std::string::compare(const std::string&) const noexcept;

namespace XG {
namespace Log {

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
        logger->m_buffer.Clear();
    }
}

void ClearAllBuffers() {
    Manager* mgr = Manager::GetInstancePtr();
    std::map<std::string, Logger*>& loggers = mgr->GetLoggers();
    for (std::map<std::string, Logger*>::iterator it = loggers.begin(); it != loggers.end(); ++it) {
        Logger* logger = it->second;
        logger->m_buffer.Clear();
    }
}

Logger::~Logger() {}

Manager::Manager() {}

Manager::~Manager() {
    for (std::map<std::string, Logger*>::iterator it = m_loggers.begin(); it != m_loggers.end(); ++it) {
        delete it->second;
    }
}

// Returns the log of that name if there is one already.
Logger* Manager::CreateLogger(const char* name) {
    ScopedCriticalSection lock(m_monitor);
    Logger* logger = GetLogger(name);
    if (!logger) {
        logger = XG_NEW Logger;
        if (logger) {
            m_loggers.emplace(std::map<std::string, Logger*>::value_type(name, logger));
            logger->m_appenders.push_back(BufferAppender::GetInstancePtr());
        }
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
