#include "XG/Heap.h"
#include "XG/HeapManager.h"
#include "Game/Menu/BulletinBoardUI.h"
#include "Game/Menu/BulletinBoard.h"

#include "Game/Common/KeyboardSystem.h"
#include "Game/Common/Pad/CSystem.h"
#undef FindText  // a macro of the Windows headers, a member name below

namespace std {
// Out of line in the game.
extern template basic_string<wchar_t>& basic_string<wchar_t>::assign(const wchar_t*);  // 0x14019d500
extern template basic_string<wchar_t>::~basic_string();                        // 0x140049330
}

namespace XG { namespace Game { namespace Menu {
namespace {
enum { KEY_LEFT = 0xcb, KEY_RIGHT = 0xcd };
enum { SOUND_PAGE = 4 };
}  // namespace

BulletinBoard::BulletinBoard() : m_page78(0), m_ui80(nullptr), m_is_closing88(1) {
    SetState(&BulletinBoard::StateNone);
}

inline BulletinBoard::~BulletinBoard() {
    if (m_ui80) {
        delete m_ui80;
        m_ui80 = nullptr;
    }
}

void BulletinBoard::Draw(Eva::EmDrawContext* context) {
    if (m_ui80) m_ui80->vf11(context);
}

void BulletinBoard::Close() {
    m_is_closing88 = 1;
}

int BulletinBoard::IsClosed() {
    return m_ui80 == nullptr;
}

int BulletinBoard::IsClosing() {
    return m_ui80 && m_is_closing88;
}

void BulletinBoard::StatePageEnd() {
    if (m_is_closing88) {
        SetState(&BulletinBoard::StateEnd);
        return;
    }
    if (m_ui80->IsPageEnded()) {
        m_ui80->SetContent(m_pages60[m_page78].m_kind, m_pages60[m_page78].m_first08.c_str(),
                           m_pages60[m_page78].m_second28.c_str(), m_pages60[m_page78].m_third48.c_str());
        m_ui80->PageStart();
        SetState(&BulletinBoard::StatePageStart);
    }
}

void BulletinBoard::StatePageStart() {
    if (m_is_closing88) {
        SetState(&BulletinBoard::StateEnd);
        return;
    }
    if (m_ui80->IsPageStarted()) SetState(&BulletinBoard::StateShow);
}

void BulletinBoard::StateEnd() {
    if (GetPrevCount() == 0) m_ui80->End();
    if (m_ui80->IsEnded()) {
        if (m_ui80) {
            delete m_ui80;
            m_ui80 = nullptr;
        }
        SetState(&BulletinBoard::StateNone);
    }
}

void BulletinBoard::StateLoad() {
    if (GetPrevCount() == 0) m_ui80->Load();
    if (m_ui80->IsLoaded()) SetState(&BulletinBoard::StateStart);
}

void BulletinBoard::StateShow() {
    if (m_is_closing88) {
        SetState(&BulletinBoard::StateEnd);
        return;
    }
    if (m_pages60.size() == 0) return;
    const unsigned int count = m_pages60.size();
    unsigned int page = m_page78;
    int direction = 0;
    if (Common::Pad::IsLeftHeld() || Common::Keyboard::IsPressed(KEY_LEFT)) {
        page = (page - 1 + count) % count;
        direction = 1;
    }
    if (Common::Pad::IsRightHeld() || Common::Keyboard::IsPressed(KEY_RIGHT)) {
        page = (page + 1) % count;
        direction = 2;
    }
    if (page != m_page78) {
        m_page78 = page;
        if (count >= 2) m_ui80->SetPage(page + 1, count, direction);
        m_ui80->PageEnd();
        m_ui80->PlayIndexedMenuSound(SOUND_PAGE);
        SetState(&BulletinBoard::StatePageEnd);
    }
}

void BulletinBoard::StateStart() {
    if (GetPrevCount() == 0) {
        m_ui80->Open();
        m_ui80->SetTitle(m_ui80->FindText(L"BOD_STR_00_000"));
        m_page78 = 0;
        if (m_pages60.size() == 0) {
            m_ui80->SetContentNone(m_ui80->FindText(L"BOD_STR_01_000"));
            m_ui80->SetPage(0, 0, 0);
        } else {
            const Page& page = m_pages60[m_page78];
            m_ui80->SetContent(page.m_kind, page.m_first08.c_str(), page.m_second28.c_str(), page.m_third48.c_str());
            if (m_pages60.size() < 2) {
                m_ui80->SetPage(0, 0, 0);
            } else {
                m_ui80->SetPage(m_page78 + 1, m_pages60.size(), 0);
            }
        }
        m_ui80->PageShow();
        m_ui80->Start();
    }
    if (m_ui80->IsStarted()) SetState(&BulletinBoard::StateShow);
}

void BulletinBoard::SetPage(unsigned int index, int kind, const wchar_t* first, const wchar_t* second,
                            const wchar_t* third) {
    m_pages60[index].m_kind = kind;
    m_pages60[index].m_first08 = first;
    m_pages60[index].m_second28 = second;
    m_pages60[index].m_third48 = third;
}

void BulletinBoard::SetPageCount(unsigned int count) {
    m_pages60.resize(count);
}

void BulletinBoard::Open() {
    if (m_ui80) {
        delete m_ui80;
        m_ui80 = nullptr;
    }
    m_ui80 = XG_NEW BulletinBoardUI;
    m_is_closing88 = 0;
    SetState(&BulletinBoard::StateLoad);
}

void BulletinBoard::Update(float elapsed) {
    Common::Procedure::SingleBase::Update();
    if (m_ui80) m_ui80->vf09(elapsed);
}
}}}  // namespace XG::Game::Menu
