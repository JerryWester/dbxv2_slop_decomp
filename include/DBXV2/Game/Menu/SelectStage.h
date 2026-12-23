#pragma once
#include "Game/Menu/ButtonGuide.h"
#include "Game/Menu/FesReceptionState.h"
#include "Game/Menu/MenuOption.h"
#include "Game/Menu/OggyBaseSe.h"
#include <string>

namespace XG {
namespace Game {
namespace Menu {
class CmnBg;

// GUESS: names. View of the global menu service (dat_1415681d0) that owns the
// shared background; same service LoadVs and SelectCharacter use.
struct SelectStageMenuService {
    void ReleaseBackground();   // sub_140668700
    void* GetStageTable();      // sub_140668cb0
    CmnBg* GetCmnBg();          // sub_140668c60
    void* GetTitle();           // sub_140668cc0, the menu's TitleCmn
    void LoadBackground();      // sub_140668d30
};
extern SelectStageMenuService* g_select_stage_menu_service;  // dat_1415681d0

// Stage selection menu (vtable 0x1410cd550). Lists 39 stages: each has a
// display name, an unlock flag, a save-data value and an optional thumbnail
// texture. Uses the shared menu background (CmnBg) owned by the global menu
// service. GUESS: method and member names; argument meanings are inferred
// from use only.
class SelectStage : public OggyBaseSe {
public:
    enum { kStageCount = 39 };
    enum Flags {
        kFlagNoOption = 1,  // set when constructed with `no_option`
        kFlagEnded = 2,     // set once the menu has finished
        kFlagTitle48 = 8,
        kFlagTitle49 = 0x10,
    };

    SelectStage(int mode, int no_option, int counter, void* settings, int load_background);  // 0x1405e9800
    // Inlined into the deleting destructor 0x1405e9a60.
    ~SelectStage() override {
        if (m_guide != nullptr) {
            delete m_guide;
            m_guide = nullptr;
        }
        if (m_option != nullptr) {
            delete m_option;
            m_option = nullptr;
        }
        if (m_load_background != 0) {
            g_select_stage_menu_service->ReleaseBackground();
        }
    }
    void vf02(Job::HandlePrefix* job) override;                       // 0x1405ea050, draw job
    void vf09(float elapsed) override;                   // 0x1405e9cb0
    void vf14(const OggyEventPrefix* event) override;    // 0x1405e9b50
    void vf17(const OggyEventPrefix* event) override;    // 0x1405e9ba0

    void SetFlag(int mask, int enable);                  // 0x1405e9c90

private:
    void UpdateStages();                                 // 0x1405ea180

    int m_mode;                                 // +0x1f0
    int m_flags;                                // +0x1f4
    int m_selected;                             // +0x1f8, stage id, -1 = none
    int m_counter;                              // +0x1fc
    int m_value200;                             // +0x200
    std::wstring m_names[kStageCount];          // +0x208
    std::wstring m_textures[kStageCount];       // +0x6e8
    FesReceptionState m_fes;                    // +0xbc8
    ButtonGuide* m_guide;                       // +0xc68
    int m_load_background;                      // +0xc70
    void* m_settings;                           // +0xc78, passed to MenuOption
    int m_option_enabled;                       // +0xc80
    int m_option_allowed;                       // +0xc84
    MenuOption* m_option;                       // +0xc88
    int m_guide_page;                           // +0xc90
    int m_title_value;                          // +0xc94
};
static_assert(sizeof(SelectStage) == 0xca0, "observed member range");
}  // namespace Menu
}  // namespace Game
}  // namespace XG
