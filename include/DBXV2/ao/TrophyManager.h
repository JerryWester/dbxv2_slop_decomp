#pragma once
#include <bitset>
#include "ao/CProcBase.h"
#include "ao/CThreadBase.h"

namespace XG {
namespace ao {

class TrophyManager {
public:
    virtual ~TrophyManager() {}

    virtual void Initialize() = 0;      // [1] +0x08
    virtual int IsReady() const = 0;    // [2] +0x10
    virtual void Finalize() = 0;        // [3] +0x18
    virtual void Unlock(int id) = 0;    // [4] +0x20
    virtual void Update() = 0;          // [5] +0x28

    static void Create();
    static void Destroy();
    static TrophyManager* GetInstance();

private:
    static TrophyManager* s_instance;
};

class CTrophyManager
    : public TrophyManager
    , public CProc<CTrophyManager>
    , public CThread<CTrophyManager> {
public:
    CTrophyManager();
    virtual ~CTrophyManager();

    virtual void Initialize();
    virtual int IsReady() const;
    virtual void Finalize();
    virtual void Unlock(int id);
    virtual void Update() { Exec(0); }

private:
    void procSetup(int arg);
    void procMain(int arg);
    void threadSetup();
    void threadUnlock();

    int m_setup_ok;                       // +0xd0
    int m_ready;                          // +0xd4
    int m_context;                        // +0xd8
    std::bitset<60> m_pending_trophies;   // +0xe0
    CMutex m_mutex;                       // +0xe8 (total 0x118)
};

}  // namespace ao
}  // namespace XG
