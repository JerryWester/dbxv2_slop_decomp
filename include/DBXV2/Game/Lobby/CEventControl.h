#pragma once
#include <string>
#include <unordered_map>
#include <vector>
#include "ao/SysMsg.h"
#include "Game/Lobby/CProc.h"

namespace XG {
namespace Game {
namespace Lobby {

// RTTI: Lobby::IEvent. Its own vtable leaves slots 1..3 pure.
class IEvent {
public:
    virtual ~IEvent() {}
    virtual void vf01(float value) = 0;
    virtual void vf02(void* arg) = 0;
    virtual void vf03() = 0;
    int m_unk08;
    float m_unk0c;  // total 0x10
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
    virtual void vf01() = 0;           // called on m_unk68 by IEvent slot 2
    virtual void vf02() = 0;
    virtual void vf03(void* arg) = 0;  // called on m_unk658 by IEvent slot 2

    const std::string& sub_14041a4e0();  // 0x14041a4e0 (folded), of m_unk68
    const std::string& sub_14041a4f0();  // 0x14041a4f0 (folded), of m_unk68
};

struct EventVecElem16 {
    int m_unk00;
    int m_unk04;
    int m_unk08;
    int m_unk0c;
};

struct EventSlot30 {
    ~EventSlot30();  // sub_1403bb9f0 (0x30B)

    void* m_unk00;  // not copied. GUESS: a vtable; the rest is laid out like CUniValue
    int m_unk08;
    int m_unk0c;
    std::string m_str10;
};

class CEventControl : public CProc<CEventControl>, public IEvent {
public:
    virtual ~CEventControl();
    virtual void vf02();           // primary slot 2: drops the vector and owned objects
    virtual void vf03(int value);  // primary slot 3
    void vf01(float value) override;  // IEvent slot 1
    void vf02(void* arg) override;    // IEvent slot 2
    void vf03() override;             // IEvent slot 3

    std::string sub_1403bc360();  // 0x1403bc360, a text of m_unk68 or nothing
    std::string sub_1403bc3c0();  // 0x1403bc3c0, another
    void* sub_1403bc420();        // 0x1403bc420
    void SetElement(unsigned char index, int value);  // 0x1403bc450
    void SetElementNum(unsigned char num);            // 0x1403bc490
    void sub_1403bc4a0(const int& value);             // 0x1403bc4a0
    void sub_1403bc4c0(int value);                    // 0x1403bc4c0
    void SetSlots(const std::unordered_map<unsigned char, EventSlot30>& slots);  // 0x1403bc4d0

    ao::CSysMsgListenerList m_listeners;   // +0x50..+0x67
    EventControlOwnedObj* m_unk68;         // +0x68
    std::vector<EventVecElem16> m_vec70;   // +0x70..+0x87
    int m_unk88;                           // +0x88
    int m_unk8c;                           // +0x8c
    unsigned char m_pad90[0x04];           // +0x90..+0x93
    int m_unk94;                           // +0x94
    EventSlot30 m_slots[30];               // +0x98..+0x637
    EventControlOwnedObj* m_unk638;        // +0x638
    int m_unk640;                          // +0x640
    unsigned char m_pad644[0x04];          // +0x644..+0x647
    int m_unk648;                          // +0x648, enables m_unk658->vf03
    unsigned char m_pad64c[0x04];          // +0x64c..+0x64f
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
