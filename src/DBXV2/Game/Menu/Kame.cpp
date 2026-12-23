#include "XG/Heap.h"
#include "Game/Menu/Kame.h"
#include "Game/Menu/ButtonGuide.h"
#include "Game/Menu/CmnList.h"
#include "Game/Menu/TitleCmn.h"

namespace std {
extern template basic_string<wchar_t>::basic_string(const wchar_t*);  // 0x1401ca950
}

namespace XG { namespace Game { namespace Menu {
void sub_1402c7560(OggyBase* self, int index, int value);  // adds a draw job
const wchar_t* sub_14066d170(OggyBase* self, const wchar_t* key, int first, int second);  // text of a message
int sub_1403bdba0(const CmnList* list);  // GUESS: the chosen entry

// GUESS: name. View of the menu service that owns the title bar.
struct MenuService {
    TitleCmn* GetTitle();  // 0x140668cc0
};
extern MenuService* g_1415681d0;

Kame::Kame() : OggyBaseSe(0, 0), m_list238(nullptr), m_guide240(nullptr), m_is_finished248(0), m_result24c(kResultNone) {
    SetState(&Kame::StateLoad);
    sub_1402c75d0(0x13);
    sub_1402c7560(this, 0x17, 1);
}

Kame::~Kame() {
    Finish();
}

void Kame::Finish() {
    m_is_finished248 = 1;
    if (m_guide240 != nullptr) {
        delete m_guide240;
        m_guide240 = nullptr;
    }
    if (m_list238 != nullptr) {
        delete m_list238;
        m_list238 = nullptr;
    }
    SetState(nullptr);
}

int Kame::GetResult() const { return m_result24c; }
int Kame::IsFinished() const { return m_is_finished248; }

void Kame::vf09(float elapsed) {
    Common::Procedure::Single<Kame>::Update();
    if (m_list238 != nullptr) m_list238->vf09(elapsed);
    if (m_guide240 != nullptr) m_guide240->vf09(elapsed);
}

void Kame::vf11(Eva::EmDrawContext* context) {
    if (m_list238 != nullptr) m_list238->vf11(context);
    if (m_guide240 != nullptr) m_guide240->vf11(context);
}

void Kame::StateLoad() {
    if (GetPrevCount() == 0) {
        SetMessageSourceFile("data/msg/private_space_text", 1);
        OggyBase::vf05();
    }
    if (OggyBase::vf07()) {
        g_1415681d0->GetTitle()->SetValueAndTitle(0x35, 0x6a);
        SetState(&Kame::StateSelect);
    }
}

void Kame::StateSelect() {
    if (GetPrevCount() == 0) {
        SetStep(0);
    }
    if (GetStep() == 0) {
        if (m_list238 != nullptr && m_list238->IsSuspended()) {
            if (m_list238 != nullptr) {
                delete m_list238;
                m_list238 = nullptr;
            }
        }
        if (m_list238 == nullptr) {
            m_list238 = XG_NEW CmnList(2);
            m_list238->AddItem(sub_14066d170(this, L"KAM_STR_00_000", 0, 0), 1, 0);
            m_list238->AddItem(sub_14066d170(this, L"KAM_STR_00_001", 0, 0), 1, 0);
            m_list238->Refresh(-1, -1, 0, 1);
            if (m_guide240 != nullptr) {
                delete m_guide240;
                m_guide240 = nullptr;
            }
            m_guide240 = XG_NEW ButtonGuide();
            m_guide240->SetGuide(5, 0, 0);
            SetStep(1);
        }
    } else if (GetStep() == 1) {
        if (m_list238->GetMenuFlag1()) {
            m_guide240->SetGuide(0, 0, 0);
            int selected = -1;
            if (m_list238->GetMenuFlag2()) {
                selected = sub_1403bdba0(m_list238);
            }
            switch (selected) {
            case 0: m_result24c = kResultFirst; break;
            case 1: m_result24c = kResultSecond; break;
            default: m_result24c = kResultNone; break;
            }
            SetState(&Kame::StateClose);
        }
    }
}

void Kame::StateClose() {
    if (GetPrevCount() == 0) {
        g_1415681d0->GetTitle()->SetTitleEnd();
    }
    if (m_list238 != nullptr && m_list238->IsSuspended()) {
        if (m_list238 != nullptr) {
            delete m_list238;
            m_list238 = nullptr;
        }
    }
    if (m_list238 == nullptr) {
        Finish();
    }
}
} } }  // namespace XG::Game::Menu
