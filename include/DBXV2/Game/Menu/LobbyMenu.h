#pragma once
#include "Game/Menu/OggyBaseSe.h"
#include "Job/Helper.h"
#include <string>

namespace XG { namespace Game { namespace Menu {
class ButtonGuide;
// External allocation views. RTTI establishes the actual primary bases;
// opaque storage bounds come from the owning constructor's allocations.
class LobbyMenuBg : public OggyBase {
public:
    LobbyMenuBg();
    ~LobbyMenuBg() override;
private:
    unsigned char m_unknown1d8[0x18];
};
class LobbyMenuHud : public OggyBaseSe {
public:
    LobbyMenuHud();
    ~LobbyMenuHud() override;
};
class CmnGuideWindow : public OggyBaseSe {
public:
    CmnGuideWindow(int mode, const std::wstring& text);
    ~CmnGuideWindow() override;
private:
    unsigned char m_unknown1f0[0x60];
};
class RecordStatus : public OggyBase {
public:
    explicit RecordStatus(const char* name);
    ~RecordStatus() override;
private:
    unsigned char m_unknown1d8[0xc8];
};
static_assert(sizeof(LobbyMenuBg) == 0x1f0, "observed background allocation");
static_assert(sizeof(LobbyMenuHud) == 0x1f0, "observed HUD allocation");
static_assert(sizeof(CmnGuideWindow) == 0x250, "observed guide allocation");
static_assert(sizeof(RecordStatus) == 0x2a0, "observed record allocation");

// Required source prefix only. Unnamed field roles, complete allocation and
// the remaining update/event API are not recovered. OggyBase pointer fields
// are primary menu-interface views; concrete classes remain unknown.
class LobbyMenu : public OggyBaseSe {
public:
    LobbyMenu(int first, int second);
    ~LobbyMenu() override;
    void vf09(float elapsed) override;
    void vf11(Eva::EmDrawContext* context) override;
    void vf13() override;
    void vf14(const OggyEventPrefix* event) override;
    void vf15() override;
    void vf17(const OggyEventPrefix* event) override;
private:
    int m_value1f0;
    int m_value1f4;
    int m_value1f8;
    int m_value1fc;
    void* m_unknown200;
    OggyBase* m_child208;
    LobbyMenuBg* m_background210;
    LobbyMenuHud* m_hud218;
    CmnGuideWindow* m_guide220;
    RecordStatus* m_record228;
    ButtonGuide* m_buttons230;
    int m_value238;
    OggyBase* m_child240;
    int m_value248;
    Job::HandlePrefix* m_job250;
    int m_value258;
    OggyBase* m_child260;
};
}}}  // namespace XG::Game::Menu
