#pragma once
#include <string>
#include <vector>

#include "Game/Common/Procedure/Single.h"
#include "Job/Helper.h"

namespace XG {
namespace Eva {
class EmDrawContext;
}
namespace Game { namespace Menu {
class BulletinBoardUI;

// Shows pages of text that its owner fills in. RTTI names Single<BulletinBoard>
// and Job::Helper (+0x48) as the parents. GUESS: method and member names.
class BulletinBoard : public Common::Procedure::Single<BulletinBoard>, public Job::Helper {
public:
    BulletinBoard();            // 0x1404e2110
    ~BulletinBoard() override;  // inlined in ??_G 0x1404e23f0

    void Draw(Eva::EmDrawContext* context);  // 0x1404e2480
    void Close();                            // 0x1404e24a0
    int IsClosed();                          // 0x1404e24b0
    int IsClosing();                         // 0x1404e24c0
    void SetPage(unsigned int index, int kind, const wchar_t* first, const wchar_t* second,
                 const wchar_t* third);      // 0x1404e2ad0
    void SetPageCount(unsigned int count);   // 0x1404e2b30
    void Open();                             // 0x1404e2b40
    void Update(float elapsed);              // 0x1404e2c00

private:
    struct Page {
        int m_kind;
        std::wstring m_first08;
        std::wstring m_second28;
        std::wstring m_third48;
    };
    static_assert(sizeof(Page) == 0x68, "stride of the pages");

    void StateNone() {}       // folded: 0x14001f580
    void StateLoad();         // 0x1404e2720
    void StateStart();        // 0x1404e2930
    void StateShow();         // 0x1404e27a0, waits for another page
    void StatePageEnd();      // 0x1404e24e0
    void StatePageStart();    // 0x1404e25e0
    void StateEnd();          // 0x1404e2680

    std::vector<Page> m_pages60;
    unsigned int m_page78;
    BulletinBoardUI* m_ui80;
    int m_is_closing88;
};
static_assert(sizeof(BulletinBoard) == 0x90, "last member");
}}}  // namespace XG::Game::Menu
