#pragma once
#include "Game/Menu/StaffRoll.h"

namespace XG {
namespace Game {
namespace Menu {

// The credits of the story add-on. RTTI (vtable 0x1410e62b0): the same
// Job::Helper base at +0x10 and the same members as StaffRoll, plus three ints
// after the sampler manager. GUESS: the names, as in StaffRoll.
class StaffRoll_FS : public MenuListenerList {
public:
    StaffRoll_FS();
    virtual ~StaffRoll_FS();

    void Load(int can_skip);                        // 0x140689e20
    void Update();                                  // 0x14068ac00

private:
    enum State { kState_Load, kState_Roll, kState_End };
    enum Fade { kFade_None, kFade_In, kFade_Out };

    void Draw(Job::HandlePrefix* job);              // 0x14068a840
    void DrawBackground(Eva::EmDrawContext* context);  // 0x14068ae80
    void DrawItems(Eva::EmDrawContext* context);    // 0x140689090, the code of StaffRoll's (folded)
    void ReadLines(void* file);                     // 0x140689b60
    void UpdateLoad();                              // 0x14068b910, called only
    void UpdateRoll();                              // 0x14068b180, called only

    int m_state;                                   // +0x0028
    int m_unk002c;                                 // +0x002c
    int m_is_visible;                              // +0x0030
    int m_is_skipped;                              // +0x0034, no lines any more
    int m_is_finished;                             // +0x0038
    int m_unk003c;                                 // +0x003c, selects the music
    Battle::CharacterFileTable m_chara_files;      // +0x0040 (0x20B)
    StaffRollHead* m_head;                         // +0x0060
    StaffRollLine* m_lines;                        // +0x0068
    StaffRollItemD0 m_items[0x1e];                 // +0x0070..+0x18d0 (0x1860B)
    int m_unk18d0;                                 // +0x18d0
    int m_next_line;                               // +0x18d4
    int m_unk18d8;                                 // +0x18d8
    int m_background;                              // +0x18dc, a picture of m_ref1928, from 1
    int m_background_align;                        // +0x18e0, 2: right, 3: center
    StaffRollColor m_background_color;             // +0x18e4
    int m_is_background_hidden;                    // +0x18e8
    int m_unk18ec;                                 // +0x18ec
    int m_is_background_shown;                     // +0x18f0
    float m_speed;                                 // +0x18f4
    float m_line_space;                            // +0x18f8
    int m_unk18fc;                                 // +0x18fc
    void* m_unk1900;                               // +0x1900
    float m_width1908;                             // +0x1908 (640.0)
    float m_height190c;                            // +0x190c (viewport height)
    float m_side_space;                            // +0x1910 (30.0)
    float m_top_space;                             // +0x1914 (10.0)
    int m_has_edge_fade;                           // +0x1918
    float m_edge_fade_size;                        // +0x191c (20.0)
    int m_unk1920;                                 // +0x1920
    Eva::EmTextureContainer* m_background_textures;  // +0x1928
    PopupPause* m_pause;                           // +0x1930
    void* m_unk1938;                               // +0x1938
    int m_can_skip;                                // +0x1940
    int m_was_skipped;                             // +0x1944
    int m_is_waiting;                              // +0x1948
    float m_fade_color;                            // +0x194c
    float m_fade_alpha;                            // +0x1950
    int m_fade;                                    // +0x1954
    float m_wait_time;                             // +0x1958
    Common::Message::TextDrawMulti m_text;      // +0x1960
    int m_used_slots[60];                          // +0x1a68, text entries in use
    Sprite::Sprite* m_picture;                     // +0x1b58
    Eva::IEmSpriteContainer* m_picture_sprites;    // +0x1b60
    Eva::EmTextureContainer* m_picture_textures;   // +0x1b68
    Sprite::Sprite* m_logo;                        // +0x1b70
    Eva::IEmSpriteContainer* m_logo_sprites;       // +0x1b78
    Eva::EmTextureContainer* m_logo_textures;      // +0x1b80
    Common::SamplerManager m_sampler;              // +0x1b88
    int m_unk1ba0;                                 // +0x1ba0 (100)
    int m_unk1ba4;                                 // +0x1ba4
    int m_unk1ba8;                                 // +0x1ba8
};

}  // namespace Menu
}  // namespace Game
}  // namespace XG
