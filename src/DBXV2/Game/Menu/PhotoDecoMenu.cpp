#include "XG/Heap.h"
#include "Game/Menu/PhotoDecoMenu.h"
#include "Drv/Action.h"
#include "Drv/ActionMap.h"
#include "Drv/Drv.h"
#include "Eva/EmSprite.h"
#include "Eva/IEmSpriteAction.h"
#include "Eva/IEmSpriteContainer.h"
#include "Eva/IEmSpriteNode.h"
#include "Game/Common/FrameTiming.h"
#include "Game/Common/InputMgr.h"
#include "Game/Common/KeyboardSystem.h"
#include "Game/Common/Pad/CSystem.h"
#include "Game/Menu/FrameList.h"
#include "Game/Menu/PhotoButton.h"
#include "Game/Menu/StampList.h"
#include "Game/Sprite/Sprite.h"
#include <algorithm>
#include <cmath>
#include <cwchar>
#include <string>

// Drv.h pulls in the Windows headers, which define these.
#undef interface
#undef min
#undef max

namespace std {
extern template basic_string<wchar_t>& basic_string<wchar_t>::assign(const wchar_t*);  // 0x140158980
}

namespace XG { namespace Game {
namespace Common { unsigned int FormatString(wchar_t* output, unsigned int count, const wchar_t* format, ...); }
namespace Menu {
extern Common::InputMgr* g_141568158;

// GUESS: names. The part of the record of a stamp that is read here; StampList has another view.
struct PhotoStampRecord {
    unsigned char unknown00[0x0c];
    float min_scale;
    float max_scale;
};
class PhotoStampTable {
public:
    const PhotoStampRecord* GetRecord(int id);  // 0x1407a0c80
};

// GUESS: names. Photo data singleton.
class PhotoData {
public:
    PhotoStampTable* GetStampTable();                  // 0x1407b2150
    Eva::EmTextureContainer* GetStampTextures();       // folded: 0x14024cc90
    const Eva::EMS_HEADER* GetFrameSprites(int kind);  // 0x1407b2060
    Eva::EmTextureContainer* GetFrameTextures();       // 0x1407b21f0
    int RequestFrame(int frame);                       // 0x1407b2970
    int IsFrameLoaded();                               // folded: 0x140155e70
};
extern PhotoData* g_141580fd0;
void sub_14066d890(OggyBase* self, int first, int second, int third);

namespace {
enum { kStampSprites = 5, kFrameSprites = 7 };  // files of PhotoData

// GUESS: names. Buttons of the pad and scan codes of the keys.
enum Button {
    kButtonUp = 0x1000,
    kButtonDown = 0x2000,
    kButtonA = 0x10000,
    kButtonB = 0x20000,
    kButtonX = 0x40000,
    kButtonL1 = 0x100000,
    kButtonR1 = 0x200000,
    kButtonSelect = 0x400000,
    kButtonL2 = 0x4000000,
    kButtonR2 = 0x8000000,
};
enum Key {
    kKeyBack = 0x0e,
    kKeyW = 0x11,
    kKeyEnter = 0x1c,
    kKeyA = 0x1e,
    kKeyS = 0x1f,
    kKeyD = 0x20,
    kKeyX = 0x2d,
    kKeySpace = 0x39,
    kKeyUp = 0xc8,
    kKeyLeft = 0xcb,
    kKeyRight = 0xcd,
    kKeyDown = 0xd0,
};
const char* s_action_map = "PhotoDecoMenu";
const char* s_action_names[19] = {"UP_DOWN", "LEFT_RIGHT", "ROTATE", "A",    "B",     "X",      "Y",  "L1", "L2", "R1",
                                  "R2",      "UP",         "DOWN",   "LEFT", "RIGHT", "START", "SELECT", "L3", "R3"};
// Entries 3 and 4 follow the confirm and cancel buttons of the system.
int s_action_buttons[19] = {-1,       -1,       -1,     0x10000, 0x20000, 0x40000, 0x80000,  0x100000, 0x4000000, 0x200000,
                            0x8000000, 0x1000, 0x2000, 0x4000,  0x8000,  0x800000, 0x400000, 0x1000000, 0x2000000};
const Drv::ActionType kActionTypes[19] = {Drv::ActionType(3), Drv::ActionType(2), Drv::ActionType(5)};

// GUESS: name. 32-byte argument of a movie function.
struct PhotoDecoUiValue {
    int type;
    int unknown04;
    void* unknown08;
    union {
        double number;
        const wchar_t* text;
    };
    int length;
};

inline void CallMovie(Common::OggyUiPrefix* ui, std::uintptr_t function) {
    ui->interface->set_member(ui, function, nullptr, 0, nullptr);
}
}  // namespace

PhotoDecoMenu::~PhotoDecoMenu() {
    Battle::ReleaseCharacterFiles(&m_char_files);
    if (m_stamp_list340 != nullptr) {
        delete m_stamp_list340;
        m_stamp_list340 = nullptr;
    }
    if (m_frame_list348 != nullptr) {
        delete m_frame_list348;
        m_frame_list348 = nullptr;
    }
    if (m_button350 != nullptr) {
        delete m_button350;
        m_button350 = nullptr;
    }
    if (m_text_menu530 != nullptr) {
        delete m_text_menu530;
        m_text_menu530 = nullptr;
    }
    Drv::DeleteActionMap(s_action_map);
    for (int i = 0; i < kPartCount; ++i) {
        if (m_parts378[i].m_sprite != nullptr) {
            delete m_parts378[i].m_sprite;
            m_parts378[i].m_sprite = nullptr;
        }
    }
    if (m_stamps270 != nullptr) {
        m_stamps270->Uninstantiate();
        m_stamps270 = nullptr;
    }
    if (m_frame278 != nullptr) {
        m_frame278->Uninstantiate();
        m_frame278 = nullptr;
    }
    m_samplers280.Finalize();
}

void PhotoDecoMenu::vf11(Eva::EmDrawContext* ctx) {
    if (!HasStateMask(1) || m_state260 != &PhotoDecoMenu::StateMain) {
        return;
    }
    for (int i = 0; i < kPartCount; ++i) {
        const int part = m_mode338 == kModeOrder ? m_order688[i] : i;
        if (part < 0 || part >= kPartCount || m_parts378[part].m_sprite == nullptr) {
            continue;
        }
        if (m_parts378[part].m_id == -1) {
            m_parts378[part].m_sprite->SetVisible(0);
            m_parts378[part].m_sprite->SetPaused(1);
            continue;
        }
        Eva::EmVector position;  // the depth is never set
        position.x = 0.0f;
        position.y = 0.0f;
        if (m_parts378[part].m_is_frame == 0) {
            position.x = m_parts378[part].m_x;
            position.y = m_parts378[part].m_y;
        }
        float scale_x = m_parts378[part].m_scale_x;
        float scale_y = m_parts378[part].m_scale_y;
        if (m_parts378[part].m_is_frame == 0) {
            scale_x *= 1.0f / 3.0f;
            scale_y *= 1.0f / 3.0f;
        }
        float alpha = 1.0f;
        if (m_mode338 == kModeOrder && m_order_part360 == part && m_parts378[part].m_is_frame == 0) {
            alpha = cosf(m_blink6b8 * 0.0174532924f) * 0.2f + 0.8f;
        }
        if (Common::GetRenderFrameRate() <= 30.0f) {
            for (int control = 0; control < 9; ++control) {
                if (static_cast<Eva::IEmSpriteNode*>(m_parts378[part].m_sprite->GetNode(0))
                        ->GetAction()->GetControl(control)->IsActive()) {
                    static_cast<Eva::IEmSpriteNode*>(m_parts378[part].m_sprite->GetNode(0))
                        ->GetAction()->GetControl(control)->SetStepFloat(0.5f);
                }
            }
        }
        Eva::EmSpriteControl::s_lock_step_size = true;
        m_parts378[part].m_sprite->DrawSimple(0, -1.0f, &position.x, alpha, m_parts378[part].m_rotation, scale_x, scale_y,
                                              0.0f, 0.0f, ctx, static_cast<float>(m_parts378[part].m_id), -1.0f, -1.0f,
                                              nullptr, 0);
        m_parts378[part].m_sprite->SetVisible(1);
        m_parts378[part].m_sprite->SetPaused(0);
        Eva::EmSpriteControl::s_lock_step_size = false;
    }
    for (int i = 0; i < kTextCount; ++i) {
        if (m_texts558[i].m_place.m_id != 0) {
            m_texts558[i].m_draw.CallCb690(reinterpret_cast<std::uintptr_t>(ctx));
        }
    }
    if (m_is_menu_visible368) {
        if (m_mode338 != kModePlaceStamp && m_mode338 != kModePlaceText) {
            OggyBase::vf11(ctx);
        }
        m_button350->vf11(ctx);
    }
    switch (m_mode338) {
    case kModeFrame:
        m_frame_list348->vf11(ctx);
        break;
    case kModeStamp:
        m_stamp_list340->vf11(ctx);
        break;
    case kModeText:
        m_text_menu530->vf11(ctx);
        break;
    }
}

int PhotoDecoMenu::IsDialogOpen() {
    int is_open = 0;
    if (m_frame_list348 != nullptr) {
        is_open = m_frame_list348->IsDialogOpen();
    }
    if (m_stamp_list340 != nullptr) {
        // StampList has the same members and its function is folded with the one of FrameList.
        is_open |= reinterpret_cast<FrameList*>(m_stamp_list340)->IsDialogOpen();
    }
    return is_open;
}

// Expanded in Show, called in PlacePart.
inline void PhotoDecoMenu::StorePlace(int kind, int index) {
    if (kind == kKindPart) {
        if (index >= 0 && index < kPartCount) {
            if (m_parts378[index].m_is_frame != 0) {
                m_frame714 = m_place6f8.m_id;
            } else {
                m_parts378[index].m_id = m_place6f8.m_id;
            }
            m_parts378[index].m_x = m_place6f8.m_x;
            m_parts378[index].m_y = m_place6f8.m_y;
            m_parts378[index].m_scale_x = m_place6f8.m_scale_x;
            m_parts378[index].m_scale_y = m_place6f8.m_scale_y;
            m_parts378[index].m_rotation = m_place6f8.m_rotation;
        }
    } else if (index >= 0 && index < kTextCount) {
        m_texts558[index].m_place.m_id = m_place6f8.m_id;
        m_texts558[index].m_place.m_color = m_place6f8.m_color;
        m_texts558[index].m_place.m_x = m_place6f8.m_x;
        m_texts558[index].m_place.m_y = m_place6f8.m_y;
        m_texts558[index].m_place.m_scale_x = m_place6f8.m_scale_x;
        m_texts558[index].m_place.m_scale_y = m_place6f8.m_scale_y;
        m_texts558[index].m_place.m_rotation = m_place6f8.m_rotation;
    }
}

void PhotoDecoMenu::Show(int visible) {
    SetStateMask(1, visible);
    if (m_mode338 == kModeFrame || m_mode338 == kModeStamp || m_mode338 == kModePlaceStamp) {
        StorePlace(kKindPart, m_part35c);
        if (m_mode338 == kModeFrame && g_141580fd0->RequestFrame(m_frame714)) {
            RemoveFrame();
            if (g_141580fd0->IsFrameLoaded()) {
                CreateFrame();
            }
        }
    }
    if (m_mode338 == kModeText || m_mode338 == kModePlaceText) {
        StorePlace(kKindText, m_text364);
        if (m_texts558[m_text364].m_place.m_id != 0) {
            sub_1407a8470();
            m_texts558[m_text364].m_draw.SetHtmlText(m_texts558[m_text364].m_text.c_str());
        }
    }
    if (m_mode338 == kModeOrder) {
        PhotoDecoUiValue value;
        value.type = 4;
        value.number = 0.0;
        m_ui40->interface->set_member(m_ui40, m_show_order250, nullptr, 1, &value);
    }
    m_cursor358 = 0;
    m_mode338 = kModeMenu;
    if (m_ui40 != nullptr) {
        sub_1407ab070(1);
        if (visible == 1) {
            CallMovie(m_ui40, m_start200);
        } else {
            CallMovie(m_ui40, m_end208);
        }
    }
}

void PhotoDecoMenu::BindPad(int pad) {
    Drv::DeleteActionMap(s_action_map);
    Drv::IActionMap& map = Drv::CreateActionMap(s_action_map);
    for (int i = 0; i < kActionCount; ++i) {
        Drv::IAction* action = &map.Create(s_action_names[i]);
        const int button = s_action_buttons[i];
        const Drv::ActionType type = kActionTypes[i];
        m_actions298[i] = action;
        m_actions298[i]->BindKey(type, pad, button);
    }
    m_pad330 = pad;
}

void PhotoDecoMenu::RemoveFrame() {
    int part = 0;
    for (int i = 0; i < kPartCount; ++i) {
        if (m_parts378[i].m_is_frame != 0) {
            part = i;
            break;
        }
    }
    m_parts378[part].m_sprite->SetPaused(1);
    m_parts378[part].m_sprite->SetVisible(0);
    m_parts378[part].m_sprite->Bind(nullptr, nullptr);
    m_parts378[part].m_id = -1;
    if (m_frame278 != nullptr) {
        m_frame278->Uninstantiate();
        m_frame278 = nullptr;
    }
}

void PhotoDecoMenu::UpdateButtons(float elapsed) {
    if (m_button350 != nullptr) {
        m_button350->sub_1407a33a0(0);
        m_button350->vf09(elapsed);
    }
}

void PhotoDecoMenu::LoadPlace(int kind, int index) {
    if (kind == kKindPart) {
        if (index >= 0 && index < kPartCount) {
            m_place6f8.m_id = m_parts378[index].m_is_frame != 0 ? m_frame714 : m_parts378[index].m_id;
            m_place6f8.m_x = m_parts378[index].m_x;
            m_place6f8.m_y = m_parts378[index].m_y;
            m_place6f8.m_scale_x = m_parts378[index].m_scale_x;
            m_place6f8.m_scale_y = m_parts378[index].m_scale_y;
            m_place6f8.m_rotation = m_parts378[index].m_rotation;
        }
    } else if (index >= 0 && index < kTextCount) {
        m_place6f8.m_id = m_texts558[index].m_place.m_id;
        m_place6f8.m_color = m_texts558[index].m_place.m_color;
        m_place6f8.m_x = m_texts558[index].m_place.m_x;
        m_place6f8.m_y = m_texts558[index].m_place.m_y;
        m_place6f8.m_scale_x = m_texts558[index].m_place.m_scale_x;
        m_place6f8.m_scale_y = m_texts558[index].m_place.m_scale_y;
        m_place6f8.m_rotation = m_texts558[index].m_place.m_rotation;
    }
}

void PhotoDecoMenu::ShowMenu(int visible) {
    m_is_menu_visible368 = visible;
    PhotoDecoUiValue value;
    value.type = 4;
    value.number = visible != 0;
    m_ui40->interface->set_member(m_ui40, m_show_menu1f8, nullptr, 1, &value);
}

void PhotoDecoMenu::CreateFrame() {
    int part = 0;
    for (int i = 0; i < kPartCount; ++i) {
        if (m_parts378[i].m_is_frame != 0) {
            part = i;
            break;
        }
    }
    if (m_frame714 == -1) {
        m_parts378[part].m_id = -1;
        return;
    }
    const Eva::EMS_HEADER* sprites = g_141580fd0->GetFrameSprites(kFrameSprites);
    if (sprites != nullptr) {
        Eva::EmTextureContainer* textures = g_141580fd0->GetFrameTextures();
        m_frame278 = Eva::IEmSpriteContainer::Instantiate(nullptr, -1, nullptr, sprites, textures);
        m_parts378[part].m_sprite->Bind(m_frame278, textures);
        m_parts378[part].m_id = 0;
    }
}

void PhotoDecoMenu::MoveMenuCursor() {
    const int count = m_mode338 == kModeOrder ? 11 : 13;
    m_actions298[0]->GetAnalog();  // the results are not used
    m_actions298[0]->GetRepeat();
    m_actions298[11]->GetDown();
    m_actions298[12]->GetDown();
    const int last = m_cursor358;
    const int is_up = Common::Pad::IsRepeated(kButtonUp) || Common::Keyboard::IsPressed(kKeyW) ||
                      Common::Keyboard::IsPressed(kKeyUp);
    const int is_down = Common::Pad::IsRepeated(kButtonDown) || Common::Keyboard::IsPressed(kKeyS) ||
                        Common::Keyboard::IsPressed(kKeyDown);
    if (is_up) {
        --m_cursor358;
    }
    if (is_down) {
        ++m_cursor358;
    }
    if (m_cursor358 < 0) {
        m_cursor358 = count - 1;
    } else if (m_cursor358 >= count) {
        m_cursor358 = 0;
    }
    PhotoDecoUiValue value;
    value.type = 4;
    value.number = m_cursor358;
    m_ui40->interface->set_member(m_ui40, m_move_cursor210, nullptr, 1, &value);
    if (last != m_cursor358) {
        PlayIndexedMenuSound(3);
    }
}

void PhotoDecoMenu::PlacePart(float elapsed) {
    if (m_part35c < 0 || m_part35c >= kPartCount || m_parts378[m_part35c].m_is_frame == 1) {
        m_mode338 = kModeMenu;
        return;
    }
    if (Common::Pad::IsPressed(kButtonSelect) || Common::Keyboard::IsPressed(kKeySpace)) {
        ShowMenu(m_is_menu_visible368 == 0);
    }

    // Both buttons held for half a second: back to the original rotation.
    if ((Common::Pad::IsHeld(kButtonL1) && Common::Pad::IsHeld(kButtonR1)) ||
        (Common::Keyboard::IsHeld(kKeyLeft) && Common::Keyboard::IsHeld(kKeyRight))) {
        if (m_rotation_hold36c <= 0.0f) {
            m_rotation_hold36c = elapsed;
        } else {
            m_rotation_hold36c += elapsed;
            if (m_rotation_hold36c >= 0.5f) {
                m_parts378[m_part35c].m_rotation = 0.0f;
            }
        }
        return;
    }
    if ((m_rotation_hold36c > 0.0f && m_rotation_hold36c < 0.5f) || m_rotation_hold36c >= 1.0f) {
        m_rotation_hold36c = 0.0f;
    } else if (m_rotation_hold36c >= 0.5f && m_rotation_hold36c < 1.0f) {
        m_rotation_hold36c += elapsed;
        return;
    }

    // The same for the scale.
    if ((Common::Pad::IsHeld(kButtonL2) && Common::Pad::IsHeld(kButtonR2)) ||
        (Common::Keyboard::IsHeld(kKeyUp) && Common::Keyboard::IsHeld(kKeyDown))) {
        if (m_scale_hold370 <= 0.0f) {
            m_scale_hold370 = elapsed;
        } else {
            m_scale_hold370 += elapsed;
            if (m_scale_hold370 >= 0.5f) {
                m_parts378[m_part35c].m_scale_x = 1.0f;
                m_parts378[m_part35c].m_scale_y = 1.0f;
            }
        }
        return;
    }
    if ((m_scale_hold370 > 0.0f && m_scale_hold370 < 0.5f) || m_scale_hold370 >= 1.0f) {
        m_scale_hold370 = 0.0f;
    } else if (m_scale_hold370 >= 0.5f && m_scale_hold370 < 1.0f) {
        m_scale_hold370 += elapsed;
        return;
    }

    if (Common::Pad::IsPressed(kButtonA) || Common::Keyboard::IsPressed(kKeyEnter)) {
        PlayIndexedMenuSound(0);
        if (!m_is_menu_visible368) {
            ShowMenu(1);
        }
        m_last_mode334 = m_mode338;
        m_mode338 = kModeMenu;
    } else if (Common::Pad::IsPressed(kButtonB) || Common::Keyboard::IsPressed(kKeyBack)) {
        PlayIndexedMenuSound(1);
        if (m_last_mode334 == kModeStamp) {
            m_stamp_list340->Show(1);
            if (m_parts378[m_part35c].m_id != -1) {
                m_stamp_list340->Select(m_parts378[m_part35c].m_id);
            }
        } else {
            StorePlace(kKindPart, m_part35c);
        }
        if (!m_is_menu_visible368) {
            ShowMenu(1);
        }
        const int mode = m_last_mode334;
        m_last_mode334 = m_mode338;
        m_mode338 = mode;
    } else if (m_part35c >= 0 && m_part35c < kPartCount && m_parts378[m_part35c].m_is_frame == 0) {
        float x = 0.0f;
        float y = 0.0f;
        if (g_141568158->GetControlType() == 2) {  // the keyboard
            if (Common::Keyboard::IsHeld(kKeyA)) {
                x = -1.0f;
            } else if (Common::Keyboard::IsHeld(kKeyD)) {
                x = 1.0f;
            }
            if (Common::Keyboard::IsHeld(kKeyW)) {
                y = 1.0f;
            } else if (Common::Keyboard::IsHeld(kKeyS)) {
                y = -1.0f;
            }
        } else {
            x = fabsf(Common::Pad::GetInput().left_x) >= 0.2f ? Common::Pad::GetInput().left_x : 0.0f;
            y = fabsf(Common::Pad::GetInput().left_y) >= 0.2f ? Common::Pad::GetInput().left_y : 0.0f;
        }
        m_parts378[m_part35c].m_x += x * 10.0f;
        m_parts378[m_part35c].m_y -= y * 10.0f;
        if (y > 0.0f) {
            m_parts378[m_part35c].m_y -= 1.0f;
        } else if (y < 0.0f) {
            m_parts378[m_part35c].m_y += 1.0f;
        } else if (x < 0.0f) {
            m_parts378[m_part35c].m_x -= 1.0f;
        } else if (x > 0.0f) {
            m_parts378[m_part35c].m_x += 1.0f;
        }
        m_parts378[m_part35c].m_rotation +=
            Common::Pad::IsHeld(kButtonL1) || Common::Keyboard::IsHeld(kKeyLeft) ? -1.0f : 0.0f;
        m_parts378[m_part35c].m_rotation +=
            Common::Pad::IsHeld(kButtonR1) || Common::Keyboard::IsHeld(kKeyRight) ? 1.0f : 0.0f;
        m_parts378[m_part35c].m_scale_x +=
            Common::Pad::IsHeld(kButtonL2) || Common::Keyboard::IsHeld(kKeyUp) ? 0.01f : 0.0f;
        m_parts378[m_part35c].m_scale_y +=
            Common::Pad::IsHeld(kButtonL2) || Common::Keyboard::IsHeld(kKeyUp) ? 0.01f : 0.0f;
        m_parts378[m_part35c].m_scale_x +=
            Common::Pad::IsHeld(kButtonR2) || Common::Keyboard::IsHeld(kKeyDown) ? -0.01f : 0.0f;
        m_parts378[m_part35c].m_scale_y +=
            Common::Pad::IsHeld(kButtonR2) || Common::Keyboard::IsHeld(kKeyDown) ? -0.01f : 0.0f;
        m_parts378[m_part35c].m_x = std::max(0.0f, std::min(m_parts378[m_part35c].m_x, 1280.0f));
        m_parts378[m_part35c].m_y = std::max(0.0f, std::min(m_parts378[m_part35c].m_y, 720.0f));
        const float low = g_141580fd0->GetStampTable()->GetRecord(m_parts378[m_part35c].m_id)->min_scale;
        const float high = g_141580fd0->GetStampTable()->GetRecord(m_parts378[m_part35c].m_id)->max_scale;
        m_parts378[m_part35c].m_scale_x = std::max(std::min(m_parts378[m_part35c].m_scale_x, high), low);
        m_parts378[m_part35c].m_scale_y = std::max(std::min(m_parts378[m_part35c].m_scale_y, high), low);
        if (Common::Pad::IsHeld(kButtonX) || Common::Keyboard::IsHeld(kKeyX)) {
            PlayIndexedMenuSound(0);
            m_parts378[m_part35c].m_rotation = 0.0f;
            m_parts378[m_part35c].m_scale_x = 1.0f;
            m_parts378[m_part35c].m_scale_y = 1.0f;
            m_parts378[m_part35c].m_x = 640.0f;
            m_parts378[m_part35c].m_y = 360.0f;
        }
    }
}

void PhotoDecoMenu::StateStart(float elapsed) {
    if (m_ui40 == nullptr) {
        return;
    }
    for (unsigned int i = 0; i < 13; ++i) {
        std::wstring format;
        format.assign(L"-");
        std::wstring line;
        wchar_t text[32];
        Common::FormatString(text, 32, format.c_str(), i);
        line += text;
        PhotoDecoUiValue values[3];
        values[0].type = 4;
        values[0].number = i;
        values[1].type = 6;
        values[1].text = line.c_str();
        values[1].length = static_cast<int>(std::wcslen(line.c_str()));
        values[2].type = 4;
        values[2].number = 0.0;
        m_ui40->interface->set_member(m_ui40, m_set_line218, nullptr, 3, values);
    }
    {
        // As ShowMenu(1), which stands in place here; PlacePart calls it.
        m_is_menu_visible368 = 1;
        PhotoDecoUiValue value;
        value.type = 4;
        value.number = 1.0;
        m_ui40->interface->set_member(m_ui40, m_show_menu1f8, nullptr, 1, &value);
    }
    PhotoDecoUiValue value;
    value.type = 4;
    value.number = 0.0;
    m_ui40->interface->set_member(m_ui40, m_show_order250, nullptr, 1, &value);
    CallMovie(m_ui40, m_start200);
    m_state260 = &PhotoDecoMenu::StateMain;
}

void PhotoDecoMenu::StateLoad(float elapsed) {
    if (!Battle::AreCharacterFilesReady(&m_char_files)) {
        return;
    }
    if (m_ui40 == nullptr) {
        if (!OggyBase::vf07()) {
            return;
        }
        OggyBase::vf08(1, -1, -1);
        sub_14066d890(this, 3, 0, 0);
        m_init1f0 = m_ui40->interface->lookup(m_ui40, "photoUiInit");
        m_show_menu1f8 = m_ui40->interface->lookup(m_ui40, "photoUiVisible");
        m_start200 = m_ui40->interface->lookup(m_ui40, "photoUiStart");
        m_end208 = m_ui40->interface->lookup(m_ui40, "photoUiEnd");
        m_move_cursor210 = m_ui40->interface->lookup(m_ui40, "photoCursorMove");
        m_set_line218 = m_ui40->interface->lookup(m_ui40, "photoSetObjName");
        m_add_stamp220 = m_ui40->interface->lookup(m_ui40, "photoAddStamp");
        m_remove_stamp228 = m_ui40->interface->lookup(m_ui40, "photoRemoveStamp");
        m_push_left230 = m_ui40->interface->lookup(m_ui40, "photoPushLcursor");
        m_push_right238 = m_ui40->interface->lookup(m_ui40, "photoPushRcursor");
        m_set_arrows240 = m_ui40->interface->lookup(m_ui40, "photoSetLRcursorState");
        m_lock_item248 = m_ui40->interface->lookup(m_ui40, "photoItemLock");
        m_show_order250 = m_ui40->interface->lookup(m_ui40, "photoCursorColorChange");
        m_set_frame_base258 = m_ui40->interface->lookup(m_ui40, "photoSetFrameBase");
    }
    if (g_141580fd0->GetFrameSprites(kFrameSprites) == nullptr) {
        return;
    }
    // The first part is the frame, the others are the stamps.
    Sprite::Sprite* frame = new (nullptr, -1, nullptr) Sprite::Sprite;
    frame->Bind(nullptr, nullptr);
    frame->SetPaused(1);
    frame->SetVisible(0);
    m_parts378[0].m_sprite = frame;
    m_parts378[0].m_is_frame = 1;
    const Eva::EMS_HEADER* sprites = g_141580fd0->GetFrameSprites(kStampSprites);
    if (sprites == nullptr) {
        return;
    }
    Eva::EmTextureContainer* textures = g_141580fd0->GetStampTextures();
    m_stamps270 = Eva::IEmSpriteContainer::Instantiate(nullptr, -1, nullptr, sprites, textures);
    for (int i = 1; i < kPartCount; ++i) {
        Sprite::Sprite* stamp = new (nullptr, -1, nullptr) Sprite::Sprite;
        stamp->Bind(m_stamps270, textures);
        stamp->SetPaused(1);
        stamp->SetVisible(0);
        m_parts378[i].m_sprite = stamp;
        m_parts378[i].m_is_frame = 0;
        m_parts378[i].m_x = 640.0f;
        m_parts378[i].m_y = 360.0f;
    }
    for (int i = 0; i < kTextCount; ++i) {
        m_texts558[i].m_draw.ConfigureTextSlot(1, nullptr, 0, 0, 0, 0, 1);
        m_texts558[i].m_place.m_x = 640.0f;
        m_texts558[i].m_place.m_y = 360.0f;
        Common::Message::TextParam* param = m_texts558[i].m_draw.GetParam();
        param->SetWord28(0);
    }
    m_state260 = &PhotoDecoMenu::StateStart;
}

}}}  // namespace XG::Game::Menu
