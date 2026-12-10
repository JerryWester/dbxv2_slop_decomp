#include "Log/Manager.h"
#include "XG/Heap.h"

namespace XG {
namespace Log {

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
    (void)name;
    return nullptr;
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
