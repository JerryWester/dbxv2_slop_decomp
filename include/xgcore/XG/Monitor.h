#pragma once
#include "XG/Api.h"

namespace XG {

// Owns the Windows critical section used by the exported locking methods.
class XGCORE_API Monitor {
    // The DLL exports no copy members.
    Monitor(const Monitor&) = delete;
    Monitor& operator=(const Monitor&) = delete;

public:
    explicit Monitor(unsigned int spin_count = 0);
    ~Monitor();

    void Lock();
    int TryLock();
    void Unlock();

private:
    alignas(8) unsigned char m_data[0x28];  // CRITICAL_SECTION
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
