#include "XG/Heap.h"
#include "Game/Battle/TtlBtlHudSkill.h"

#include "Eva/EmSprite.h"
#include "Game/Battle/INetworkEvent.h"
#include "Game/Common/Pad/CSystem.h"
#include "Game/Event/TtlBattleCommon.h"

namespace XG {
namespace Game {
namespace Battle {

// GUESS: the keys that the player has chosen.
struct SkillKeyConfig {
    int GetKey();  // folded: 0x1400431a0
};
extern SkillKeyConfig* g_141568150;
extern NeNetworkManager* g_14157f0b0;

int sub_1402ed9f0(int unk0, int key);  // whether a key is held
int sub_1402eda50();                   // whether the first key of the player is held

const TtlBtlHudSkill::Record TtlBtlHudSkill::s_records[TEAM_COUNT][TYPE_COUNT] = {
    {
        {0, 2, 3, 3, 0.0f, 15.0f, 100.0f, 115.0f, 15.0f, -1.0f, 15.0f},
        {1, 6, 7, 8, 0.0f, 15.0f, 100.0f, 115.0f, 60.0f, 100.0f, 15.0f},
    },
    {
        {0, 4, 5, 5, 1.0f, 15.0f, 100.0f, 115.0f, 15.0f, 0.0f, 15.0f},
        {1, 9, 10, 11, 1.0f, 15.0f, 100.0f, 115.0f, 60.0f, 100.0f, 15.0f},
    },
};

inline void TtlBtlHudSkill::Release() {
    m_setup08 = 0;
    for (Sprite::Sprite*& sprite : m_sprites18) {
        if (sprite != nullptr) {
            delete sprite;
            sprite = nullptr;
        }
    }
}

__forceinline void TtlBtlHudSkill::ShowState(int state) {
    if (m_record38 == nullptr || state == m_state10) return;
    m_state10 = state;
    const int back_node = m_record38->back_node00;
    int sign_node = -1;
    float back_frame = 0.0f;
    int is_back_paused = 1;
    int is_sign_paused = 1;
    int is_visible = 0;
    switch (state) {
        case STATE_OFF: {
            Event::TtlBattleScene* scene = Event::g_1415681c0->m_scene;
            if (scene != nullptr) {
                TtlHudDetailWindow* window = &scene->m_detail_window;
                if (window->IsBusy()) window->Close();
            }
            break;
        }
        case STATE_OPEN:
            sign_node = m_record38->open_node04;
            is_back_paused = 0;
            is_sign_paused = 0;
            is_visible = 1;
            break;
        case STATE_STAY:
            sign_node = m_record38->stay_node08;
            back_frame = m_record38->stay_frame14;
            is_sign_paused = m_type30 == 0;
            is_visible = 1;
            break;
        case STATE_CLOSE:
            sign_node = m_record38->close_node0c;
            back_frame = m_record38->close_frame18;
            is_back_paused = 0;
            is_sign_paused = 0;
            is_visible = 1;
            break;
    }
    m_nodes28[PART_BACK] = back_node;
    m_nodes28[PART_SIGN] = sign_node;
    Sprite::Sprite* back = m_sprites18[PART_BACK];
    Sprite::Sprite* sign = m_sprites18[PART_SIGN];
    back->SetPaused(is_back_paused);
    back->SetVisible(is_visible);
    back->SetFrame(back_frame);
    sign->SetPaused(is_sign_paused);
    sign->SetVisible(is_visible);
    sign->SetFrame(0.0f);
}

TtlBtlHudSkill::TtlBtlHudSkill()
    : m_unk0c(0),
      m_state10(STATE_OFF),
      m_sprites18(),
      m_nodes28(),
      m_type30(0),
      m_record38(nullptr),
      m_time_over40(0),
      m_stay_time44(0.0f),
      m_time_limit48(0.0f),
      m_input_wait4c(0.0f),
      m_time50(0.0f),
      m_input_ready54(0) {
    for (Sprite::Sprite*& sprite : m_sprites18) sprite = nullptr;
    Release();
    Close();
    for (int& node : m_nodes28) node = -1;
}

TtlBtlHudSkill::~TtlBtlHudSkill() {
    Release();
}

void TtlBtlHudSkill::Draw(Eva::EmDrawContext* context) {
    if (m_state10 == STATE_OFF) return;
    for (ptrdiff_t i = 0; i < PART_COUNT; ++i) {
        Sprite::Sprite* sprite = m_sprites18[i];
        const int node = m_nodes28[i];
        if (sprite == nullptr || node < 0) continue;
        float icon = -1.0f;
        Eva::EmVector position = Eva::EmMathConst::vZero;
        Eva::EmColor32 color(0);
        if (i == PART_BACK && m_record38 != nullptr) icon = m_record38->icon10;
        sprite->Draw(node, -1.0f, icon, -1.0f, -1.0f, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, nullptr, &position.x, &color, 0,
                     nullptr);
    }
}

int TtlBtlHudSkill::IsFinished() {
    return m_state10 == STATE_OFF;
}

void TtlBtlHudSkill::Close() {
    if (m_record38 != nullptr) {
        ShowState(STATE_OFF);
    } else {
        m_unk0c = 0;
        m_state10 = STATE_OFF;
        m_input_wait4c = 0.0f;
        m_input_ready54 = 0;
    }
    m_type30 = 0;
    m_record38 = nullptr;
    m_time_over40 = 0;
}

void TtlBtlHudSkill::Setup(void* provider, void* auxiliary) {
    if (m_setup08) return;
    for (int i = 0; i < PART_COUNT; ++i) {
        if (m_sprites18[i] == nullptr) {
            Sprite::Sprite* sprite = new (nullptr, -1, nullptr) Sprite::Sprite();
            sprite->Bind(provider, auxiliary);
            sprite->SetFrame(0.0f);
            sprite->SetPaused(1);
            sprite->SetVisible(0);
            m_sprites18[i] = sprite;
        }
    }
    m_setup08 = 1;
}

void TtlBtlHudSkill::Start(int type, int team, float time) {
    if (!IsFinished()) return;
    m_type30 = type;
    m_record38 = &s_records[team][type];
    m_time_limit48 = time > 0.0f ? time : 4.0f;
    m_input_wait4c = 0.5f;
    m_time50 = 0.0f;
    m_input_ready54 = 0;
    ShowState(STATE_OPEN);
}

void TtlBtlHudSkill::Update(float seconds) {
    UpdateState(seconds);
    if (m_state10 != STATE_OFF) m_time50 += seconds;
    if (!m_input_ready54) {
        m_input_wait4c = m_input_wait4c - seconds > 0.0f ? m_input_wait4c - seconds : 0.0f;
        if (m_input_wait4c == 0.0f) m_input_ready54 = 1;
    }
    for (int i = 0; i < PART_COUNT; ++i) m_sprites18[i]->UpdateFrame();
}

void TtlBtlHudSkill::ChangeState(int state) {
    ShowState(state);
}

// A button ends the sign at once. In a network game the battle waits for the
// rest of the time.
void TtlBtlHudSkill::UpdateState(float seconds) {
    Sprite::Sprite* sign = m_sprites18[PART_SIGN];
    if (sign == nullptr) return;
    const float frame = sign->GetFrameFloat();
    int is_key = 0;
    if (sub_1402eda50() || sub_1402ed9f0(0, g_141568150->GetKey())) is_key = 1;
    switch (m_state10) {
        case STATE_OPEN:
            if (m_input_ready54 && (Common::Pad::IsDecidePressed() || Common::Pad::IsCancelPressed() || is_key)) {
                ChangeState(STATE_OFF);
                return;
            }
            if (frame >= m_record38->open_time20) {
                ShowState(STATE_STAY);
                m_stay_time44 = 0.0f;
            }
            break;
        case STATE_STAY:
            if (m_input_ready54 && (Common::Pad::IsDecidePressed() || Common::Pad::IsCancelPressed() || is_key)) {
                ShowState(STATE_OFF);
                return;
            }
            m_stay_time44 += seconds;
            if (m_stay_time44 >= m_time_limit48) m_time_over40 = 1;
            if (frame >= m_record38->stay_time24) {
                if (m_time_over40) {
                    ShowState(STATE_CLOSE);
                    Event::TtlBattleScene* scene = Event::g_1415681c0->m_scene;
                    if (scene != nullptr) {
                        TtlHudDetailWindow* window = &scene->m_detail_window;
                        if (window->IsBusy()) window->RequestClose();
                    }
                    m_time_over40 = 0;
                } else {
                    sign->SetFrame(0.0f);
                }
            }
            break;
        case STATE_CLOSE:
            if (m_input_ready54 && (Common::Pad::IsDecidePressed() || Common::Pad::IsCancelPressed() || is_key)) {
                if (g_14157f0b0->IsConnected()) {
                    Event::g_141581440->Func913990(m_record38->open_time20 * (1.0f / 30.0f) + 4.0f - m_time50);
                }
                ChangeState(STATE_OFF);
                return;
            }
            if (frame >= m_record38->close_time28) ChangeState(STATE_OFF);
            break;
    }
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
