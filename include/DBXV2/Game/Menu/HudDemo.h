#pragma once
#include "Eva/EmMath.h"
#include "Game/Battle/CharacterFileTable.h"
#include "Game/Battle/HudText.h"
#include "Job/Helper.h"
#include "XG/Monitor.h"

namespace XG {
namespace Eva {
class EmTextureContainer;
class IEmSpriteContainer;
}  // namespace Eva
namespace Game {
namespace Sprite { class Sprite; }
namespace Menu {

// The panel of a cutscene or a battle event: a text, and the year ("YEAR.ems")
// in which the scene takes place. Name from the RTTI of its job functor.
// GUESS: all member names and what the unread functions do.
class HudDemo : public Job::Helper {
public:
    HudDemo();   // 0x140534480
    ~HudDemo();  // 0x1405345e0, not read

    void sub_140534630(int is_updated, int is_drawn);  // starts the two jobs
    void sub_1405346c0();                              // draws the sprites
    void sub_1405348c0();                              // releases sprites and files
    void sub_140534950(const char* directory, const char* name, const char* prefix);  // requests the files
    int sub_140534df0();                               // whether they are loaded; creates the sprites
    void sub_140534fa0();                              // not read; called before the destructor
    void sub_140534fb0(const char* name, int value1, int value2);  // not read; shows a text
    void sub_140535420(int year, int is_second_kind);  // shows a year, 1000 for an unknown one
    void sub_1405355d0();                              // hides the text
    void sub_140535600();                              // stops and hides the year

private:
    enum { FILE_SPRITE = 0, FILE_TEXTURE = 1, FILE_MESSAGE = 2, FILE_COUNT = 3 };
    enum { SPRITE_BACK = 0, SPRITE_DIGIT = 1, SPRITE_PLACE = 4, SPRITE_COUNT = 5, DIGIT_COUNT = 3 };

    // Where the digits are, taken from a node of the sprite at SPRITE_PLACE.
    struct Place {
        Place();
        void Reset();
        Eva::EmVector m_position00;
        float m_alpha10;
        Eva::EmVector m_scale20;
        Eva::EmVector m_trans_scale30;
    };

    void UpdateJob(Job::HandlePrefix* job);  // 0x140535990, section 0x13
    void DrawJob(Job::HandlePrefix* job);    // 0x1405356a0, not read, section 0x17

    int m_is_started18;                      // +0x18
    Sprite::Sprite* m_sprites20[SPRITE_COUNT];  // +0x20
    int m_nodes48[SPRITE_COUNT];             // +0x48
    Battle::CharacterFileTable m_files60;    // +0x60
    Eva::IEmSpriteContainer* m_container80;  // +0x80
    Eva::EmTextureContainer* m_textures88;   // +0x88
    Place m_place90;                         // +0x90
    float m_digitsd0[DIGIT_COUNT];           // +0xd0, the last one first
    Battle::HudText m_texte0;                // +0xe0
    Monitor m_monitor150;                    // +0x150
};
static_assert(sizeof(HudDemo) == 0x180, "allocated by Demo::Caption");

}  // namespace Menu
}  // namespace Game
}  // namespace XG
