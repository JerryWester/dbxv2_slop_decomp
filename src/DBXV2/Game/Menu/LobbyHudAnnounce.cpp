#include "Game/Menu/LobbyHudAnnounce.h"

#include <wchar.h>

#include "Game/Common/OggyLibraryBase.h"
#include "Game/Common/StringUtil.h"
#include "Game/Menu/TtlTrendGauge.h"
#include "XG/Heap.h"

namespace std {
extern template basic_string<wchar_t>& basic_string<wchar_t>::assign(const wchar_t*);
}

int sub_1402b9970();         // installed content level
int sub_1402b9cf0();         // whether dat_141582d04 is 8..10
int sub_1402baa00(int arg);  // declared only

namespace XG {
namespace Game {
namespace Common {
void sub_1402e9490();  // reads the table of button marks
const wchar_t* sub_1402e5260(const wchar_t* text, int size, int second, int third, int fourth);  // replaces button marks
}  // namespace Common

namespace Sound {
int CreateAndPlayCue(int bank, int cue, int tag, void* source, void* velocity, void* listener, void* forward,
                     float volume, int arg8, int arg9, int arg10);
}

namespace Menu {
// GUESS: names. The text with this id of a loaded message file.
const wchar_t* sub_14061a320(const wchar_t* id, const void* messages);
int sub_1408bfc50(TtlTrendGauge* gauge);

struct AnnounceInputView {
    unsigned char unk000[0x8cc];
    int is_changed;
};
extern AnnounceInputView* g_141568158;

extern const char* g_lobby_hud_announce_files[2];  // dat_1414bc1f0
extern const wchar_t* g_lobby_notice_ids[16];      // dat_1414bc200

enum {
    kMarkSize = 24,
    kLineTimeInQueue = 2000,
    kBankMenu = 0x20,

    kCueNotice = 2,
    kCueNoticeWithName = 5,

