#pragma once
#include "Game/Menu/OggyBaseSe.h"
#include <cstddef>
#include <vector>

namespace XG {
namespace Game {
namespace Common {
class OggyLibraryBase;
}

namespace Menu {
class TtlTrendGauge;

// Announcements of the lobby HUD (data/ui/iggy/LOBYHUD_ANNOUNCE.iggy, texts in
// data/msg/lobby_announce_text): short notices that wait in a queue, lines that are shown
// one after the other, and three texts that the owner sets and clears.
// RTTI, vtable 0x1410be728. GUESS: all names below the class.
class CSLobbyHudAnnounce : public OggyBaseSe {
public:
    // What the text of a notice is made from.
    struct NoticeArgs {
        union {
            const wchar_t* name;
            unsigned char bytes[8];  // notice 8 shows byte 3 as a number
        };
        int time;
    };

    CSLobbyHudAnnounce();            // 0x140578f40
    ~CSLobbyHudAnnounce() override;  // 0x140579420
    void vf09(float elapsed) override;                 // 0x14057a560
    void vf11(Eva::EmDrawContext* context) override;   // 0x140579760
    void vf17(const OggyEventPrefix* event) override;  // 0x140579580

    // Whether the line that is shown now has this text.
    int IsShowingLine(const wchar_t* text);  // 0x1405797b0
    // Takes a line with this text out of the ones that wait.
    int RemoveWaitingLine(const wchar_t* text);  // 0x140579890
    // A line with a text that is in the queue already is only added when is_forced is set.
    int AddLine(const wchar_t* text, int time, int is_forced, int arg4, int arg5);  // 0x14057a000
    int SetLineTime(int time);                                                      // 0x14057a970

    int AddNotice(int kind, int time, const wchar_t* text, int cue);  // 0x140579c60
    // Builds the text of a notice; copies it to out and adds the notice when asked to.
    int MakeNotice(int id, const NoticeArgs* args, wchar_t* out, int is_added);  // 0x140579d40

    int HideLines();   // 0x14057a360
    int ShowLines();   // 0x14057a3a0
    int ClearLines();  // 0x14057a3e0

    int SetInfo(const wchar_t* text, int arg2, int arg3);  // 0x14057a430
    void SetInfoValue(int value);                          // 0x14057a540
    int CloseInfo();                                       // 0x14057a400

    int sub_1405799c0(const wchar_t* text0, const wchar_t* text1, const wchar_t* text2, int arg4, int arg5);
    void SetMessageValue(int value);  // 0x14057a520
    void sub_140579980();             // GUESS: starts to close
    int CloseMessage();               // 0x140579990
    int sub_140579840();              // GUESS: whether it has closed

    int SetCounter(const wchar_t* format0, const wchar_t* format1, int value0, int value1, int arg5);  // 0x140579b30
    void CloseCounter();                                                                               // 0x140579b10

    int IsGaugeDone();       // 0x140579850
    int IsGaugeSuspended();  // 0x140579870

private:
    struct Notice {
        int kind;  // 0 or 1, each has a place of its own on the screen
        int time;
        std::wstring text;
        int cue;  // of the menu bank, negative for none
    };
    static_assert(sizeof(Notice) == 0x30, "Notice size");

    struct Line {
        short has_break;  // whether the text has a line break
        int time;
        std::wstring text;
        int unk28;
        int unk2c;
        std::wstring shown;  // the text with its button marks replaced
    };
    static_assert(sizeof(Line) == 0x50, "Line size");

    struct Info {
        Info() {
            text = L"";
            unk20 = 0;
            unk24 = 0;
        }

        std::wstring text;
        int unk20;
        int unk24;
    };

    struct MessageTexts {
        MessageTexts() {
            text0 = L"";
            text1 = L"";
            shown = L"";
            unk80 = 0;
            unk84 = 0;
            text2 = L"";
        }

        std::wstring text0;
        std::wstring text1;
        std::wstring shown;  // text2 with its button marks replaced
        std::wstring text2;
        int unk80;
        int unk84;
    };

    struct Counter {
        Counter() {
            text0 = L"";
            text1 = L"";
            value0 = 0;
            value1 = 0;
        }

        std::wstring text0;
        std::wstring text1;
        int value0;
        int value1;
    };

    int m_state;                             // +0x1f0
    int m_is_place0_used;                    // +0x1f4, the place of notices of kind 0
    int m_is_place1_used;                    // +0x1f8, of kind 1
    int m_is_hidden;                         // +0x1fc, the lines
    int m_is_notice_free;                    // +0x200
    int m_is_line_free;                      // +0x204
    int m_is_info_free;                      // +0x208
    int m_is_message_free;                   // +0x20c
    int m_is_counter_free;                   // +0x210
    int m_skipped;                           // +0x214, notices in front of the one that is shown
    std::vector<Notice> m_notices;           // +0x218
    std::vector<Line> m_lines;               // +0x230
    Info m_info;                             // +0x248
    MessageTexts m_message;                  // +0x270
    Counter m_counter;                       // +0x2f8
    TtlTrendGauge* m_gauge;                  // +0x340, owned
    Common::OggyLibraryBase* m_library;      // +0x348, owned: CMN_QUEST.iggy
};
static_assert(sizeof(CSLobbyHudAnnounce) == 0x350, "CSLobbyHudAnnounce size");
}  // namespace Menu
}  // namespace Game
}  // namespace XG
