#pragma once
#include "Game/Menu/OggyBase.h"
#include <stdexcept>  // string classes without <string>, see docs/matching_idioms.md

namespace XG { namespace Game { namespace Menu {
// Line with the usable buttons and their labels at the edge of a menu. RTTI
// identifies Menu::OggyBase directly; vtable 0x1410de900. GUESS: method,
// member and enum names and argument meanings.
class ButtonGuide : public OggyBase {
public:
    ButtonGuide();                       // 0x1406562d0
    ~ButtonGuide() override;             // 0x1406563c0, ??_G 0x140656400
    void vf09(float elapsed) override;   // 0x1406564f0

    const wchar_t* GetLabel(int label);  // 0x140656460
    // The guides are numbered from 1 to 232; extra is a second guide in front.
    void SetGuide(int guide, int is_forced, int extra);                  // 0x140656490
    void SetGuide(int is_shown, int guide, int is_forced, int extra);    // 0x1406564c0
    using Common::OggyBase::sub_1402c75d0;  // submits the update job, the tutorial does it from outside
    using Common::OggyBase::ClearJob1;  // the slide show of the art book calls it from outside

private:
    int AddButton(int button, int label, int size);  // 0x140656690, always 1
    int AddGuide(int guide);                         // 0x140656c30, 0 without buttons

    unsigned char m_unknown1d8[8];
    int m_is_dirty1e0;
    int m_is_shown1e4;
    int m_guide1e8;
    int m_extra_guide1ec;
    std::wstring m_text1f0;
};
static_assert(sizeof(ButtonGuide) == 0x210, "observed guide allocation");
}}}  // namespace XG::Game::Menu
