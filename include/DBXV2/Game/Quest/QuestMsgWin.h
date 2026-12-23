#pragma once
#include <cstddef>
#include <stdexcept>  // std::wstring without <string>, see docs/matching_idioms.md

namespace XG {
namespace Eva {
class EmDrawContext;
}
namespace Game {
namespace Common {
namespace Message {
struct MsgData;
class TextDraw;
}
}  // namespace Common
namespace Menu {
class Talk;
}

namespace Quest {

// RTTI QuestMsgWin (vtable 0x141109a80, one slot: the deleting destructor).
// The panel of QuestBattleTalk: it opens the talk window of the battle display
// with the text of a message, the name and the portrait of the speaker, turns
// the pages and keeps the answer of a choice. GUESS: method and member names.
class QuestMsgWin {
public:
    enum { kChoiceCount = 3 };

    QuestMsgWin();         // 0x1407be8b0
    virtual ~QuestMsgWin();  // inlined into the deleting destructor 0x1407be930
    void Reset();          // 0x14001f580 (empty; folded with ICharaState::vf04)
    int IsReady();         // 0x14001fa10 (folded)
    void Draw(Eva::EmDrawContext* context);  // 0x1407be9a0
    void Close();          // 0x1407bea40
    int IsFinished();      // 0x1407bea90, 1 when no message is open
    int Advance();         // 0x1407beaa0 asks the window for the next page
    static int ReplaceNames(std::wstring& text);  // 0x1407beac0
    int GetResult();       // 0x140046ee0 (folded with ao::CSysMsg::GetResult)
    void SetVisible(int visible);  // 0x1401f2630 (folded)
    void sub_1407bed40();
    void SetChoiceText(int index, const void* text);  // 0x1407bed50
    // choices > 0: the window asks. cast: the partner of this member speaks.
    void Open(const Common::Message::MsgData* messages, int line, int choices, int state,
              int speaker, int costume, int image, const wchar_t* name, int cast);  // 0x1407bed60
    void Update();         // 0x1407bf520
    Menu::Talk* GetTalk() const { return m_talk08; }

private:
    Menu::Talk* m_talk08;                      // part of the battle display
    Common::Message::TextDraw* m_draw10;       // owned, while a message is open
    const Common::Message::MsgData* m_messages18;
    int m_line20;                              // the message
    int m_page24;                              // the page shown, -1: none yet
    int m_result28;                            // 0: the first choice
    int m_visible2c;
    const void* m_choices30[kChoiceCount];     // texts for the next Open
    int m_hideWindow48;
};
static_assert(sizeof(QuestMsgWin) == 0x50, "size from the allocation");

}  // namespace Quest
}  // namespace Game
}  // namespace XG
