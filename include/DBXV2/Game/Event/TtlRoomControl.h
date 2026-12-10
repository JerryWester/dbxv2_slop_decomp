#pragma once
#include "XG/Monitor.h"

namespace XG {
namespace Game {
namespace Event {

class TtlRoomControlGrandBase {
public:
    virtual ~TtlRoomControlGrandBase();  // 0x1402a8f90
    unsigned char m_pad08[0x40];  // total 0x48
};

class TtlRoomControlBase : public TtlRoomControlGrandBase {
public:
    virtual ~TtlRoomControlBase() {}
};

struct RoomListenerListImpl {
    ~RoomListenerListImpl();  // sub_140046b10 (0x10B)
    void Clear();             // sub_140153b80
    unsigned char m_data[0x10];
};

struct RoomListenerList {
    ~RoomListenerList() { m_list.Clear(); }
    void Clear() { m_list.Clear(); }
    RoomListenerListImpl m_list;
};

struct RoomSub60 {
    ~RoomSub60();  // sub_1408de770
    unsigned char m_data[0x08];
};

struct RoomSub380 {
    ~RoomSub380();  // sub_1400602e0 (0x18B)
    unsigned char m_data[0x18];
};

struct RoomSub3B8 {
    ~RoomSub3B8();  // sub_1400577f0 (0x18B)
    unsigned char m_data[0x18];
};

struct RoomSlot20 {
    ~RoomSlot20();  // sub_140049330 (0x20B)
    unsigned __int64 m_data[4];
};

struct RoomSub550 {
    ~RoomSub550();  // sub_1401b9fe0 (0x20B)
    unsigned char m_data[0x20];
};

class RoomOwnedObj {
public:
    virtual ~RoomOwnedObj() {}
};

class TtlRoomControl : public TtlRoomControlBase {
public:
    virtual ~TtlRoomControl();

private:
    void Finalize();  // sub_1408d9960

    RoomListenerList m_listeners;   // +0x48..+0x57
    unsigned char m_pad58[0x08];    // +0x58..+0x5f
    RoomSub60 m_sub60;              // +0x60
    unsigned char m_pad68[0x318];   // +0x68..+0x37f
    RoomSub380 m_sub380;            // +0x380..+0x397
    unsigned char m_pad398[0x20];   // +0x398..+0x3b7
    RoomSub3B8 m_sub3b8;            // +0x3b8..+0x3cf
    unsigned char m_pad3d0[0x98];   // +0x3d0..+0x467
    RoomOwnedObj* m_unk468;         // +0x468
    RoomOwnedObj* m_unk470;         // +0x470
    unsigned char m_pad478[0x08];   // +0x478..+0x47f
    RoomSlot20 m_slots480[2];       // +0x480..+0x4bf
    unsigned char m_pad4c0[0x28];   // +0x4c0..+0x4e7
    RoomSub3B8 m_sub4e8;            // +0x4e8..+0x4ff
    unsigned char m_pad500[0x20];   // +0x500..+0x51f
    RoomOwnedObj* m_unk520;         // +0x520
    XG::Monitor m_monitor;          // +0x528..+0x54f
    RoomSub550 m_sub550;            // +0x550..+0x56f
    unsigned char m_pad570[0x18];   // +0x570..+0x587
    int m_unk588;                   // +0x588
    int m_unk58c;                   // +0x58c
    int m_unk590;                   // +0x590
    int m_unk594;                   // +0x594
    RoomOwnedObj* m_unk598;         // +0x598
    unsigned __int64 m_unk5a0;      // +0x5a0
    unsigned __int64 m_unk5a8;      // +0x5a8
    int m_unk5b0;                   // +0x5b0
    int m_unk5b4;                   // +0x5b4
    RoomOwnedObj* m_unk5b8;         // +0x5b8
    int m_unk5c0;                   // +0x5c0
    int m_unk5c4;                   // +0x5c4
    void* m_unk5c8;                 // +0x5c8
    unsigned __int64 m_unk5d0;      // +0x5d0
    int m_unk5d8;                   // +0x5d8
    int m_unk5dc;                   // +0x5dc
    int m_unk5e0;                   // +0x5e0
    int m_unk5e4;                   // +0x5e4
};

}  // namespace Event
}  // namespace Game
}  // namespace XG
