#include "XG/Heap.h"
#include "Game/Lobby/CLobbyGenericMenu.h"
#include "Game/Common/Procedure/Single.h"
#include "Game/Menu/LobbyHudChapter.h"

namespace XG { namespace Game { namespace Menu {
// Only what the lobby needs of it; Event/Archive.h has a view with the methods.
// RTTI names Single<OnlineScenario> and Menu::OggyBase (+0x50) as the parents.
class OnlineScenario : public Common::Procedure::Single<OnlineScenario>, public OggyBase {
public:
    explicit OnlineScenario(int value);  // 0x14062e4b0
    ~OnlineScenario() override;

private:
    unsigned char m_unknown230[0x4800 - 0x230];
};
static_assert(sizeof(OnlineScenario) == 0x4800, "observed allocation");
}}}  // namespace XG::Game::Menu

namespace XG { namespace Game { namespace Lobby {

CLobbyGenericMenu::CLobbyGenericMenu() : m_result08(kResultNone), m_menu10(nullptr) {}

inline CLobbyGenericMenu::~CLobbyGenericMenu() {
    if (m_menu10) {
        delete m_menu10;
        m_menu10 = nullptr;
    }
}

void CLobbyGenericMenu::OpenChapter(int kind, const wchar_t* text) {
    Menu::LobbyHudChapter* menu = new (nullptr, -1, nullptr) Menu::LobbyHudChapter();
    menu->SetChapter(kind, text);
    m_menu10 = menu;
    m_result08 = kResultNone;
}

void CLobbyGenericMenu::OpenOnlineScenario(int value) {
    m_menu10 = new (nullptr, -1, nullptr) Menu::OnlineScenario(value);
    m_result08 = kResultNone;
}

void CLobbyGenericMenu::Draw(Eva::EmDrawContext* context) {
    if (m_menu10) m_menu10->vf11(context);
}

std::string& CLobbyGenericMenu::GetText() { return m_text38; }

int CLobbyGenericMenu::IsFinished() { return m_result08 != kResultNone; }

int CLobbyGenericMenu::HasMenu() { return m_menu10 != nullptr; }

void CLobbyGenericMenu::Close() {
    if (m_menu10) {
        delete m_menu10;
        m_menu10 = nullptr;
    }
}

void CLobbyGenericMenu::Update(float elapsed) {
    if (!m_menu10) return;
    m_menu10->vf09(elapsed);
    if (m_menu10->IsSuspended()) {
        m_result08 = m_menu10->GetMenuFlag2() ? kResultFlag2 : kResultClosed;
    }
}

}}}  // namespace XG::Game::Lobby
