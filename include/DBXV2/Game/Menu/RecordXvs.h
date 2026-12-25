#pragma once
#include "Game/Menu/OggyBaseSe.h"
#include <stdexcept>  // std::wstring without <string>, see docs/matching_idioms.md
#include <vector>

namespace XG {
namespace Eva { class EmTexture; }
namespace Game {
namespace Common { class OggyLibraryBase; }
namespace Menu {
// GUESS: names. Part of the player's profile that the page changes.
struct RecordXvsProfile {
    unsigned char unknown000[0xd0];
    int badges0d0[3];
    short title0dc;
    short sub_title0de;
};

// Page of the record screen that is only opened for the player's own record.
// RTTI names OggyBaseSe as the only parent. GUESS: method and member names.
class RecordXvs : public OggyBaseSe {
public:
    RecordXvs();  // 0x1405c6750
    ~RecordXvs() override;              // inlined in ??_G 0x1405c6910
    void vf03() override {}
    void vf09(float elapsed) override;  // 0x1405c73d0, not written
    void vf11(Eva::EmDrawContext* ctx) override { OggyBase::vf11(ctx); }
    void vf13(const OggyEventPrefix*) override { SetMenuFlagMask(1, 1); }

    void sub_1405c6d00();  // closes it
    void sub_1405c6d20();  // opens it
    void sub_1405c6d70(int first, int second, int third, int fourth, int fifth);  // not written
    void SetTitle(int id);     // 0x1405c72d0
    void SetSubTitle(int id);  // 0x1405c7350
    void MakeStatTexts();      // 0x1405c7860

private:
    enum { kBadgeCount = 3, kStatCount = 8 };
    enum StatFormat { kFormatCount = 1, kFormat15 = 2, kFormat11 = 3 };
    // Image shown by the movie, and the one before it, which is kept until the
    // next change.
    struct Badge {
        Eva::EmTexture* texture;
        Eva::EmTexture* previous;
        int id;
        int unknown14;
        int unknown18;
    };

    void sub_1405c6a10();                                           // reads the profile, not written
    void MakeStatText(std::wstring& text, int value, int format);  // 0x1405c7ff0

    int m_stats1f0[kStatCount];
    std::vector<std::wstring> m_stat_texts210;
    int m_unknown228;
    Badge m_badges230[kBadgeCount];
    std::wstring m_badge_names290[kBadgeCount];
    int m_badge_counter2f0;       // makes the image names unique
    void* m_unknown2f8;
    RecordXvsProfile* m_profile300;
    int m_is_changed308;          // the profile has to be stored
    int m_unknown30c;
    void* m_change_badge310;      // member of the movie
    Common::OggyLibraryBase* m_library318;
};
static_assert(sizeof(RecordXvs) == 0x320, "page allocation of RecordMain");
}}}  // namespace XG::Game::Menu
