#pragma once
#include "Game/Menu/OggyBaseSe.h"
#include "Game/Menu/RecordStatsData.h"
#include <string>

namespace XG { namespace Game {
namespace Common { class OggyLibraryBase; }
namespace Menu {
struct RecordPlayerInfo;

// Tournament page of the record screen; it exists only while the player is
// online. RTTI names OggyBaseSe as the only parent. GUESS: method and member
// names.
class RecordTenkaichi : public OggyBaseSe {
public:
    RecordTenkaichi(const RecordStatsData* data, const RecordPlayerInfo* player);  // 0x1405c35f0
    ~RecordTenkaichi() override;                       // inlined in ??_G 0x1405c37d0
    void vf03() override;                              // 0x1405c3920, clears the texts
    void vf09(float elapsed) override;                 // 0x1405c4150
    void vf11(Eva::EmDrawContext* ctx) override { OggyBase::vf11(ctx); }
    void vf13(const OggyEventPrefix*) override { SetMenuFlagMask(1, 1); }
    void vf17(const OggyEventPrefix* event) override;  // 0x1405c38c0

    void sub_1405c3be0();  // closes it
    void sub_1405c3c20();  // opens it
    int IsInputEnabled() const { return m_input_enabled700; }

private:
    enum { kRowCount = 10 };

    void SetText(std::wstring& text, int value, const wchar_t* format);  // 0x1405c3b60
    void SetTexts(const RecordStatsData* data);                          // 0x1405c3c80
    void SendTexts();                                                    // 0x1405c4200

    Common::OggyLibraryBase* m_library1f0;
    RecordStatsData m_data1f8;
    int m_input_enabled700;                // the opening animation ended
    std::wstring m_title708;
    std::wstring m_caption728;
    std::wstring m_count748;
    std::wstring m_names768[kRowCount];
    std::wstring m_places8a8[kRowCount];
    int m_first9e8;                        // first visible tournament
};
static_assert(sizeof(RecordTenkaichi) == 0x9f0, "page allocation of RecordMain");
}}}  // namespace XG::Game::Menu
