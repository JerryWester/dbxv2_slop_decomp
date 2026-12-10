#pragma once
#include <vector>

namespace XG {
namespace Game {
namespace Agent {
namespace Client {

class IInformationListener {
public:
    virtual ~IInformationListener() {}
};

struct ListenerSlot20 {
    std::vector<void*> m_listeners;  // +0x00..+0x17 (noexcept dtor sub_14006f480)
    unsigned __int64 m_unk18;        // +0x18..+0x1f
};

class InformationListenerContainer : public IInformationListener {
public:
    virtual ~InformationListenerContainer();

private:
    ListenerSlot20 m_slot00;  // +0x008
    ListenerSlot20 m_slot01;  // +0x028
    ListenerSlot20 m_slot02;  // +0x048
    ListenerSlot20 m_slot03;  // +0x068
    ListenerSlot20 m_slot04;  // +0x088
    ListenerSlot20 m_slot05;  // +0x0a8
    ListenerSlot20 m_slot06;  // +0x0c8
    ListenerSlot20 m_slot07;  // +0x0e8
    ListenerSlot20 m_slot08;  // +0x108
    ListenerSlot20 m_slot09;  // +0x128
    ListenerSlot20 m_slot10;  // +0x148
    ListenerSlot20 m_slot11;  // +0x168
    ListenerSlot20 m_slot12;  // +0x188
    ListenerSlot20 m_slot13;  // +0x1a8
    ListenerSlot20 m_slot14;  // +0x1c8
    ListenerSlot20 m_slot15;  // +0x1e8
    ListenerSlot20 m_slot16;  // +0x208
    ListenerSlot20 m_slot17;  // +0x228
    ListenerSlot20 m_slot18;  // +0x248
    ListenerSlot20 m_slot19;  // +0x268
    ListenerSlot20 m_slot20;  // +0x288
    ListenerSlot20 m_slot21;  // +0x2a8
    ListenerSlot20 m_slot22;  // +0x2c8
    ListenerSlot20 m_slot23;  // +0x2e8
    ListenerSlot20 m_slot24;  // +0x308
    ListenerSlot20 m_slot25;  // +0x328
    ListenerSlot20 m_slot26;  // +0x348
    ListenerSlot20 m_slot27;  // +0x368
    ListenerSlot20 m_slot28;  // +0x388
    ListenerSlot20 m_slot29;  // +0x3a8
    ListenerSlot20 m_slot30;  // +0x3c8
    ListenerSlot20 m_slot31;  // +0x3e8
    ListenerSlot20 m_slot32;  // +0x408
    ListenerSlot20 m_slot33;  // +0x428
    ListenerSlot20 m_slot34;  // +0x448
    ListenerSlot20 m_slot35;  // +0x468
    ListenerSlot20 m_slot36;  // +0x488
    ListenerSlot20 m_slot37;  // +0x4a8
    ListenerSlot20 m_slot38;  // +0x4c8
    ListenerSlot20 m_slot39;  // +0x4e8
    ListenerSlot20 m_slot40;  // +0x508
    ListenerSlot20 m_slot41;  // +0x528
    ListenerSlot20 m_slot42;  // +0x548
    ListenerSlot20 m_slot43;  // +0x568
    ListenerSlot20 m_slot44;  // +0x588
    ListenerSlot20 m_slot45;  // +0x5a8
    ListenerSlot20 m_slot46;  // +0x5c8
    ListenerSlot20 m_slot47;  // +0x5e8
    ListenerSlot20 m_slot48;  // +0x608
    ListenerSlot20 m_slot49;  // +0x628
};

}  // namespace Client
}  // namespace Agent
}  // namespace Game
}  // namespace XG