    kStateLoad = 0,
    kStateRun = 1,
    kStateEnd = 2,
};

static inline void ReplaceMarks(std::wstring& shown, const wchar_t* text) {
    shown = Common::sub_1402e5260(text, kMarkSize, 0, -1, -1);
}

CSLobbyHudAnnounce::CSLobbyHudAnnounce()
    : OggyBaseSe(2, 29),
      m_state(kStateLoad),
      m_is_place0_used(0),
      m_is_place1_used(0),
      m_is_hidden(0),
      m_is_notice_free(1),
      m_is_line_free(1),
      m_is_info_free(1),
      m_is_message_free(1),
      m_is_counter_free(1),
      m_skipped(0),
      m_gauge(nullptr),
      m_library(nullptr) {
    for (unsigned int i = 0; i < 2; ++i) SetSourceCharacterFile(i, g_lobby_hud_announce_files[i], 1, 0);
    SetFileIndices(0, 1);
    SetMessageSourceFile("data/msg/lobby_announce_text", 1);
    OggyBase::vf05();
    if (static_cast<unsigned int>(sub_1402b9970()) >= 8) m_gauge = XG_NEW TtlTrendGauge();
    m_library = XG_NEW Common::OggyLibraryBase();
    m_library->SetFiles("data/ui/iggy/CMN_QUEST.iggy", "data/ui/iggy/CMN_QUEST.iggytex", 1, 1);
    m_library->RequestFiles();
}

// Also gives back the memory.
template <class T>
static inline void ClearNotices(std::vector<T>& notices) {
    std::vector<T>().swap(notices);
}

CSLobbyHudAnnounce::~CSLobbyHudAnnounce() {
    if (m_gauge != nullptr) {
        delete m_gauge;
        m_gauge = nullptr;
    }
    ClearNotices(m_notices);
    if (m_library != nullptr) {
        delete m_library;
        m_library = nullptr;
    }
}

void CSLobbyHudAnnounce::vf17(const OggyEventPrefix* event) {
    if (event->value_count < 1) return;
    const int id = static_cast<int>(event->first_number);
    const int value = static_cast<int>(reinterpret_cast<const EventNumbersPrefix*>(event)->second_number);
    switch (id) {
    case 0:
        m_is_place0_used = 0;
        break;
    case 1:
        m_is_place1_used = 0;
        break;
    case 2:
        for (std::vector<Notice>::iterator it = m_notices.begin(); it != m_notices.end();) {
            if (m_skipped == 0) {
                m_notices.erase(it);
                break;
            }
            ++it;
            --m_skipped;
        }
        m_is_notice_free = 1;
        break;
    case 3:
        m_is_line_free = 1;
        {
            std::vector<Line>::iterator it = m_lines.begin();
            if (it != m_lines.end()) m_lines.erase(it);
        }
        break;
    case 4:
        m_is_info_free = value != 0;
        break;
    case 5:
        m_is_message_free = value != 0;
        break;
    case 6:
        m_is_counter_free = value != 0;
        break;
    }
}

void CSLobbyHudAnnounce::vf11(Eva::EmDrawContext* context) {
    if (m_gauge != nullptr && !m_gauge->IsSuspended()) m_gauge->vf11(context);
    OggyBase::vf11(context);
}

int CSLobbyHudAnnounce::IsShowingLine(const wchar_t* text) {
    if (m_lines.size() > 0 && m_lines[0].text == text) return 1;
    return 0;
}

int CSLobbyHudAnnounce::sub_140579840() { return m_is_message_free; }

int CSLobbyHudAnnounce::IsGaugeDone() {
    if (m_gauge != nullptr) return sub_1408bfc50(m_gauge);
    return 1;
}

int CSLobbyHudAnnounce::IsGaugeSuspended() {
    if (m_gauge != nullptr) return m_gauge->IsSuspended();
    return 1;
}

int CSLobbyHudAnnounce::RemoveWaitingLine(const wchar_t* text) {
    for (unsigned int i = 1; i < m_lines.size(); ++i) {
        if (m_lines[i].text == text) {
            m_lines.erase(m_lines.begin() + i);
            return 1;
        }
    }
    return 0;
}

void CSLobbyHudAnnounce::sub_140579980() { SetIntegerSlotValue(18, 0); }

int CSLobbyHudAnnounce::CloseMessage() {
    if (!m_is_message_free) return 0;
    SetIntegerSlotValue(19, 0);
    return 1;
}

int CSLobbyHudAnnounce::sub_1405799c0(const wchar_t* text0, const wchar_t* text1, const wchar_t* text2, int arg4,
                                      int arg5) {
    if (!m_is_message_free) return 0;
    m_message.text0 = text0;
    m_message.text1 = text1;
    Common::sub_1402e9490();
    m_message.text2 = text2;
    ReplaceMarks(m_message.shown, text2);
    m_message.unk80 = arg4;
    m_message.unk84 = arg5;
    SetWideStringSlotValue(13, m_message.text0.c_str());
    SetWideStringSlotValue(14, m_message.text1.c_str());
    SetWideStringSlotValue(15, m_message.shown.c_str());
    SetIntegerSlotValue(16, m_message.unk80);
    SetIntegerSlotValue(17, m_message.unk84);
    return 1;
}

void CSLobbyHudAnnounce::CloseCounter() {
    if (!m_is_counter_free) SetIntegerSlotValue(24, 0);
}

int CSLobbyHudAnnounce::SetCounter(const wchar_t* format0, const wchar_t* format1, int value0, int value1, int arg5) {
    if (!m_is_counter_free) return 0;
    wchar_t buffer[256];
    Common::FormatString(buffer, 256, format0, value0);
    m_counter.text0 = buffer;
    Common::FormatString(buffer, 256, format1, value1);
    m_counter.text1 = buffer;
    m_counter.value0 = value0;
    m_counter.value1 = value1;
    SetWideStringSlotValue(21, m_counter.text0.c_str());
    SetWideStringSlotValue(22, m_counter.text1.c_str());
    SetIntegerSlotValue(23, arg5);
    return 1;
}

int CSLobbyHudAnnounce::AddNotice(int kind, int time, const wchar_t* text, int cue) {
    Notice notice;
    notice.kind = kind;
    notice.time = time;
    if (text != nullptr) notice.text = text;
    notice.cue = cue < 0 ? kCueNotice : cue;
    m_notices.push_back(notice);
    return 1;
}

int CSLobbyHudAnnounce::MakeNotice(int id, const NoticeArgs* args, wchar_t* out, int is_added) {
    int kind = 0;
    int time = args->time;
    int cue = kCueNotice;
    wchar_t buffer[0x400];
    buffer[0] = L'\0';
    const wchar_t* format;
    if (sub_1402baa00(0)) {
        const void* messages = Battle::GetLoadedCharacterFile(&m_char_files, 0);
        if (id == 4) {
            format = sub_14061a320(L"MSG_STR_01_005_LITE", messages);
        } else if (id == 5) {
            format = sub_14061a320(L"MSG_STR_01_006_LITE", messages);
        } else {
            format = sub_14061a320(g_lobby_notice_ids[id], messages);
        }
    } else {
        format = sub_14061a320(g_lobby_notice_ids[id], Battle::GetLoadedCharacterFile(&m_char_files, 0));
    }
    switch (id) {
    case 0:
    case 1:
    case 14:
    case 15:
        kind = 1;
        Common::FormatString(buffer, 0x400, format, Common::EscapeMarkup(args->name).c_str());
        cue = kCueNoticeWithName;
        break;
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 9:
    case 10:
    case 11:
    case 12:
    case 13:
        kind = 1;
        Common::FormatString(buffer, 0x400, format);
        if (id == 9 || id == 10 || id == 6 || id == 7) cue = kCueNoticeWithName;
        break;
    case 8:
        kind = 0;
        Common::FormatString(buffer, 0x400, format, args->bytes[3]);
        break;
    }
    if (out != nullptr) wcsncpy(out, buffer, 0x400);
    if (is_added) {
        Notice notice;
        notice.kind = kind;
        notice.time = time;
        notice.text = buffer;
        notice.cue = cue;
        m_notices.push_back(notice);
    }
    return 1;
}

int CSLobbyHudAnnounce::AddLine(const wchar_t* text, int time, int is_forced, int arg4, int arg5) {
    Line line;
    std::wstring search(text);
    line.has_break = search.find(L"\n") != std::wstring::npos;
    line.text = text;
    line.time = time;
    line.unk28 = arg4;
    line.unk2c = arg5;
    if (!is_forced) {
        for (unsigned int i = 0; i < m_lines.size(); ++i) {
            if (m_lines[i].text == text) return 0;
        }
    }
    for (unsigned int i = 0; i < m_lines.size(); ++i) m_lines[i].time = kLineTimeInQueue;
    if (m_lines.size() > 0) SetIntegerSlotValue(7, kLineTimeInQueue);
    m_lines.push_back(line);
    return 1;
}

int CSLobbyHudAnnounce::HideLines() {
    if (m_is_hidden) return 0;
    SetIntegerSlotValue(25, 0);
    m_is_hidden = 1;
    return 1;
}

int CSLobbyHudAnnounce::ShowLines() {
    if (!m_is_hidden) return 0;
    SetIntegerSlotValue(26, 0);
    m_is_hidden = 0;
    return 1;
}

int CSLobbyHudAnnounce::ClearLines() {
    SetIntegerSlotValue(11, 0);
    return 1;
}

int CSLobbyHudAnnounce::CloseInfo() {
    if (!m_is_info_free) return 0;
    SetIntegerSlotValue(12, 0);
    return 1;
}

int CSLobbyHudAnnounce::SetInfo(const wchar_t* text, int arg2, int arg3) {
    if (!m_is_info_free) return 0;
    m_info.text = text;
    m_info.unk20 = arg2;
    m_info.unk24 = arg3;
    SetWideStringSlotValue(8, m_info.text.c_str());
    SetIntegerSlotValue(9, m_info.unk20);
    SetIntegerSlotValue(10, m_info.unk24);
    return 1;
}

void CSLobbyHudAnnounce::SetMessageValue(int value) {
    m_message.unk80 = value;
    SetIntegerSlotValue(16, value);
}

void CSLobbyHudAnnounce::SetInfoValue(int value) {
    m_info.unk20 = value;
    SetIntegerSlotValue(9, value);
}

void CSLobbyHudAnnounce::vf09(float elapsed) {
    if (g_141568158->is_changed) {
        ReplaceMarks(m_message.shown, m_message.text2.c_str());
        SetWideStringSlotValue(15, m_message.shown.c_str());
        if (m_lines.size() > 0) {
            Line& line = m_lines[0];
            ReplaceMarks(line.shown, line.text.c_str());
            SetIntegerSlotValue(4, line.has_break);
            SetWideStringSlotValue(5, line.shown.c_str());
        }
    }
    switch (m_state) {
    case kStateLoad:
        if (m_library->IsLoaded() && OggyBase::vf07()) {
            m_library->Register("../../COMMON/swf/CMN_QUEST.swf");
            OggyBase::vf08(1, -1, -1);
            SetIntegerSlotValue(0, 0);
            int offset = 0;
            if (sub_1402b9cf0()) offset = -3;
            SetIntegerSlotValue(20, offset);
            m_state = kStateRun;
        }
        break;
    case kStateRun:
        if (m_is_notice_free) {
            std::vector<Notice>::iterator it = m_notices.begin();
            m_skipped = 0;
            for (; it != m_notices.end(); ++it) {
                int is_free = 0;
                switch (it->kind) {
                case 0:
                    if (!m_is_place0_used) {
                        m_is_place0_used = 1;
                        is_free = 1;
                    }
                    break;
                case 1:
                    if (!m_is_place1_used) {
                        m_is_place1_used = 1;
                        is_free = 1;
                    }
                    break;
                }
                if (!is_free) {
                    ++m_skipped;
                    continue;
                }
                m_is_notice_free = 0;
                if (it->cue >= 0) {
                    Sound::CreateAndPlayCue(kBankMenu, it->cue, -1, nullptr, nullptr, nullptr, nullptr, -1.0f, 0, 0,
                                            0);
                }
                SetIntegerSlotValue(1, it->kind);
                SetWideStringSlotValue(2, it->text.c_str());
                SetIntegerSlotValue(3, it->time);
                break;
            }
        }
        if (m_is_line_free && m_lines.size() > 0) {
            Line& line = m_lines[0];
            if (!m_is_hidden || line.unk28) {
                SetIntegerSlotValue(4, line.has_break);
                ReplaceMarks(m_lines.front().shown, line.text.c_str());
                SetWideStringSlotValue(5, line.shown.c_str());
                SetIntegerSlotValue(6, line.time);
                SetIntegerSlotValue(27, line.unk28);
                if (line.unk2c && m_is_hidden) SetIntegerSlotValue(25, 0);
                m_is_line_free = 0;
            }
        }
        break;
    case kStateEnd:
        SetMenuFlagMask(4, 1);
        break;
    }
    OggyBase::vf09(elapsed);
    if (m_gauge != nullptr) m_gauge->vf09(elapsed);
}

int CSLobbyHudAnnounce::SetLineTime(int time) {
    if (m_lines.size() > 0) {
        m_lines[0].time = time;
        SetIntegerSlotValue(7, time);
        return 1;
    }
    return 0;
}
}  // namespace Menu
}  // namespace Game
}  // namespace XG
