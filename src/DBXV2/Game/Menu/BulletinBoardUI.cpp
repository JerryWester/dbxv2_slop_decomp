#include "XG/Heap.h"
#include "XG/OggyDataValues.h"
#include "Game/Common/Message/File.h"
#include "Game/Menu/BulletinBoardUI.h"
#include <cstddef>
#include <cstring>

namespace XG { namespace Game {
void sub_1402ab5d0(wchar_t* output, std::size_t count, const wchar_t* format, ...);  // formatted print

namespace Menu {
namespace {

// GUESS: name. The 32-byte value that a function of the movie returns.
struct UiResult {
    int type;
    int unknown04;
    int unknown08;
    int unknown0c;
    double number;
    void* unknown18;
};
static_assert(sizeof(UiResult) == 0x20, "UI value size");

}  // namespace

const Common::Message::MsgData* sub_14066d140(OggyBase* self);  // loaded message data

extern const char* g_bulletin_board_functions[14];  // dat_1414bacc0: "SetTitle", "SetContent", ...

BulletinBoardUI::BulletinBoardUI() : OggyBaseSe(2, 10) {
    vf03();
    m_is_requested1f0 = 0;
    m_page1f4 = -1;
    std::memset(m_members1f8, 0, sizeof(m_members1f8));
}

inline void BulletinBoardUI::ReleaseMovie() {
    ReleaseUiMovie();
    std::memset(m_members1f8, 0, sizeof(m_members1f8));
}

inline void BulletinBoardUI::Unload() {
    ReleaseMovie();
    sub_1402c8200();
    m_is_requested1f0 = 0;
}

inline BulletinBoardUI::~BulletinBoardUI() {
    Unload();
    vf04();
}

inline void BulletinBoardUI::Call(int function) {
    if (m_ui40 != nullptr) {
        m_ui40->interface->set_member(m_ui40, m_members1f8[function], nullptr, 0, nullptr);
    }
}

void BulletinBoardUI::Load() {
    Unload();
    SetSourceCharacterFile(0, "data/ui/iggy/BULLETINBOARD.iggy", 1, 0);
    SetSourceCharacterFile(1, "data/ui/iggy/BULLETINBOARD.iggytex", 1, 0);
    SetFileIndices(0, 1);
    SetMessageSourceFile("data/msg/menu_board_text", 1);
    vf05();
    m_is_requested1f0 = 1;
}

int BulletinBoardUI::IsLoaded() {
    if (m_is_requested1f0 == 0) {
        return 0;
    }
    return vf07();
}

void BulletinBoardUI::Open() {
    ReleaseMovie();
    vf08(0, -1, -1);
    const char** name = g_bulletin_board_functions;
    std::uintptr_t* member = m_members1f8;
    for (int i = 0; i < kMovieFunctionCount; ++i) {
        *member++ = m_ui40->interface->lookup(m_ui40, *name++);
    }
}

const wchar_t* BulletinBoardUI::FindText(const wchar_t* key) {
    using Common::Message::MsgData;
    const MsgData* data = sub_14066d140(this);
    const unsigned int index = MsgData::FindEntryW(sub_14066d140(this), key);
    if (index < MsgData::GetCount(data)) {
        return static_cast<const wchar_t*>(MsgData::GetText(data, index, 0));
    }
    return key;
}

void BulletinBoardUI::End() {
    Call(kEnd);
}

void BulletinBoardUI::PageShow() {
    Call(kPageShow);
}

void BulletinBoardUI::PageStart() {
    Call(kPageStart);
}

int BulletinBoardUI::IsEnded() {
    if (m_ui40 != nullptr) {
        UiResult result = {};
        if (m_ui40->interface->set_member(m_ui40, m_members1f8[kIsEnded], &result, 0, nullptr)) {
            OggyDataValues values(1);
            values.SetValue(0, &result);
            return values.IsNonzero(0);
        }
    }
    return 1;
}

int BulletinBoardUI::IsStarted() {
    if (m_ui40 != nullptr) {
        UiResult result = {};
        if (m_ui40->interface->set_member(m_ui40, m_members1f8[kIsStarted], &result, 0, nullptr)) {
            OggyDataValues values(1);
            values.SetValue(0, &result);
            return values.IsNonzero(0);
        }
    }
    return 1;
}

int BulletinBoardUI::IsPageEnded() {
    if (m_ui40 != nullptr) {
        UiResult result = {};
        if (m_ui40->interface->set_member(m_ui40, m_members1f8[kPageIsEnded], &result, 0, nullptr)) {
            OggyDataValues values(1);
            values.SetValue(0, &result);
            return values.IsNonzero(0);
        }
    }
    return 1;
}

int BulletinBoardUI::IsPageStarted() {
    if (m_ui40 != nullptr) {
        UiResult result = {};
        if (m_ui40->interface->set_member(m_ui40, m_members1f8[kPageIsStarted], &result, 0, nullptr)) {
            OggyDataValues values(1);
            values.SetValue(0, &result);
            return values.IsNonzero(0);
        }
    }
    return 1;
}

void BulletinBoardUI::SetTitle(const wchar_t* text) {
    if (m_ui40 != nullptr) {
        OggyDataValues values(1);
        values.SetWideString(0, text);
        auto* interface = m_ui40->interface;
        interface->set_member(m_ui40, m_members1f8[kSetTitle], nullptr, values.GetCount(), values.GetData());
    }
}

void BulletinBoardUI::SetContent(int index, const wchar_t* first, const wchar_t* second, const wchar_t* third) {
    if (m_ui40 != nullptr) {
        OggyDataValues values(4);
        values.SetInt64(0, static_cast<long long>(index) + 1);
        values.SetWideString(1, first);
        values.SetWideString(2, second);
        values.SetWideString(3, third);
        auto* interface = m_ui40->interface;
        interface->set_member(m_ui40, m_members1f8[kSetContent], nullptr, values.GetCount(), values.GetData());
    }
}

void BulletinBoardUI::SetContentNone(const wchar_t* text) {
    if (m_ui40 != nullptr) {
        OggyDataValues values(1);
        values.SetWideString(0, text);
        auto* interface = m_ui40->interface;
        interface->set_member(m_ui40, m_members1f8[kSetContentNone], nullptr, values.GetCount(), values.GetData());
    }
}

void BulletinBoardUI::SetPage(int page, int count, int value) {
    if (m_ui40 != nullptr) {
        do {
            if (count == 0) {
                m_ui40->interface->set_member(m_ui40, m_members1f8[kSetPageNone], nullptr, 0, nullptr);
                m_page1f4 = -1;
                break;
            }
            OggyDataValues values(2);
            wchar_t text[0x20];
            sub_1402ab5d0(text, 0x20, L"%d/%d", page, count);
            values.SetWideString(0, text);
            values.SetInt64(1, value);
            auto* interface = m_ui40->interface;
            interface->set_member(m_ui40, m_members1f8[kSetPage], nullptr, values.GetCount(), values.GetData());
            m_page1f4 = page;
        } while (false);
    }
}
}  // namespace Menu
}}  // namespace XG::Game
