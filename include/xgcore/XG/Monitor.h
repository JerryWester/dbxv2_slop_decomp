#pragma once
#include "XG/Api.h"

namespace XG {

// A lock exported by xgcore. Size is a GUESS.
class XGCORE_API Monitor {
public:
    explicit Monitor(unsigned int spin_count);
    ~Monitor();

    void Lock();
    int TryLock();
    void Unlock();

private:
    unsigned char m_data[0x28];  // CRITICAL_SECTION
};

// Holds a Monitor for a scope. GUESS name; render_pass keeps the Monitor
// pointer in a stack slot, so it is a guard object, not Lock/Unlock calls.
class MonitorLock {
public:
    explicit MonitorLock(Monitor& monitor) : m_monitor(&monitor) { m_monitor->Lock(); }
    ~MonitorLock() { m_monitor->Unlock(); }

private:
    Monitor* m_monitor;
};

}  // namespace XG
