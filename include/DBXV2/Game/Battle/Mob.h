#pragma once
#include "Eva/EmRandom.h"
#include "Game/Lobby/CharaPet.h"
#include "XG/Heap.h"
#include "XG/Monitor.h"

namespace XG {
namespace Game {
namespace Battle {

class MobBase {
public:
    virtual ~MobBase() {}

protected:
    XG::Monitor m_monitor;  // +0x008 (0x28B)
};

class MobVfxOwner : public Vfx::IVfxOwner {
public:
    virtual ~MobVfxOwner() {}
    unsigned char m_pad08[0x28];  // total 0x30
};

struct MobSubA10 { ~MobSubA10(); unsigned char m_data[0x100]; };     // 0x14001f580
struct MobSubB10 { ~MobSubB10(); unsigned char m_data[0x4a0]; };     // sub_1401062f0
struct MobBadStatus { ~MobBadStatus(); unsigned char m_data[0x220]; }; // 0x140104370
struct MobSub11D0 { ~MobSub11D0(); unsigned char m_data[0x6b8]; };   // sub_1400edbe0
struct MobSub602E0 { ~MobSub602E0(); unsigned char m_data[0x18]; };  // sub_1400602e0
struct MobVec18 { ~MobVec18(); unsigned char m_data[0x18]; };        // 0x14003e8b0
struct MobSub6F480 { ~MobSub6F480(); unsigned char m_data[0x20]; };  // sub_14006f480
struct MobSub1FD0 { ~MobSub1FD0(); unsigned char m_data[0x358]; };   // sub_1400bffc0
struct MobSub577F0 { ~MobSub577F0(); unsigned char m_data[0x30]; };  // 0x1400577f0
struct MobSubC0050 { ~MobSubC0050(); unsigned char m_data[0x20]; };  // loc_1400c0050

struct MobList2840 {
    ~MobList2840() {
        Clear();
        XG::HeapFree(m_head);
    }
    void Clear();  // sub_1400e1050
    void* m_head;
    unsigned __int64 m_size;
};

struct MobSub13B0 { ~MobSub13B0(); unsigned char m_data[0x13b0]; };  // 0x14001f580
struct MobSub6430 { ~MobSub6430(); unsigned char m_data[0x248]; };   // sub_140274930

struct MobList6678 {
    ~MobList6678() {
        Clear();
        XG::HeapFree(m_head);
    }
    void Clear();  // sub_1400e1000
    void* m_head;
    unsigned __int64 m_size;
};

class Mob : public MobBase {
public:
    virtual ~Mob();

private:
    void vf15();  // 0x1400c7ac0

    unsigned char m_pad0030[0x60];      // +0x0030
    XG::Eva::EmRandom m_rand090;        // +0x0090 (0x10B)
    XG::Eva::EmRandom m_rand0a0;        // +0x00a0 (0x10B)
    unsigned char m_pad00b0[0x930];     // +0x00b0
    MobVfxOwner m_vfx9e0;               // +0x09e0 (0x30B)
    MobSubA10 m_sub_a10;                // +0x0a10 (0x100B)
    MobSubB10 m_sub_b10;                // +0x0b10 (0x4a0B)
    MobBadStatus m_bad_status;          // +0x0fb0 (0x220B)
    MobSub11D0 m_sub11d0;               // +0x11d0 (0x6b8B)
    MobSub602E0 m_sub1888;              // +0x1888 (0x18B)
    MobVec18 m_vec18a0[9];              // +0x18a0..+0x1978 (0xd8B)
    MobVec18 m_vec1978[9];              // +0x1978..+0x1a50 (0xd8B)
    unsigned char m_pad1a50[0x08];      // +0x1a50
    MobSub6F480 m_sub1a58;              // +0x1a58 (0x20B)
    unsigned char m_pad1a78[0x2b0];     // +0x1a78
    MobSub602E0 m_sub1d28;              // +0x1d28 (0x18B)
    MobSub6F480 m_sub1d40;              // +0x1d40 (0x20B)
    unsigned char m_pad1d60[0x270];     // +0x1d60
    MobSub1FD0 m_sub1fd0;               // +0x1fd0 (0x358B)
    MobSub577F0 m_sub2328;              // +0x2328 (0x30B)
    MobSubC0050 m_arr2358[14];          // +0x2358..+0x2518 (0x1c0B)
    MobSubC0050 m_arr2518[14];          // +0x2518..+0x26d8 (0x1c0B)
    unsigned char m_pad26d8[0x168];     // +0x26d8
    MobList2840 m_list2840;             // +0x2840 (0x10B)
    unsigned char m_pad2850[0x80];      // +0x2850
    MobSub13B0 m_arr28d0[3];            // +0x28d0..+0x63e0 (0x3b10B)
    unsigned char m_pad63e0[0x50];      // +0x63e0
    MobSub6430 m_sub6430;               // +0x6430 (0x248B)
    MobList6678 m_list6678;             // +0x6678 (0x10B)
};

}  // namespace Battle
}  // namespace Game
}  // namespace XG
