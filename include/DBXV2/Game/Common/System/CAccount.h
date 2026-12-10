#pragma once
#include "ao/CProcBase.h"
#include "XG/Monitor.h"

namespace XG {
namespace Game {
namespace Common {
namespace System {

class Account {
public:
    virtual ~Account() {}
};

class AccountOwnedObj {
public:
    virtual ~AccountOwnedObj() {}
};

class CAccount : public Account, public ao::CProc<CAccount> {
public:
    virtual ~CAccount();

private:
    int m_initialized;             // +0x68
    int m_unk6c;                   // +0x6c
    int m_unk70;                   // +0x70
    int m_unk74;                   // +0x74
    AccountOwnedObj* m_unk78;      // +0x78
    AccountOwnedObj* m_unk80;      // +0x80
    AccountOwnedObj* m_unk88;      // +0x88
    unsigned __int64 m_unk90;      // +0x90
    XG::Monitor m_monitor;         // +0x98..+0xbf
    AccountOwnedObj* m_unkc0;      // +0xc0
    AccountOwnedObj* m_unkc8;      // +0xc8
    void* m_unkd0;                 // +0xd0
    AccountOwnedObj* m_unkd8;      // +0xd8
    unsigned __int64 m_unke0;      // +0xe0
    AccountOwnedObj* m_unke8;      // +0xe8
    int m_unkf0;                   // +0xf0
    int m_unkf4;                   // +0xf4
    int m_unkf8;                   // +0xf8
};

}  // namespace System
}  // namespace Common
}  // namespace Game
}  // namespace XG
