#pragma once
#include "Game/Common/Message/TextDrawMulti.h"
#include "Game/Battle/CharacterFileTable.h"
#include "Game/Common/SamplerManager.h"
#include "Game/Menu/Main.h"
#include "Game/Menu/RoomControl.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Menu {

struct alignas(16) StaffRollItemD0 {
    StaffRollItemD0();   // sub_140686680
    ~StaffRollItemD0();  // sub_140686900
    unsigned char m_data[0xd0];
};

// Legacy view retained for StaffRoll_FS until its separate conversion.
struct StaffSub1960 {
    void Func2CCD60();  // sub_1402ccd60
    void Func2CB4B0();  // sub_1402cb4b0
    StaffSub1960();     // sub_1402ca2c0
    ~StaffSub1960();    // sub_1402ca640
    unsigned __int64 m_data[0x3f];  // vtable 0x140fa6a90 at +0x00 (0x1f8B)
};

struct StaffGlobal2CC2D0 {
    void Func2CC1A0(int a, int b);  // sub_1402cc1a0
};
StaffGlobal2CC2D0* GetStaffGlobal2CC2D0();  // sub_1402cc2d0
void StaffCleanup364060(int a, int b);      // sub_140364060

// RTTI (vtable 0x1410e60e0) lists the nonpolymorphic Job::Helper base at
// +0x10; MenuListenerList is the shared stand-in for that prefix (list +
// state 1). A base at +0x10 behind the vfptr means the class is 16-byte
// aligned; the member that requires it is not identified yet.
class StaffRoll : public MenuListenerList {
public:
    StaffRoll();
    virtual ~StaffRoll();

private:
    void* m_unk0028;                               // +0x0028
    void* m_unk0030;                               // +0x0030
    void* m_unk0038;                               // +0x0038
    Battle::CharacterFileTable m_chara_files;      // +0x0040 (0x20B)
    void* m_unk0060;                               // +0x0060
    void* m_unk0068;                               // +0x0068
    StaffRollItemD0 m_items[0x1e];                 // +0x0070..+0x18d0 (0x1860B)
    int m_unk18d0;                                 // +0x18d0
    int m_unk18d4;                                 // +0x18d4
    void* m_unk18d8;                               // +0x18d8
    void* m_unk18e0;                               // +0x18e0
    int m_unk18e8;                                 // +0x18e8
    int m_unk18ec;                                 // +0x18ec
    void* m_unk18f0;                               // +0x18f0
    void* m_unk18f8;                               // +0x18f8
    void* m_unk1900;                               // +0x1900
    float m_width1908;                             // +0x1908 (640.0)
    float m_height190c;                            // +0x190c (viewport height)
    float m_unk1910;                               // +0x1910 (30.0)
    float m_unk1914;                               // +0x1914 (10.0)
    int m_unk1918;                                 // +0x1918
    float m_unk191c;                               // +0x191c (20.0)
    int m_unk1920;                                 // +0x1920
    MenuRefObj* m_ref1928;                         // +0x1928
    RoomPoly* m_obj1930;                           // +0x1930
    void* m_unk1938;                               // +0x1938
    void* m_unk1940;                               // +0x1940
    int m_unk1948;                                 // +0x1948
    float m_unk194c;                               // +0x194c
    int m_unk1950;                                 // +0x1950
    int m_unk1954;                                 // +0x1954
    float m_unk1958;                               // +0x1958
    Common::Message::TextDrawMulti m_sub1960;      // +0x1960
    // Unknown storage up to the next member; native ownership is unproven.
    unsigned char m_opaque1af8[0x60];             // +0x1af8..+0x1b58
    RoomPoly* m_obj1b58;                           // +0x1b58
    MenuRefObj* m_ref1b60;                         // +0x1b60
    MenuRefObj* m_ref1b68;                         // +0x1b68
    RoomPoly* m_obj1b70;                           // +0x1b70
    MenuRefObj* m_ref1b78;                         // +0x1b78
    MenuRefObj* m_ref1b80;                         // +0x1b80
    Common::SamplerManager m_sampler;              // +0x1b88
};

}  // namespace Menu
}  // namespace Game
}  // namespace XG
