#pragma once
#include "Game/Common/Message/File.h"
#include "Game/Menu/OggyBaseSe.h"
#include <stdexcept>  // std::wstring without <string>, see docs/matching_idioms.md

namespace XG { namespace Game { namespace Menu {
// GUESS: name. Seven training options exchanged with the movie and MenuTraining.
struct MenuTrainingConfig {
    static const unsigned int kCount = 7;
    short values[kCount];
};

// Training option popup (POPUP_TRAINING.iggy), created by MenuTraining (0x250
// bytes). RTTI names Menu::OggyBaseSe as the only parent. Slot 4 is the folded
// empty function, slot 11 the folded Menu::OggyBase::vf11 forwarder, slot 12 a
// body folded with MenuPhotoSettingsHud and slot 16 the folded OggyBaseSe one.
// GUESS: method and member names.
class MenuTrainingHud : public OggyBaseSe {
public:
    explicit MenuTrainingHud(const Common::Message::MsgData* messages);  // 0x1406980d0
    ~MenuTrainingHud() override;                       // inlined in ??_G 0x1406981c0
    void vf04() override {}
    void vf09(float elapsed) override;                 // 0x140698570
    void vf11(Eva::EmDrawContext* ctx) override { OggyBase::vf11(ctx); }
    void vf12() override;                              // shared_vfunc_140698290
    void vf13(const OggyEventPrefix* event) override;  // 0x140698240
    void vf14(const OggyEventPrefix* event) override;  // folded with vf13
    void vf15(const OggyEventPrefix* event) override;  // 0x140698230
    void vf16(const OggyEventPrefix* event) override { OggyBaseSe::vf16(event); }
    void vf17(const OggyEventPrefix* event) override;  // 0x140698260

    void GetConfig(MenuTrainingConfig* config);        // 0x140698310
    // Stores the cursor row and returns its help text.
    const wchar_t* GetHelpText(int* row);              // 0x1406983a0
    int sub_14001fa10();                               // folded, returns 1
    void ClearState();                                 // 0x1406983e0
    void SetConfig(const MenuTrainingConfig* config);  // 0x1406983f0
    void SetSlot27(unsigned int index);                // 0x140698530

private:
    // Builds OPT_<kind>_<page>_<row> in m_key220.
    const wchar_t* MakeTextKey(unsigned int kind, int page, int row);  // 0x140698750

    const Common::Message::MsgData* m_messages1f0;  // +0x1f0
    MenuTrainingConfig m_config1f8;                 // +0x1f8, written by vf17
    unsigned char m_unknown206[0x0e];
    int m_state214;                                 // +0x214, 2 after vf15, 3 after vf13/vf14
    int m_unk218;                                   // +0x218
    unsigned char m_unknown21c[4];
    std::wstring m_key220;                          // +0x220
    int m_row240;                                   // +0x240
    unsigned char m_unknown244[0x0c];
};
static_assert(sizeof(MenuTrainingHud) == 0x250, "observed owning allocation");
}}}  // namespace XG::Game::Menu
