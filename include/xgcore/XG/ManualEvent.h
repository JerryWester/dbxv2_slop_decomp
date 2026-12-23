#pragma once
#include "XG/Api.h"

namespace XG {

// Partial layout: Pulse and Reset access the Windows event handle at offset 0.
// Construction and handle ownership have not been recovered in this unit.
class XGCORE_API ManualEvent {
    // The DLL exports no copy members.
    ManualEvent(const ManualEvent&) = delete;
    ManualEvent& operator=(const ManualEvent&) = delete;

public:
    void Pulse();
    void Reset();

private:
    void* m_handle;
};

}  // namespace XG
