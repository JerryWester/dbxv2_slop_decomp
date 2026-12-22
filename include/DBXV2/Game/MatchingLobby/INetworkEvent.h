#pragma once
#include "XG/Heap.h"
#include "XG/Monitor.h"
#include "Game/MatchingLobby/INetPacket.h"

namespace XG {
namespace Job {
struct HandlePrefix;
}  // namespace Job

namespace Game {
namespace MatchingLobby {

// Common head of the matching-lobby payloads: packet type byte (also returned
// by the event's GetPacketType), session slot of the sender and the sender's
// event sequence. Same shape as Battle::NetPacketHead. Payload constructors
// clear the whole payload after this constructor; retail keeps its stores.
struct NetPacketHead {
    NetPacketHead() : m_unknown03(0), m_sequence04(0) {}

    unsigned char m_type00;
    unsigned char m_unknown01;
    char m_session02;            // network manager +0x50 (-1 while queued)
    unsigned char m_unknown03;
    int m_sequence04;            // INetworkEvent::NextSequence()

    // An int parameter keeps the retail dword load of the session before the
    // byte store.
    void SetSession(int session) { m_session02 = static_cast<char>(session); }
};

// RTTI: MatchingLobby::INetworkEvent (vtable 0x141098d38, 12 slots, slots
// 3..8 pure). The same shape as Battle::INetworkEvent without its slot 3.
// The constructor 0x14046ae40 is out of line; the destructor is inline.
class INetworkEvent {
public:
    INetworkEvent();
    virtual ~INetworkEvent() {}
    virtual void vf01();                 // ICF empty 0x14001f580
    virtual void vf02();                 // ICF 0x1401fd1b0
    virtual void vf03(Job::HandlePrefix* job) = 0;  // per-frame callback
    virtual int vf04(NetPacketBase* packet) = 0;
    virtual int vf05(NetPacketBase* packet) = 0;    // received packet
    virtual int vf06() = 0;
    virtual int GetPacketType() = 0;     // slot 7
    virtual int vf08() = 0;
    virtual int vf09(NetPacketBase* packet);  // ICF 0x14001f590 (returns 0)
    virtual int vf10(int value);         // ICF 0x1400bade0 (value == 0)
    virtual int vf11() const;            // ICF 0x140047790 (+0x38)

protected:
    // ICF bodies shared with Battle::INetworkEvent.
    int SetReceivedSequence(int sequence);  // sub_1401fd1d0: +0x34, returns 1
    int NextSequence();                     // sub_1401fd1e0: ++m_sequence30

    XG::Monitor m_monitor08;  // +0x08 (0x28 bytes)
    int m_sequence30;         // +0x30
    int m_received34;         // +0x34
    int m_unknown38;          // +0x38
};
static_assert(sizeof(INetworkEvent) == 0x40, "second base of the events at +0x40");

// RTTI: INetworkBroadcast : INetworkEvent. No vtable of its own survives in
// the image.
class INetworkBroadcast : public INetworkEvent {
};

}  // namespace MatchingLobby
}  // namespace Game
}  // namespace XG
