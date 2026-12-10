#pragma once
#include "Game/Menu/StaffRoll.h"

namespace XG {
namespace Game {
namespace Menu {

class StaffRoll_FS {
public:
    virtual ~StaffRoll_FS();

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
