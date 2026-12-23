#pragma once
#include <windows.h>
#include "XG/Api.h"
#include "Eva/EmObject.h"

namespace XG {
namespace Eva {

enum EmResult : int;

// Creates objects and keeps one EmObjectShared per EMO file, reference counted.
class XGCORE_API EmObjectManager {
    // The DLL exports no copy members.
    EmObjectManager(const EmObjectManager&) = delete;
    EmObjectManager& operator=(const EmObjectManager&) = delete;

public:
    EmObjectManager() {
        InitializeCriticalSectionAndSpinCount(&m_cs, 0);
        Initialize();
    }
    virtual void vf00() {}
    virtual ~EmObjectManager() { DeleteCriticalSection(&m_cs); }

    static EmObjectManager* GetInstance();
    static EmObjectManager* Instantiate(const char* file, int line, const char* name);

    EmResult Initialize() {
        m_head = 0;
        m_tail = 0;
        m_count = 0;
        return static_cast<EmResult>(0);
    }
    void Finalize();

    EmObject* CreateObject(const EMO_HEADER* header, unsigned int buffer_count, unsigned int mode);
    void ReleaseObject(EmObject* object);

protected:
    friend class EmObject;
    EmObjectShared* createShared(const EMO_HEADER* header, unsigned int mode);
    void releaseShared(EmObjectShared* shared);

    EmObjectShared* m_head;  // 0x08
    EmObjectShared* m_tail;  // 0x10
    int m_count;             // 0x18
    CRITICAL_SECTION m_cs;   // 0x20
};

}  // namespace Eva
}  // namespace XG
