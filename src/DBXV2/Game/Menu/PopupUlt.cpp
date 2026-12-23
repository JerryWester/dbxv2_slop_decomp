#include "XG/Heap.h"
#include "Game/Menu/PopupUlt.h"
#include "Game/Common/Message/File.h"
#include <cwchar>

namespace std {
extern template basic_string<wchar_t>& basic_string<wchar_t>::assign(const wchar_t*);
}

namespace XG { namespace Game { namespace Menu {
using Common::Message::MsgData;

// Declared by address; their bodies were not read.
void sub_1402c7560(OggyBase* self, int index, int value);  // adds a draw job
std::wstring sub_1402e4830(int button);                    // markup of a button

extern const char* g_popup_ult_files_1414bfd78[2];  // POPUP_XVS.iggy, .iggytex
extern const char* g_popup_ult_heading_1414bfd88;   // "BHD_MSG_00_009"
extern const char* g_popup_ult_text_1414bfd90;      // "BHD_MSG_00_010"
extern const wchar_t* g_popup_ult_empty_1414bfd98;  // L""

namespace {
// Which text an entry shows and what its choice means.
const int s_order[PopupUlt::kEntryNum] = {0, 1, 2};

inline int GetOrder(int number) {
    if (number >= 0 && number < PopupUlt::kEntryNum) return s_order[number];
    return -1;
}

inline const wchar_t* GetText(const PopupUlt::Content& content, const char* key) {
    const wchar_t* text = nullptr;
    if (content.messages) text = reinterpret_cast<const wchar_t*>(MsgData::ResolveTextA(content.messages, key, 0));
    return text;
}
}  // namespace

PopupUlt::PopupUlt()
    : OggyBaseSe(2, 10), m_selected210(-1), m_is_picked318(0), m_is_finished31c(0), m_is_close_requested320(0) {
    for (int i = 0; i < 2; ++i) {
        SetSourceCharacterFile(i, g_popup_ult_files_1414bfd78[i], 1, 1);
    }
    SetFileIndices(0, 1);
    OggyBaseSe::vf05();
    sub_1402c75d0(0x13);
    sub_1402c7560(this, 0x17, 0xffffd);
}

PopupUlt::~PopupUlt() {}

void PopupUlt::vf14(const OggyEventPrefix* event) {
    if (event->value_count < 1) return;
    if (event->value_type != 4) return;
    m_is_picked318 = 1;
    m_is_finished31c = 1;
    m_selected210 = static_cast<int>(event->first_number);
}

void PopupUlt::vf17(const OggyEventPrefix* event) {
    if (event->value_count < 1) return;
    if (static_cast<int>(event->first_number) != 0) return;
    m_selected210 = static_cast<int>(reinterpret_cast<const EventNumbersPrefix*>(event)->second_number);
}

void PopupUlt::RequestClose() { m_is_close_requested320 = 1; }

int PopupUlt::GetSelected() { return GetOrder(m_selected210); }

int PopupUlt::IsFinished() { return m_is_finished31c; }

void PopupUlt::OnRequest(Battle::HudMessageRequest& request) {
    switch (request.kind) {
    case Battle::HudMessageRequest::ASK:
        if (m_is_finished31c) {
            SetLeaving(0);
        } else {
            request.is_refused = 1;
            SetLeaving(1);
        }
        break;
    case Battle::HudMessageRequest::GRANT:
        SetWaiting(0);
        break;
    }
}

void PopupUlt::Open(const Content& content) {
    const wchar_t* heading = GetText(content, g_popup_ult_heading_1414bfd88);
    if (heading) {
        m_heading278 = heading;
    } else {
        m_heading278 = g_popup_ult_empty_1414bfd98;
    }
    SetWideStringSlotValue(0, m_heading278.c_str());

    {
        const wchar_t* texts[kEntryNum] = {GetText(content, g_popup_ult_text_1414bfd90),
                                           content.entries[0].text, content.entries[1].text};
        for (int i = 0; i < kEntryNum; ++i) {
            m_texts218[i].assign(g_popup_ult_empty_1414bfd98, wcslen(g_popup_ult_empty_1414bfd98));
            const int order = GetOrder(i);
            if (order != -1 && order < _countof(texts) && texts[order]) m_texts218[i] = texts[order];
            SetWideStringSlotValue(i + 1, m_texts218[i].c_str());
        }
    }

    if (content.entries[2].text) {
        m_note298 = content.entries[2].text;
    } else {
        m_note298 = g_popup_ult_empty_1414bfd98;
    }
    SetWideStringSlotValue(4, m_note298.c_str());

    for (int i = 0; i < kEntryNum; ++i) {
        m_buttons2b8[i] = sub_1402e4830(content.entries[i].button) + L" ";
        SetWideStringSlotValue(i + 5, m_buttons2b8[i].c_str());
    }
    SetIntegerSlotValue(8, 0);
    SetIntegerSlotValue(9, content.value38);
    SetWaiting(1);
}

void PopupUlt::vf09(float elapsed) {
    if (m_is_waiting) return;
    if (!m_ui40) {
        if (OggyBaseSe::vf07()) OggyBaseSe::vf08(1, -1, -1);
        return;
    }
    OggyBaseSe::vf09(elapsed);
    if (m_is_picked318 || m_is_close_requested320) {
        m_is_picked318 = 0;
        m_is_close_requested320 = 0;
        SetIntegerSlotValue(8, 1);
    }
}

}}}  // namespace XG::Game::Menu
