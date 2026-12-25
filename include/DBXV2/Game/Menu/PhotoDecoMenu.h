#pragma once
#include "Game/Menu/OggyBaseSe.h"
#include "Game/Common/Message/TextDraw.h"
#include "render_pass_x64/Game/Common/SamplerManager.h"
#include <vector>

namespace XG {
namespace Drv { class IAction; }
namespace Eva { class IEmSpriteContainer; }
namespace Game {
namespace Sprite { class Sprite; }
namespace Menu {
class FrameList;
class PhotoButton;
class StampList;

// GUESS: all names. Where a stamp or text lies on the photo.
struct PhotoDecoPlace {
    int m_id;                              // the stamp or text, see the owner
    int m_color;                           // GUESS: only texts have it
    float m_x;
    float m_y;
    float m_scale_x;
    float m_scale_y;
    float m_rotation;
};

// A stamp, or the frame around the photo.
struct PhotoDecoPart {
    int m_is_frame;
    float m_x;
    float m_y;
    float m_scale_x;
    float m_scale_y;
    float m_rotation;
    int m_id;                              // +0x18, -1: none
    Sprite::Sprite* m_sprite;              // +0x20, owned
};
static_assert(sizeof(PhotoDecoPart) == 0x28, "stride of the parts");

// A text on the photo.
struct PhotoDecoText {
    PhotoDecoPlace m_place;                // m_id 0: none
    std::wstring m_text;                   // +0x20
    Common::Message::TextDraw m_draw;      // +0x40
};
static_assert(sizeof(PhotoDecoText) == 0x98, "stride of the texts");

struct PhotoDecoEntry {
    std::wstring m_text;
    unsigned char m_unknown20[0x10];
};
static_assert(sizeof(PhotoDecoEntry) == 0x30, "stride of the vector");

// The menu that puts a frame, stamps and texts on a photo (PHOTO.iggy). RTTI names
// Menu::OggyBaseSe as the only parent. Partial: the members that read the input, the messages
// or the unlock state of a frame or stamp are only declared. GUESS: all names.
class PhotoDecoMenu : public OggyBaseSe {
public:
    PhotoDecoMenu();                              // 0x1407a68f0, not part of this unit
    ~PhotoDecoMenu() override;                    // expanded in ??_G 0x1407a70f0
    void vf09(float elapsed) override;            // 0x1407a7a00, not part of this unit
    void vf11(Eva::EmDrawContext* ctx) override;  // 0x1407a72a0

    int IsDialogOpen();                           // 0x1407a7730
    void Show(int visible);                       // 0x1407a7780
    void UpdateButtons(float elapsed);            // 0x1407a8290

private:
    typedef void (PhotoDecoMenu::*State)(float elapsed);
    enum { kActionCount = 19, kPartCount = 11, kTextCount = 2, kOrderCount = 11 };
    enum Mode {
        kModeMenu,
        kModeFrame,
        kModeStamp,
        kModePlaceStamp,
        kModeOrder,       // chooses which stamp lies on top
        kModeText,
        kModePlaceText,
    };
    enum Kind { kKindPart = 1, kKindText = 2 };   // of the thing that is edited

    void BindPad(int pad);                        // 0x1407a8110
    void RemoveFrame();                           // 0x1407a81e0
    void StorePlace(int kind, int index);         // 0x1407a8630, from the edited place
    void LoadPlace(int kind, int index);          // 0x1407a8740, to the edited place
    void ShowMenu(int visible);                   // 0x1407a8850
    void CreateFrame();                           // 0x1407a88b0
    void MoveMenuCursor();                        // 0x1407a89a0
    void PlacePart(float elapsed);                // 0x1407a9d30, input of kModePlaceStamp
    void StateStart(float elapsed);               // 0x1407aa5b0
    void StateLoad(float elapsed);                // 0x1407aa8f0
    void StateMain(float elapsed);                // 0x1407aacf0, not part of this unit
    void sub_1407a8470();                         // writes the selected text
    void sub_1407ab070(int is_changed);           // writes the lines of the menu

    std::uintptr_t m_init1f0;                     // functions of the movie, by their names there
    std::uintptr_t m_show_menu1f8;
    std::uintptr_t m_start200;
    std::uintptr_t m_end208;
    std::uintptr_t m_move_cursor210;
    std::uintptr_t m_set_line218;
    std::uintptr_t m_add_stamp220;
    std::uintptr_t m_remove_stamp228;
    std::uintptr_t m_push_left230;
    std::uintptr_t m_push_right238;
    std::uintptr_t m_set_arrows240;
    std::uintptr_t m_lock_item248;
    std::uintptr_t m_show_order250;               // photoCursorColorChange
    std::uintptr_t m_set_frame_base258;
    State m_state260;
    Eva::IEmSpriteContainer* m_stamps270;         // sprites of the stamps
    Eva::IEmSpriteContainer* m_frame278;          // sprites of the frame
    Common::SamplerManager m_samplers280;
    Drv::IAction* m_actions298[kActionCount];
    int m_pad330;                                 // user whose pad is bound
    int m_last_mode334;                           // the Mode that B goes back to
    int m_mode338;                                // a Mode
    StampList* m_stamp_list340;                   // owned
    FrameList* m_frame_list348;                   // owned
    PhotoButton* m_button350;                     // owned
    int m_cursor358;                              // line of the menu
    int m_part35c;                                // selected part
    int m_order_part360;                          // part that blinks in kModeOrder
    int m_text364;                                // selected text
    int m_is_menu_visible368;
    float m_rotation_hold36c;                     // seconds L1 and R1 are held
    float m_scale_hold370;                        // seconds L2 and R2 are held
    unsigned char m_unknown374[4];
    PhotoDecoPart m_parts378[kPartCount];
    OggyBase* m_text_menu530;                     // owned, for kModeText
    unsigned char m_unknown538[8];
    std::vector<PhotoDecoEntry> m_entries540;
    PhotoDecoText m_texts558[kTextCount];
    int m_order688[kOrderCount];                  // parts from back to front in kModeOrder
    unsigned char m_unknown6b4[4];
    float m_blink6b8;                             // in degrees
    unsigned char m_unknown6bc[0x3c];
    PhotoDecoPlace m_place6f8;                    // the edited place
    int m_frame714;                               // the edited frame, -1: none
};
static_assert(sizeof(PhotoDecoMenu) == 0x720, "end of the members that are known, 16-aligned");
}}}  // namespace XG::Game::Menu
