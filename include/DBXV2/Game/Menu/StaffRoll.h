#pragma once
#include "Game/Battle/CharacterFileTable.h"
#include "Game/Common/SamplerManager.h"
#include "Game/Menu/Main.h"
#include "Game/Menu/RoomControl.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Menu {

struct StaffRollItemD0 {
    ~StaffRollItemD0();  // sub_140686900
    unsigned char m_data[0xd0];
};

struct StaffSub1960 {
    void Func2CCD60();  // sub_1402ccd60
    void Func2CB4B0();  // sub_1402cb4b0
    ~StaffSub1960();    // sub_1402ca640
    unsigned char m_data[0x1f8];
};

struct StaffGlobal2CC2D0 {
    void Func2CC1A0(int a, int b);  // sub_1402cc1a0
};
StaffGlobal2CC2D0* GetStaffGlobal2CC2D0();  // sub_1402cc2d0
void StaffCleanup364060(int a, int b);      // sub_140364060

class StaffRoll {
public:
    virtual ~StaffRoll();

private:
    unsigned char m_pad0008[0x08];                 // +0x0008
    MenuListenerList m_listener_list;              // +0x0010 (0x18B)
    unsigned char m_pad0028[0x18];                 // +0x0028
    Battle::CharacterFileTable m_chara_files;      // +0x0040 (0x20B)
    unsigned char m_pad0060[0x10];                 // +0x0060
    StaffRollItemD0 m_items[0x1e];                 // +0x0070..+0x18d0 (0x1860B)
    unsigned char m_pad18d0[0x58];                 // +0x18d0
    MenuRefObj* m_ref1928;                         // +0x1928
    RoomPoly* m_obj1930;                           // +0x1930
    unsigned char m_pad1938[0x28];                 // +0x1938
    StaffSub1960 m_sub1960;                        // +0x1960 (0x1f8B)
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
