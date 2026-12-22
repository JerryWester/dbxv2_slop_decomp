#pragma once
#include "XG/Api.h"
#include "XG/ErrorCode.h"

namespace XG {

// Partial layout: these methods use a handle at offset zero. Full object size,
// destruction and ownership transfer are not established by this interface.
class XGCORE_API Event {
    // The DLL exports no copy members.
    Event(const Event&) = delete;
    Event& operator=(const Event&) = delete;

public:
    Event();
    void Signal();
    ErrorCode Wait();

private:
    void* m_handle;
};

}  // namespace XG
