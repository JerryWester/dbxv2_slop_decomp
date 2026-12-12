#pragma once
#include "XG/Monitor.h"

namespace XG {
namespace Job {
struct HandlePrefix;
}  // namespace Job

namespace Game {
namespace Battle {

// Common head of the battle broadcast payloads: packet type byte (also
// returned by the event's GetPacketType), session slot of the sender and the
// sender's event sequence.
struct NetPacketHead {
    unsigned char m_type00;
    unsigned char m_unknown01;
    char m_session02;            // network manager +0x50 (-1 while queued)
    unsigned char m_unknown03;
    int m_sequence04;            // INetworkEvent::NextSequence()

    // An int parameter keeps the retail dword load of the session before the
    // byte store.
    void SetSession(int session) { m_session02 = static_cast<char>(session); }
};

// RTTI 0x140f8abb0: abstract packet interface (vtable 0x140f8abb0, six slots,
// slots 1..5 pure).
class INetPacket {
public:
    virtual ~INetPacket() {}
    virtual int vf01() = 0;
    virtual int GetType() = 0;           // first payload byte
    virtual int GetSubType() = 0;        // second payload byte
    virtual const void* GetData() = 0;   // payload pointer
    virtual int GetSize() = 0;           // payload size
};

// RTTI 0x140f8abe8: a packet wrapping a payload it does not own. The
// constructor 0x1401ff500 and destructor 0x1401ff520 are out of line.
class NetPacketBase : public INetPacket {
public:
    NetPacketBase(const void* data, int size);
    virtual ~NetPacketBase();
    int vf01() override;                 // 0x1401ff590
    int GetType() override;              // 0x1401ff580
    int GetSubType() override;           // 0x1401ff570
    const void* GetData() override;      // ICF 0x140098f00 (+0x08)
    int GetSize() override;              // ICF 0x1400433d0 (+0x10)

    const void* m_data08;  // +0x08
    int m_size10;          // +0x10
};

// GUESS: name. The battle player passed to slot 3; defined where it is used.
struct NeBattlePlayer;

// RTTI 0x140f6bdd8: base of the battle network events. The constructor
// 0x1401fd170 is out of line (vptr, Monitor(0), zeroes +0x30..+0x3b); the
// destructor is inline. Slots 4..10 are pure.
class INetworkEvent {
public:
    INetworkEvent();
    virtual ~INetworkEvent() {}
    virtual void vf01();                 // ICF empty 0x14001f580
    virtual void vf02();                 // 0x1401fd1b0: clears +0x30..+0x37
    virtual void vf03(const NeBattlePlayer* player);  // ICF empty 0x14001f580
    // Per-frame job callback: the network manager (sub_1401fe4a0) registers
    // this slot through Job::Functor<INetworkEvent>, hence the job argument.
    virtual void vf04(Job::HandlePrefix* job) = 0;
    virtual int vf05(NetPacketBase* packet) = 0;
    virtual int vf06(NetPacketBase* packet) = 0;  // received packet
    virtual int vf07() = 0;
    virtual int GetPacketType() = 0;     // slot 8
    virtual int vf09() = 0;
    virtual int vf10() = 0;
    virtual int vf11();                  // ICF 0x14001f590 (returns 0)
    virtual int vf12(int value);         // ICF 0x1400bade0 (value == 0)
    virtual int vf13() const;            // ICF 0x140047790 (+0x38)

protected:
    void SetUnknown38(int value);           // sub_1401fd1c0
    int SetReceivedSequence(int sequence);  // sub_1401fd1d0: +0x34, returns 1
    int NextSequence();                     // sub_1401fd1e0: ++m_sequence30

    XG::Monitor m_monitor08;  // +0x08 (0x28 bytes)
    int m_sequence30;         // +0x30
    int m_received34;         // +0x34
    int m_unknown38;          // +0x38
};

// RTTI: INetworkBroadcast : INetworkEvent. No vtable of its own survives in
// the image; it fills slots 5, 7, 9, 10 and 11 with ICF zero-returns, which
// subclasses keep or override.
class INetworkBroadcast : public INetworkEvent {
public:
    int vf05(NetPacketBase* packet) override;
    int vf07() override;
    int vf09() override;
    int vf10() override;
};

// dat_14157f0b0: the battle network manager (view).
struct NeNetworkManager {
    int IsConnected();                                          // sub_1401fda40
    // GUESS: name. Session player count (0 when offline); NeGbbItemStateNotice
    // sends to each slot below it.
    static unsigned int GetPlayerCount();                       // sub_1401fd890
    // GUESS: name. The caller that uses it is not the host.
    static int GetOwnSession();                                 // sub_1401fd6d0
    unsigned int Func1401fd820();  // session slot count
    // Unidentified per-slot and session tests of
    // NeMasterExitCompare::IsAllAgreed.
    static int Func1401fd8d0();                                 // slot count
    int Func1401fd9c0(int session);
    static int Func1401fda90(int session);
    int Func1401fdaf0(int session);
    static int Func1401fdb60();
    // GUESS: meaning. NeTTLHeartBeat calls it when no answer arrives in time.
    void Func1401fdb70();
    // GUESS: name. The slot holds a connected session.
    bool IsSessionActive(unsigned int session) {
        return Func1401fdb60() && Func1401fd820() > session && Func1401fdaf0(session);
    }
    int GetLocalPlayer();  // ICF shared_vfunc_1401FD680: +0x58 (GUESS: name)
    int IsHost() { return m_host54; }  // GUESS: name
    // Stores the slot at +0x58 and sets +0x54 when it is the own session
    // slot (GUESS: name).
    void SetHostSession(int session);                           // sub_1401fdfc0
    // GUESS: meaning of the last arguments.
    void Send(INetPacket* packet, int target, int flag);    // sub_1401fdee0
    void SendTo(INetPacket* packet, int target, int flag);  // sub_1401fdf00
    unsigned char m_unknown00[0x50];
    int m_session50;
    int m_host54;  // GUESS: nonzero applies requests locally (NeGbbItemStateConfirm)
};

}  // namespace Battle
}  // namespace Game
}  // namespace XG
