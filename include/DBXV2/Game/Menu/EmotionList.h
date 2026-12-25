#pragma once
#include "Game/Menu/ButtonGuide.h"
#include "Game/Menu/OggyBaseSe.h"
#include <stdexcept>  // string classes without <string>, see docs/matching_idioms.md
#include <vector>

namespace XG { namespace Game { namespace Menu {

// List of the emotes beside the lobby (CHATLIST.iggy). RTTI names OggyBaseSe
// as the only parent; vtable 0x1410b0128. GUESS: method and member names.
class EmotionList : public OggyBaseSe {
public:
    enum { kRowNum = 10, kModeNum = 4, kSortNum = 3 };

    struct Entry {
        int id;
        std::wstring name;
    };
    static_assert(sizeof(Entry) == 0x28, "observed vector element stride");

    explicit EmotionList(int mode);                   // 0x14050c5b0
    ~EmotionList() override;                          // inlined in ??_G 0x14050c830
    void vf09(float elapsed) override;                // 0x14050c9c0
    void vf11(Eva::EmDrawContext* context) override;  // 0x14050c940
    void vf13(const OggyEventPrefix* event) override; // 0x14050c8f0

    int GetSelectedMotion();  // 0x14050c990, -1 without a selection
    int GetSelectedId();      // 0x14050cd30, -1 without a selection

private:
    void SetPosition(int kind, int value);  // 0x14050cd60
    void SetSort(int sort);                 // expanded in SetPosition
    void sub_14050cf80();  // fills the list; body not read
    void sub_14050d210();  // called by the constructor; body not read

    std::vector<Entry> m_entries1f0;
    std::wstring m_empty208;  // text of the rows behind the last entry
    ButtonGuide* m_guide228;
    int m_mode230;            // 0..3, decides how many ways of sorting there are
    std::wstring m_sort_text238;
    int m_top258;             // entry of the first row
    int m_sort25c;
    int m_selected260;
    std::vector<int> m_vec268;
};
static_assert(sizeof(EmotionList) == 0x280, "end of the members");
}}}  // namespace XG::Game::Menu
