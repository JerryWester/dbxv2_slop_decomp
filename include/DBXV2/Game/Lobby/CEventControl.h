#pragma once
#include <vector>
#include "ao/SysMsg.h"

namespace XG {
namespace Game {
namespace Lobby {

class CProcBase {
public:
    virtual ~CProcBase();  // 0x1404115c0
    unsigned char m_pad08[0x20];
};

template <class T>
class CProc : public CProcBase {
public:
    virtual ~CProc() {}
    unsigned char m_pad28[0x18];  // total 0x40
};

class CEventControlBase40 {
public:
    virtual ~CEventControlBase40() {}
    unsigned __int64 m_unk08;  // total 0x10
};

class EventControlVObj28 {
public:
    virtual ~EventControlVObj28() {}
    virtual void vf01() {}
    virtual void vf02() {}
    virtual void vf03() {}
    virtual void vf04() {}
    virtual void vf05() {}  // +0x28
};

class EventControlOwnedObj {
public:
    virtual ~EventControlOwnedObj() {}
};

struct EventVecElem16 {
    unsigned __int64 a;
    unsigned __int64 b;
};

struct EventSlot30 {
    ~EventSlot30();  // sub_1403bb9f0 (0x30B)
    unsigned __int64 m_data[6];
};

class CEventControl : public CProc<CEventControl>, public CEventControlBase40 {
public:
    virtual ~CEventControl();

    ao::CSysMsgListenerList m_listeners;   // +0x50..+0x67
    EventControlOwnedObj* m_unk68;         // +0x68
    std::vector<EventVecElem16> m_vec70;   // +0x70..+0x87
    unsigned char m_pad88[0x10];           // +0x88..+0x97
    EventSlot30 m_slots[30];               // +0x98..+0x637
    EventControlOwnedObj* m_unk638;        // +0x638
    int m_unk640;                          // +0x640
    unsigned char m_pad644[0x0c];          // +0x644..+0x64f
    EventControlOwnedObj* m_unk650;        // +0x650
    EventControlOwnedObj* m_unk658;        // +0x658
    unsigned __int64 m_unk660;             // +0x660
    EventControlOwnedObj* m_unk668;        // +0x668
    EventControlVObj28* m_unk670;          // +0x670
    EventControlVObj28* m_unk678;          // +0x678
    EventControlOwnedObj* m_unk680;        // +0x680
};

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
