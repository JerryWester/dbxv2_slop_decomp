#pragma once
#include "Game/Menu/OggyBaseSe.h"
#include <stdexcept>  // std::wstring without <string>, see docs/matching_idioms.md

namespace XG { namespace Game { namespace Menu {
// GUESS: name. Eight photo options exchanged with the movie and MenuPhotoSettings.
struct MenuPhotoSettingsConfig {
    static const unsigned int kCount = 8;
    short values[kCount];
};

// Photo option popup (POPUP_PHOTO.iggy), created by
// MenuPhotoSettings (0x240 bytes). Sibling of MenuTrainingHud. RTTI names
// Menu::OggyBaseSe as the only parent. Slot 4 is the folded empty function,
// slot 11 the folded Menu::OggyBase::vf11 forwarder, slot 12 a body folded with
// MenuTrainingHud and slot 16 the folded OggyBaseSe one.
// GUESS: method and member names.
class MenuPhotoSettingsHud : public OggyBaseSe {
public:
    MenuPhotoSettingsHud();                            // 0x1407ae070
    ~MenuPhotoSettingsHud() override;                  // inlined in ??_G 0x1407ae160
    void vf04() override {}
    void vf09(float elapsed) override;                 // 0x1407ae480
    void vf11(Eva::EmDrawContext* ctx) override { OggyBase::vf11(ctx); }
    void vf12() override;                              // shared_vfunc_140698290
    void vf13(const OggyEventPrefix* event) override;  // 0x1407ae1f0
    void vf14(const OggyEventPrefix* event) override;  // folded with vf13
    void vf15(const OggyEventPrefix* event) override;  // 0x1407ae1e0
    void vf16(const OggyEventPrefix* event) override { OggyBaseSe::vf16(event); }
    void vf17(const OggyEventPrefix* event) override;  // 0x1407ae210

    void GetConfig(MenuPhotoSettingsConfig* config);        // 0x1407ae240
    // Stores the cursor row and returns its help text.
    const wchar_t* GetHelpText(int* row);                   // 0x1407ae2b0
    int sub_14001fa10();                                    // folded, returns 1
    void SetSlot27(unsigned int value);                     // folded with MenuTrainingHud 0x140698530
    void ClearState();                                      // 0x1407ae2f0
    void SetConfig(const MenuPhotoSettingsConfig* config);  // 0x1407ae300

private:
    // Builds the template of `kind` with <page>_<row> in m_key218.
    const wchar_t* MakeTextKey(unsigned int kind, int page, int row);  // 0x1407ae670

    MenuPhotoSettingsConfig m_config1f0;  // +0x1f0, written by vf17
    unsigned char m_unknown200[0x10];
    int m_state210;                       // +0x210, 2 after vf15, 3 after vf13/vf14
    int m_unk214;                         // +0x214
    std::wstring m_key218;                // +0x218
    int m_row238;                         // +0x238
};
static_assert(sizeof(MenuPhotoSettingsHud) == 0x240, "observed owning allocation");
}}}  // namespace XG::Game::Menu
