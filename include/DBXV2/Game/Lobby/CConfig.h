#pragma once
#include "Game/Lobby/CSingleton.h"

namespace XG {
namespace Game {
namespace Lobby {

// RTTI, vtable 0x1410861b0. Settings of the lobby with fixed defaults; only the
// number of characters comes from the render settings.
// GUESS: the meaning and names of all members and methods.
class CConfig : public CSingleton<CConfig> {
public:
    enum { kLodNum = 2 };

    CConfig();     // 0x1403d0da0
    void Reset();  // 0x1403d0ee0

    // Speeds of a character that a script moves, per frame. All three are folded.
    float GetWalkSpeed() const;      // 0x14017aad0 (+0x10)
    float GetRunSpeed() const;       // 0x1402cc1c0 (+0x14)
    float GetVerticalSpeed() const;  // 0x1402cc3b0 (+0x18)

    const float& GetFarClip() const;         // 0x1403d0e20
    void SetFarClip(const float& value);     // 0x1403d1190
    void SetNearClip(const float& value);    // 0x1403d11a0
    float GetUnk2c() const;                  // 0x1403d0e30 (folded with COggyPlayer::GetPositionY)
    const float& GetUnk60() const;           // 0x1403d0e40
    const float& GetUnk68() const;           // 0x1403d0e50
    const float& GetUnk64() const;           // 0x1403d0e60
    float GetNameUnk50() const;              // 0x1403d0ea0
    float GetNameUnk4c() const;              // 0x1403d0eb0
    void SetNameUnk4c(const float& value);   // 0x1403d1260
    float GetNameUnk48() const;              // 0x1403d0ec0
    const int& AreNamesShown() const;        // 0x1403d0ed0
    void SetNamesShown(const int& is_shown);  // 0x1403d11b0
    int IsLodAllowed() const;                // 0x14029dfa0 (folded)
    int sub_1403d0e70() const;               // 0x1403d0e70 GUESS: characters with full detail
    int GetCharaLimit() const;               // 0x1402d9570 (folded) +0xf8

    // Where the second or third level of detail begins. A level keeps its
    // distance to the other one: setting it moves that one where needed.
    float GetLodDistance(unsigned char level) const;          // 0x1403d0e80
    void SetLodDistance(unsigned char level, float distance);  // 0x1403d11c0

    float m_unk08;
    float m_unk0c;
    float m_unk10;
    float m_unk14;
    float m_unk18;
    float m_unk1c;
    float m_unk20;
    float m_unk24;
    float m_unk28;
    float m_unk2c;
    float m_near_clip;        // +0x30
    float m_far_clip;         // +0x34
    float m_unk38;
    float m_unk3c;
    float m_unk40;
    float m_unk44;
    float m_unk48;            // +0x48 to +0x50 are read where the names are placed
    float m_unk4c;
    float m_unk50;
    float m_unk54;
    int m_are_names_shown;    // +0x58
    unsigned int m_name_max;  // +0x5c, names drawn at once
    float m_unk60;
    float m_unk64;
    float m_unk68;
    float m_unk6c;
    unsigned short m_unk70;
    unsigned short m_unk72;
    unsigned short m_unk74;
    int m_unk78;
    int m_unk7c;              // +0x7c whether characters outside of the view are left out
    int m_unk80;              // +0x80 and those behind the map
    float m_unk84;
    float m_unk88;
    float m_unk8c;
    float m_unk90;
    float m_unk94;            // +0x94 players further away are hidden
    float m_unk98;
    float m_unk9c;
    int m_unka0;
    float m_unka4;
    int m_unka8;
    float m_unkac;
    int m_unkb0;
    float m_unkb4;
    int m_unkb8;
    float m_unkbc;
    float m_unkc0;
    float m_unkc4;
    float m_unkc8;
    float m_unkcc;
    int m_unkd0;              // +0xd0 whether the names of hidden characters are shown too
    float m_unkd4;
    float m_unkd8;
    float m_unkdc;
    int m_unke0;
    int m_unke4;
    int m_is_lod_allowed;     // +0xe8, both have to be set for
    int m_uses_lod;           // +0xec, levels of detail
    float m_lod_distances[kLodNum];  // +0xf0
    int m_chara_limit;        // +0xf8, characters drawn at once
    int m_unkfc;
    float m_unk100;           // +0x100 time between two looks at the characters to load
    unsigned int m_unk104;    // +0x104 characters that load at once
    float m_view_distance;    // +0x108
    float m_view_cosine;      // +0x10c
    unsigned int m_unk110;    // +0x110 characters that are dropped at once
    float m_unk114;           // +0x114 time until more are dropped
    int m_unk118;
    unsigned char m_unk11c;
    int m_unk120;
    int m_unk124;
    int m_unk128;
};
static_assert(sizeof(CConfig) == 0x130, "CConfig size");

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
