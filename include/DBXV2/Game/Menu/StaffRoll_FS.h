#pragma once
#include "Game/Menu/StaffRoll.h"

namespace XG {
namespace Game {
namespace Menu {

// RTTI (vtable 0x1410e62b0): the same Job::Helper base at +0x10 and the same
// prefix as StaffRoll, plus three ints after the sampler manager.
class StaffRoll_FS : public MenuListenerList {
public:
    StaffRoll_FS();
    virtual ~StaffRoll_FS();

private:
    void* m_unk0028;                               // +0x0028
    void* m_unk0030;                               // +0x0030
    int m_unk0038;                                 // +0x0038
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
    int m_unk1ba0;                                 // +0x1ba0 (100)
    int m_unk1ba4;                                 // +0x1ba4
    int m_unk1ba8;                                 // +0x1ba8
};

}  // namespace Menu
}  // namespace Game
}  // namespace XG
