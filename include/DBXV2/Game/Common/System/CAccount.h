#pragma once
#include "ao/CProcBase.h"
#include "XG/Monitor.h"
#include "Game/Common/FileSystemAccess.h"

namespace XG {
namespace Game {
namespace Common {
namespace System {

// Game-side account interface (vtable 0x140fa86b0, 21 slots). GUESS: names.
class Account {
public:
    virtual ~Account() {}
    virtual void Initialize() = 0;               // [1]
    virtual int IsInitialized() const = 0;       // [2]
    virtual void Reset() = 0;                    // [3]
    virtual void Terminate() = 0;                // [4]
    virtual int IsBusy() const = 0;              // [5]
    virtual void StartUserCheck(int user) = 0;   // [6]
    virtual int IsUserReady() = 0;               // [7]
    virtual int GetUnkF4() const = 0;            // [8]
    virtual void SetUnkF8(int value) = 0;        // [9]
    virtual int GetUnkF8() const = 0;            // [10]
    virtual int GetUnkF4F8() const = 0;          // [11]
    virtual void StartProcess8910() = 0;         // [12]
    virtual void SaveSync() = 0;                 // [13]
    virtual void StartProcess8d80() = 0;         // [14]
    virtual void StartProcess84e0() = 0;         // [15]
    virtual void StartProcess8380() = 0;         // [16]
    virtual int vf17() = 0;                      // [17]
    virtual int IsPadConnected(int active) = 0;  // [18]
    virtual int HasPendingUnk70() = 0;           // [19]
    virtual void Update() = 0;                   // [20]
};

class AccountOwnedObj {
public:
    virtual ~AccountOwnedObj() {}
};

class CAccount : public Account, public ao::CProc<CAccount> {
public:
    CAccount() : m_monitor(0) {
        m_initialized = 0;
        m_busy = 0;
        m_unk70 = 0;
        m_unk74 = -1;
        m_unk78 = nullptr;
        m_unk80 = nullptr;
        m_unk88 = nullptr;
        m_unk90 = 0;
        m_result = 0;
        m_unkfc = 0;
        m_unk100 = 0;
        m_unk104 = 0;
        m_unk108 = 0;
        m_unkc0 = nullptr;
        m_unkc8 = nullptr;
        m_file = nullptr;
        m_unkd8 = nullptr;
        m_unke0 = 0;
        m_unke8 = nullptr;
        m_unkf0 = 0;
        m_unkf4 = 0;
        m_unk10c = 1;
        m_unkf8 = 0;
    }
    virtual ~CAccount();

    virtual void Initialize();
    virtual int IsInitialized() const { return m_initialized; }  // ICF 0x14010f430
    virtual void Reset();
    virtual void Terminate();
    virtual int IsBusy() const { return m_busy; }  // ICF 0x1402d6ff0
    virtual void StartUserCheck(int user);
    virtual int IsUserReady();
    virtual int GetUnkF4() const;
    virtual void SetUnkF8(int value);
    virtual int GetUnkF8() const;
    virtual int GetUnkF4F8() const;
    virtual void StartProcess8910();
    virtual void SaveSync();
    virtual void StartProcess8d80();
    virtual void StartProcess84e0();
    virtual void StartProcess8380();
    virtual int vf17() { return 0; }  // ICF 0x14001f590
    virtual int IsPadConnected(int active);
    virtual int HasPendingUnk70();
    virtual void Update();

    static void Create();
    static void Destroy();

private:
    void SetResult(int result) {
        m_monitor.Lock();
        m_result = result;
        m_monitor.Unlock();
    }

    // State-machine steps run through ao::CProc<CAccount>::Proc.
    void Proc8380(int arg);  // 0x1402d8380
    void Proc84e0(int arg);  // 0x1402d84e0
    void Proc8910(int arg);  // 0x1402d8910
    void Proc8a20(int arg);  // 0x1402d8a20
    void Proc8d80(int arg);  // 0x1402d8d80
    void Proc8f00(int arg);  // 0x1402d8f00

    static Account* s_instance;  // dat_141582e78

    int m_initialized;                    // +0x68
    int m_busy;                           // +0x6c
    int m_unk70;                          // +0x70
    int m_unk74;                          // +0x74
    AccountOwnedObj* m_unk78;             // +0x78
    AccountOwnedObj* m_unk80;             // +0x80
    AccountOwnedObj* m_unk88;             // +0x88
    int m_unk90;                          // +0x90
    int m_result;                         // +0x94 (guarded by m_monitor)
    XG::Monitor m_monitor;                // +0x98..+0xbf
    AccountOwnedObj* m_unkc0;             // +0xc0
    AccountOwnedObj* m_unkc8;             // +0xc8
    Battle::CharacterFileHandle* m_file;  // +0xd0
    AccountOwnedObj* m_unkd8;             // +0xd8
    int m_unke0;                          // +0xe0
    AccountOwnedObj* m_unke8;             // +0xe8
    int m_unkf0;                          // +0xf0
    int m_unkf4;                          // +0xf4
    int m_unkf8;                          // +0xf8
    int m_unkfc;                          // +0xfc
    int m_unk100;                         // +0x100
    int m_unk104;                         // +0x104
    int m_unk108;                         // +0x108
    int m_unk10c;                         // +0x10c
};

}  // namespace System
}  // namespace Common
}  // namespace Game
}  // namespace XG
