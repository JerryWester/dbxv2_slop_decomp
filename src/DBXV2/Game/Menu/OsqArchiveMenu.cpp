#include "XG/Heap.h"
#include "Game/Menu/OsqArchiveMenu.h"
#include "Game/Battle/CharacterFileHandle.h"
#include "Game/Common/FileSystemAccess.h"
#include "Game/Common/Message/File.h"
#include "Game/Menu/ButtonGuide.h"
#include "Game/Menu/CmnList.h"
#include "Game/Menu/TextUtil.h"

namespace std {
extern template basic_string<wchar_t>& basic_string<wchar_t>::assign(const wchar_t*, size_type);  // 0x1401ba050
extern template basic_string<char>& basic_string<char>::assign(const char*, size_type);           // 0x140041b20
extern template basic_string<char>& basic_string<char>::append(const char*, size_type);           // 0x14007a740
}

namespace XG { namespace Game {
const char* sub_1402b9940();  // language suffix
int sub_1404c13a0(int chara);  // GUESS: the character of the number of a partner

namespace Menu {
void sub_14018bda0(std::vector<int>& values);  // GUESS: also gives back the memory
int sub_1403bdba0(const CmnList* list);  // GUESS: the chosen entry

// GUESS: name. View of the menu service that owns the texts.
struct MenuService {
    TextTables* GetTexts();  // 0x140668cb0
};
extern MenuService* g_1415681d0;

// GUESS: name (dat_1414bf068).
const wchar_t* g_archive_text_keys[] = {L"QUE_DLG_06_000", L"QUE_STR_04_013"};

// Numbers of the partners.
enum { kChara11 = 0x11, kChara2d = 0x2d, kChara2e = 0x2e };

// Also gives back the memory.
static inline void ReleaseDemos(std::vector<Common::CmnDemoEntry>& demos) {
    std::vector<Common::CmnDemoEntry>().swap(demos);
}

OsqArchiveMenu::~OsqArchiveMenu() { Release(); }

void OsqArchiveMenu::Draw(Eva::EmDrawContext* context) {
    if (m_list1e8) m_list1e8->vf11(context);
    if (m_guide1f0) m_guide1f0->vf11(context);
    if (m_menu1f8) m_menu1f8->vf11(context);
}

void OsqArchiveMenu::Request() {
    Release();
    m_is_loading48 = 1;
    m_is_loaded4c = 0;
    SetState(&OsqArchiveMenu::StateLoad);
}

void OsqArchiveMenu::Release() {
    m_flow200.Release();
    if (m_menu1f8) {
        delete m_menu1f8;
        m_menu1f8 = nullptr;
    }
    if (m_guide1f0) {
        delete m_guide1f0;
        m_guide1f0 = nullptr;
    }
    if (m_list1e8) {
        delete m_list1e8;
        m_list1e8 = nullptr;
    }
    m_factory190.Release();
    ReleaseDemos(m_demos178);
    sub_14018bda0(m_values68);
    if (m_messages218) {
        Common::ReleaseFile(m_messages218);
        m_messages218 = nullptr;
    }
    m_is_loading48 = 0;
    m_is_loaded4c = 0;
    m_is_finished50 = 1;
    SetState(&OsqArchiveMenu::StateWait);
}

const void* OsqArchiveMenu::GetDemo() { return m_demo80.GetSetting(); }

const wchar_t* OsqArchiveMenu::GetCharaName(int chapter, int chara) {
    TextTables* texts = g_1415681d0->GetTexts();
    if (chara == kChara11) {
        if (chapter != 1 && chapter != 4 && chapter != 5 && chapter != 7 && chapter != 10) {
            if (chapter != 2 && chapter != 3 && chapter != 6) return texts->GetCharaNameByKey(L"chara_MST_000");
            chara = kChara2d;
        }
    }
    return texts->GetCharaName(sub_1404c13a0(chara), 0);
}

const wchar_t* OsqArchiveMenu::GetText(int id) {
    typedef Common::Message::MsgData MsgData;
    const MsgData* data = static_cast<const MsgData*>(m_messages218->GetData());
    const wchar_t* key = g_archive_text_keys[id];
    if (MsgData::FindEntryW(data, key) >= MsgData::GetCount(data)) return key;
    return MsgData::ResolveTextW(data, key, 0);
}

void OsqArchiveMenu::StateWait() {}

void OsqArchiveMenu::StateOpen() { SetState(&OsqArchiveMenu::StateSelectChapter); }

void OsqArchiveMenu::StateLoad() {
    if (GetPrevCount() == 0) {
        if (m_guide1f0) {
            delete m_guide1f0;
            m_guide1f0 = nullptr;
        }
        m_guide1f0 = XG_NEW ButtonGuide();
        m_flow200.Reset();
        m_flow200.Request();
        m_factory190.Request();
        std::string path("data/msg/menu_quest_reception_");
        path += sub_1402b9940();
        path += ".msg";
        m_messages218 = Common::RequestFile(path.c_str(), 1, 0x80);
    }
    if (m_messages218->IsLoaded() && m_flow200.IsLoaded() && m_factory190.IsLoaded() && m_guide1f0->vf07()) {
        m_flow200.Finish();
        m_is_loading48 = 0;
        m_is_loaded4c = 1;
        SetState(&OsqArchiveMenu::StateWait);
    }
}

// The scenario belongs to one partner or to one of the others.
void OsqArchiveMenu::StateSelectGroup() {
    if (GetPrevCount() == 0) {
        TextTables* texts = g_1415681d0->GetTexts();
        if (m_list1e8) {
            delete m_list1e8;
            m_list1e8 = nullptr;
        }
        m_list1e8 = XG_NEW CmnList(2);
        m_list1e8->AddItem(GetText(kTextOther), 1, 0);
        m_list1e8->AddItem(texts->GetCharaName(sub_1404c13a0(kChara2e), 0), 1, 0);
        m_list1e8->Refresh(-1, -1, 0, 1);
        SetStep(0);
    }
    if (GetStep() == 0) {
        if (m_list1e8->GetMenuFlag1()) {
            if (!m_list1e8->GetMenuFlag2() || sub_1403bdba0(m_list1e8) == 1) m_guide1f0->SetGuide(0, 0, 0);
            SetStep(1);
        }
    } else if (m_list1e8->IsSuspended()) {
        if (m_list1e8->GetMenuFlag2()) {
            if (sub_1403bdba0(m_list1e8) == 1) {
                m_is_finished50 = 1;
                m_is_decided54 = 1;
                m_chara60 = kChara2e;
                SetState(&OsqArchiveMenu::StateWait);
            } else {
                SetState(&OsqArchiveMenu::StateSelectChara);
            }
        } else {
            m_is_finished50 = 1;
            m_is_decided54 = 0;
            m_chara60 = -1;
            SetState(&OsqArchiveMenu::StateWait);
        }
        if (m_list1e8) {
            delete m_list1e8;
            m_list1e8 = nullptr;
        }
    }
}

void OsqArchiveMenu::Open() {
    m_is_reopened58 = 0;
    m_chapter5c = -1;
    m_chara60 = -1;
    m_demo80.Clear();
    ReleaseDemos(m_demos178);
    m_is_finished50 = 0;
    m_is_decided54 = 0;
    m_guide1f0->SetGuide(5, 0, 0);
    SetState(&OsqArchiveMenu::StateOpen);
}

void OsqArchiveMenu::Reopen(int chapter) {
    m_is_reopened58 = 1;
    m_chapter5c = chapter;
    m_chara60 = -1;
    m_demo80.Clear();
    m_is_finished50 = 0;
    m_is_decided54 = 0;
    m_guide1f0->SetGuide(5, 0, 0);
    SetState(&OsqArchiveMenu::StateReopen);
}

void OsqArchiveMenu::Update(float delta) {
    Common::Procedure::SingleBase::Update();
    if (m_list1e8) m_list1e8->vf09(delta);
    if (m_guide1f0) m_guide1f0->vf09(delta);
    if (m_menu1f8) m_menu1f8->vf09(delta);
}
}}}  // namespace XG::Game::Menu
