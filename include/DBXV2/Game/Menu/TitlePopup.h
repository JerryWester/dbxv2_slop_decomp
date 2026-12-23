#pragma once
#include "Game/Menu/ButtonGuide.h"
#include "Game/Menu/OggyBaseSe.h"
#include <string>

namespace XG { namespace Game { namespace Menu {

// Popup of the title menu with a header and one or two entries
// (POPUP_TITLE_INFO.iggy). RTTI names OggyBaseSe as the only parent; vtable
// 0x1410d4188. GUESS: method and member names.
class TitlePopup : public OggyBaseSe {
public:
    enum { kEntryNum = 2 };

    struct Content {
        Content() : type(0), value04(0), count(1), header(L"Header") {
            for (int i = 0; i < kEntryNum; ++i) {
                titles[i] = L"Title";
                infos[i] = L"Info";
            }
        }

        int type;     // slot 0 of the movie
        int value04;  // slot 1 of the movie
        int count;    // of the entries, 1 or 2
        std::wstring header;             // +0x10
        std::wstring titles[kEntryNum];  // +0x30
        std::wstring infos[kEntryNum];   // +0x70
    };
    static_assert(sizeof(Content) == 0xb0, "copied by Open");

    TitlePopup();                                     // 0x14060bd20
    ~TitlePopup() override;                           // inlined in ??_G 0x14060be90
    void vf09(float elapsed) override;                // 0x14060c1a0
    void vf11(Eva::EmDrawContext* context) override;  // 0x14060bfe0
    void vf13(const OggyEventPrefix* event) override;  // 0x14060bf50
    void vf17(const OggyEventPrefix* event) override;  // 0x14060bf90

    void Open(const Content& content);  // 0x14060c030, only while it is closed

private:
    int m_is_closed1f0;
    int m_type1f4;
    Content m_content1f8;
    ButtonGuide* m_guide2a8;  // created by Open
};
static_assert(sizeof(TitlePopup) == 0x2b0, "end of the members");
}}}  // namespace XG::Game::Menu
