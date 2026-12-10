#pragma once
#include "Game/Menu/Main.h"
#include "XG/Heap.h"
#include "XG/Monitor.h"

namespace XG {
namespace Game {
namespace Menu {

class RoomControlBase0 {
public:
    virtual ~RoomControlBase0();  // sub_1402a8f90
};

class RoomControlBase1 : public RoomControlBase0 {
public:
    virtual ~RoomControlBase1() {}

private:
    unsigned char m_pad08[0x40];  // total 0x48
};

struct RoomUI {
    ~RoomUI();  // 0x1405dd7b0
    unsigned char m_data[0x380];
};

struct CRoomUI {
    ~CRoomUI();  // 0x140462530
    unsigned char m_data[0x2b0];
};

struct RoomSub602E0 { ~RoomSub602E0(); unsigned char m_data[0x40]; };    // sub_1400602e0
struct RoomSub577F0 { ~RoomSub577F0(); unsigned char m_data[0x18]; };    // 0x1400577f0
struct RoomSub49330 { ~RoomSub49330(); unsigned char m_data[0x20]; };    // sub_140049330
struct RoomSub1B9FE0 { ~RoomSub1B9FE0(); unsigned char m_data[0x20]; };  // sub_1401b9fe0

class RoomPoly {
public:
    virtual ~RoomPoly() {}
};

class RoomObj788 {
public:
    virtual ~RoomObj788() {}
    void Func56490(int a, int b, int c);  // sub_140656490
};

struct RoomMenuMain {
    void Func668700();  // sub_140668700
};
extern RoomMenuMain* g_room_menu_main;  // dat_1415681d0

struct RoomSys81F0 {
    void Func364350(int arg);  // sub_140364350
};
extern RoomSys81F0* g_room_sys_81f0;  // dat_1415681f0

void sub_140363bf0(void* p);

class RoomControl : public RoomControlBase1 {
public:
    virtual ~RoomControl();

private:
    void Finalize();  // sub_1405d07c0

    MenuListenerList m_listener_list;  // +0x048 (0x18B)
    RoomUI m_room_ui;                  // +0x060 (0x380B)
    CRoomUI m_croom_ui;                // +0x3e0 (0x2b0B)
    RoomSub602E0 m_sub690;             // +0x690 (0x40B)
    RoomSub577F0 m_sub6d0;             // +0x6d0 (0x18B)
    unsigned char m_pad6e8[0x98];      // +0x6e8
    RoomPoly* m_obj780;                // +0x780
    RoomObj788* m_obj788;              // +0x788
    unsigned char m_pad790[0x10];      // +0x790
    RoomSub49330 m_arr7a0[6];          // +0x7a0..+0x860 (0xc0B)
    unsigned char m_pad860[0x78];      // +0x860
    RoomSub577F0 m_sub8d8;             // +0x8d8 (0x18B)
    RoomSub1B9FE0 m_sub8f0;            // +0x8f0 (0x20B)
    RoomSub1B9FE0 m_sub910;            // +0x910 (0x20B)
    unsigned char m_pad930[0x28];      // +0x930
    RoomPoly* m_obj958;                // +0x958
    XG::Monitor m_monitor;             // +0x960 (0x28B)
    RoomSub1B9FE0 m_sub988;            // +0x988 (0x20B)
    unsigned char m_pad9a8[0x18];      // +0x9a8
    int m_flag9c0;                     // +0x9c0
    int m_unk9c4[3];                   // +0x9c4..+0x9d0
    RoomPoly* m_obj9d0;                // +0x9d0
    void* m_unk9d8;                    // +0x9d8
    void* m_unk9e0;                    // +0x9e0
    int m_unk9e8;                      // +0x9e8
    int m_unk9ec;                      // +0x9ec
    RoomPoly* m_obj9f0;                // +0x9f0
    RoomPoly* m_obj9f8;                // +0x9f8
    int m_flag_a00;                    // +0xa00
    int m_pad_a04;                     // +0xa04
    void* m_unk_a08;                   // +0xa08
    unsigned char m_pad_a10[0x08];     // +0xa10
    void* m_unk_a18[2];                // +0xa18..+0xa28
};

}  // namespace Menu
}  // namespace Game
}  // namespace XG
