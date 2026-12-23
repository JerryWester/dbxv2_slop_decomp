#pragma once
#include "Eva/EmTexture.h"
#include "Game/Battle/CharacterFileTable.h"

namespace XG {
namespace Game {
namespace Battle {

// The icons of the skill effects in a figure battle (vtable 0x14111d6d8), in
// three sets of 17. GUESS: all names but that of the class.
class TtlBtlHudImage {
public:
    enum { ICON_COUNT = 17 };
    // What an effect changes, from the names of the icons.
    enum Effect {
        EFFECT_ATK,
        EFFECT_UATK,
        EFFECT_APP,
        EFFECT_DEF,
        EFFECT_HP,
        EFFECT_SUFF,
        EFFECT_UATG,
        EFFECT_SPD,
        EFFECT_SP,
    };

    TtlBtlHudImage();           // 0x14087fe50
    virtual ~TtlBtlHudImage();  // 0x14087ff40

    int IsLoaded();                            // folded: 0x14029ab30
    void* GetEffectIcon(int effect, int is_up);  // 0x140880090, from the set "_e"
    void* GetIcon(int set, int icon);          // 0x140880150, from "_p" (0) or "_c"
    void Load();                               // 0x140880180
    void Unload();                             // 0x140880280
    void CreateTextures();                     // 0x140880290

private:
    enum { FILE_P, FILE_C, FILE_E, FILE_COUNT = 15 };

    void Release();  // 0x14087ffc0
    void CreateSet(int file, const char* suffix, Eva::EmTexture** textures);  // 0x140880300

    CharacterFileTable m_files08;
    Eva::EmTexture* m_icons_p28[ICON_COUNT];
    Eva::EmTexture* m_icons_cb0[ICON_COUNT];
    Eva::EmTexture* m_icons_e138[ICON_COUNT];
};
static_assert(sizeof(TtlBtlHudImage) == 0x1c0, "member size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
