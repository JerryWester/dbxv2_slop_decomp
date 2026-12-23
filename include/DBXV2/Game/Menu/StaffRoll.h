#pragma once
#include "Game/Common/Message/TextDrawMulti.h"
#include "Game/Battle/CharacterFileTable.h"
#include "Game/Common/SamplerManager.h"
#include "Game/Menu/Main.h"
#include "Game/Menu/RoomControl.h"
#include "Game/Sprite/Sprite.h"
#include "XG/Heap.h"

namespace XG {
namespace Eva { class EmDrawContext; class EmTextureContainer; class IEmSpriteContainer; }
namespace Game {
namespace Menu {
class PopupPause;

// The credits file: a head with the number of lines, and the lines.
struct StaffRollHead {
    int m_unknown00;
    int m_num;         // +0x04
    int m_speed;       // +0x08, in 1/10000
    int m_line_space;  // +0x0c, in 1/10000
};
struct StaffRollLine {
    int m_id;
    std::wstring m_left;   // +0x08
    std::wstring m_right;  // +0x28
    int m_kind;            // +0x48, a StaffRollItem::Kind
    int m_option;          // +0x4c, depends on the kind
    int m_value;           // +0x50, size in percent, or the number of a picture
};
static_assert(sizeof(StaffRollLine) == 0x58, "StaffRollLine");

// A packed color whose alpha is read as a byte. GUESS: name.
union StaffRollColor {
    unsigned int value;  // 0xAARRGGBB
    struct {
        unsigned char b, g, r, a;
    };
    void SetA(unsigned int v) {
        value = (value & 0x00ffffff) | (v << 24);
    }
};

// A line on the screen. Two texts, or a picture. GUESS: names.
struct alignas(16) StaffRollItemD0 {
    enum Kind { kKind_Text = 3, kKind_Picture = 4, kKind_Logo = 5 };
    enum Option { kOption_Center = 1, kOption_TwoRows = 2, kOption_CenterSized = 3 };  // of a text

    StaffRollItemD0();   // sub_140686680
    ~StaffRollItemD0();  // sub_140686900

    int m_id;
    int m_kind;                            // +0x04
    int m_option;                          // +0x08
    int m_value;                           // +0x0c
    Common::Message::TextParam m_left;     // +0x10
    Common::Message::TextParam m_right;    // +0x58
    int m_left_slot;                       // +0xa0, of the text entries, -1 for none
    int m_right_slot;                      // +0xa4
    Eva::EmVector m_position;              // +0xb0
    int m_is_last;                         // +0xc0
};
static_assert(sizeof(StaffRollItemD0) == 0xd0, "StaffRollItemD0");

void StaffCleanup364060(int a, int b);      // sub_140364060

// RTTI (vtable 0x1410e60e0) lists the nonpolymorphic Job::Helper base at
// +0x10; MenuListenerList is the shared stand-in for that prefix (list +
// state 1). A base at +0x10 behind the vfptr means the class is 16-byte
// aligned; the member that requires it is not identified yet.
class StaffRoll : public MenuListenerList {
public:
    StaffRoll();
    virtual ~StaffRoll();

    void Update();                                  // 0x140687c30

private:
    enum State { kState_Load, kState_Roll, kState_End };
    enum Fade { kFade_None, kFade_In, kFade_Out };

    void Draw(Job::HandlePrefix* job);              // 0x140687860
    void DrawBackground(Eva::EmDrawContext* context);  // 0x140687ec0
    void DrawItems(Eva::EmDrawContext* context);    // 0x140689090
    void UpdateLoad();                              // 0x140688850
    void UpdateRoll();                              // 0x140688110, called only
    void ReadLines(const void* file);               // 0x140686b50, called only

    // GUESS: a free text entry, or -1.
    int TakeSlot() {
        for (int i = 0; i < 60; ++i) {
            if (!m_used_slots[i]) {
                m_used_slots[i] = 1;
                return i;
            }
        }
        return -1;
    }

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
    int m_unk18f4;                                 // +0x18f4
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
};

}  // namespace Menu
}  // namespace Game
}  // namespace XG
