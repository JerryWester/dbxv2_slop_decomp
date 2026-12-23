#pragma once

namespace XG {
namespace Game {
namespace Menu {
class CmnDialog;
}
namespace Battle {

// The dialog that asks a question during a figure battle, so far only whether
// the places are final (vtable 0x14111ca88). GUESS: all names but that of the
// class.
class TtlBtlHudCmnDialog {
public:
    TtlBtlHudCmnDialog();           // 0x1408749e0
    virtual ~TtlBtlHudCmnDialog();  // 0x140874a00

    void Close();                // 0x140874ab0
    void Reset();                // 0x140874ac0
    void Open(int question);     // 0x140874b00
    void Update(float seconds);  // 0x140874be0
    int IsFinished();            // folded: 0x1403a6290
    int IsAccepted();            // folded: 0x1400433d0

private:
    struct Question {
        int mode00;  // of CmnDialog::Open
        int message04;
        const wchar_t* label08;
    };

    static const Question s_questions[];

    void Release();

    Menu::CmnDialog* m_dialog08;
    int m_is_accepted10;
    int m_unk14[3];
};
static_assert(sizeof(TtlBtlHudCmnDialog) == 0x20, "member size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
