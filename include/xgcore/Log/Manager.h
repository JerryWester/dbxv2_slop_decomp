#pragma once
#include "XG/Api.h"
#include "XG/Singleton.h"
#include "XG/Monitor.h"
#include <map>
#include <string>

namespace XG {
namespace Log {

class Logger;

class XGCORE_API Manager : public Singleton<Manager> {
public:
    Manager();
    virtual ~Manager();

    Logger* CreateLogger(const char* name);
    Logger* GetLogger(const char* name);

private:
    std::map<std::string, Logger*> m_loggers;  // 0x08..0x17
    unsigned char m_unk18[0x10];               // 0x18..0x27 (embedded output/singleton object)
    Monitor m_monitor;                         // 0x28..0x4f
};

}  // namespace Log
}  // namespace XG
