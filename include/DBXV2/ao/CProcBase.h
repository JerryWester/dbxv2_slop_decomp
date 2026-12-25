#pragma once
#include "XG/Timer.h"

namespace XG {
namespace ao {

class CProcBase {
public:
    CProcBase();
    virtual ~CProcBase();

    virtual void Proc(int arg) = 0;

    void Exec(int arg);
    unsigned int GetCount() const;
    int GetState() const;
    unsigned int GetTime() const;
    void ResetCount();
    void ResetTime();
    void SetState(int state);

protected:
    unsigned int m_prev_count;  // +0x08
    unsigned int m_count;       // +0x0c
    int m_state;                // +0x10
    Timer m_timer;              // +0x18 (size 0x28)
    int m_reset_timer;          // +0x40
    unsigned int m_elapsed_ms;  // +0x44
};

template <class T>
class CProc : public CProcBase {
public:
    typedef void (T::*ProcFunc)();

    CProc() : m_func(nullptr) {
        ResetCount();
        ResetTime();
        ResetCount();
    }
    virtual ~CProc() {}

    // The step functions take no argument; the one of Proc is not used.
    virtual void Proc(int) {
        if (m_func) {
            (static_cast<T*>(this)->*m_func)();
        }
    }

    void SetProc(ProcFunc func) {
        m_func = func;
        ResetCount();
        ResetTime();
    }

    void ClearProc();

private:
    ProcFunc m_func;  // +0x48 (24-byte unknown-inheritance PMF under CRTP)
};

}  // namespace ao
}  // namespace XG
