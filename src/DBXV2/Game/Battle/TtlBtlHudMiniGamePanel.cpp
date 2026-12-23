#include "XG/Heap.h"
#include "Game/Battle/TtlBtlHudMiniGame.h"

#include "Eva/EmSprite.h"
#include "Game/Common/TtlSoundUtil.h"
#include "Game/Event/TtlBattleCommon.h"
#include "Game/Sprite/System.h"

namespace XG {
namespace Game {
namespace Battle {

namespace {
enum {
    CUE_START = 0x39,
    CUE_CHARGED = 0x3a,
    CUE_STOP = 0x3b,
    CUE_WINNER = 0x3c,

    // The digits are in one picture, ten for each team and ten for a gauge that
    // has stopped.
    DIGITS_TEAM_1 = 10,
    DIGITS_STOPPED = 20
};

const unsigned char s_unknown_digit = 20;

inline void PlaySprite(Sprite::Sprite* sprite) {
    if (sprite != nullptr) {
        sprite->SetFrame(0.0f);
        sprite->SetPaused(0);
        sprite->SetVisible(1);
    }
}

// Goes on after the last loop of the animation.
inline void EndSprite(Sprite::Sprite* sprite) {
    if (sprite != nullptr) {
        sprite->SetFrame(100.0f);
        sprite->SetPaused(0);
    }
}

inline void HoldSprite(Sprite::Sprite* sprite) {
    if (sprite != nullptr) {
        sprite->SetPaused(1);
        sprite->SetVisible(1);
    }
}

inline void HideSprite(Sprite::Sprite* sprite) {
    if (sprite != nullptr) {
        sprite->SetPaused(1);
        sprite->SetVisible(0);
    }
}
}  // namespace

const int TtlBtlHudMiniGamePanel::s_nodes[TEAM_COUNT][PLACE_COUNT][PART_COUNT] = {
    {
        {6, 18, 34, 35, 36, 37},
        {7, 18, 34, 35, 36, 37},
        {8, 18, 34, 35, 36, 37},
        {9, 19, 38, 39, 40, 41},
        {10, 16, 26, 27, 28, 29},
        {10, 17, 30, 31, 32, 33},
    },
    {
        {11, 22, 50, 51, 52, 53},
        {12, 22, 50, 51, 52, 53},
        {13, 22, 50, 51, 52, 53},
        {14, 23, 54, 55, 56, 57},
        {15, 20, 42, 43, 44, 45},
        {15, 21, 46, 47, 48, 49},
    },
};

inline void TtlBtlHudMiniGamePanel::Release() {
    m_setup10 = 0;
    for (Sprite::Sprite*& sprite : m_sprites20) {
        if (sprite != nullptr) {
            delete sprite;
            sprite = nullptr;
        }
    }
}

inline void TtlBtlHudMiniGamePanel::Reset() {
    m_frame14 = 0.0f;
    m_number68 = 0;
    m_digit_count6c = 0;
    m_digits70.clear();
    m_time_nowa0 = 0;
    m_time_enda4 = 0;
    m_unkb0 = 0;
    m_shownb4 = 0;
    m_chargingbc = 0;
    m_finishedc0 = 0;
    m_hiddenb8 = 0;
    m_unka8 = 0;
    SetPlace(m_place18, m_teamac);
}

TtlBtlHudMiniGamePanel::TtlBtlHudMiniGamePanel()
    : m_setup10(0),
      m_frame14(0.0f),
      m_place18(0),
      m_sprites20(),
      m_nodes50(),
      m_number68(0),
      m_digit_count6c(0),
      m_digits70(),
      m_team_icon88(0),
      m_position90(Eva::EmMathConst::vZero),
      m_time_nowa0(0),
      m_time_enda4(0),
      m_unka8(0),
      m_teamac(0),
      m_unkb0(0),
      m_shownb4(0),
      m_hiddenb8(0),
      m_chargingbc(0),
      m_finishedc0(0) {
    for (Sprite::Sprite*& sprite : m_sprites20) sprite = nullptr;
    Release();
    Reset();
    for (int& node : m_nodes50) node = -1;
}

TtlBtlHudMiniGamePanel::~TtlBtlHudMiniGamePanel() {
    Release();
}

inline void TtlBtlHudMiniGamePanel::Draw(Eva::EmDrawContext* context) {
    if (!m_shownb4) return;
    for (int i = 0; i < PART_COUNT; ++i) {
        Sprite::Sprite* sprite = m_sprites20[i];
        const int node = m_nodes50[i];
        if (sprite == nullptr || node < 0) continue;
        int is_visible = 1;
        float frame = m_frame14;
        float icon = -1.0f;
        Eva::EmVector position = Eva::EmMathConst::vZero;
        Eva::EmColor32 color(0);
        position.v = _mm_add_ps(position.v, m_position90.v);
        if (i >= PART_DIGITS && i < PART_DIGITS + DIGIT_COUNT) {
            const int digit = i - PART_DIGITS;
            is_visible = m_digit_count6c - 1 >= digit;
            if (static_cast<int>(m_digits70.size()) > digit) icon = static_cast<float>(m_digits70[digit]);
            if (m_hiddenb8) is_visible = 0;
        }
        if (i == PART_TEAM) {
            icon = static_cast<float>(m_team_icon88);
            if (m_hiddenb8) is_visible = 0;
        }
        if (m_finishedc0) frame = -1.0f;
        if (is_visible) {
            sprite->Draw(node, frame, icon, -1.0f, -1.0f, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, nullptr, &position.x, &color, 0,
                         nullptr);
        }
    }
}

__forceinline void TtlBtlHudMiniGamePanel::ChangePlace(int place, int team) {
    m_place18 = place;
    m_teamac = team;
    for (int i = 0; i < PART_COUNT; ++i) m_nodes50[i] = s_nodes[m_teamac][m_place18][i];
    if (m_sprites20[PART_FRAME] != nullptr) {
        Sprite::sub_140365d00(&m_position90, nullptr, nullptr, nullptr, m_sprites20[PART_FRAME], m_nodes50[PART_FRAME], 0.0f,
                              0.0f, 0.0f, 0);
    }
    m_team_icon88 = m_teamac != 0;
}

void TtlBtlHudMiniGamePanel::SetPlace(int place, int team) {
    ChangePlace(place, team);
}

void TtlBtlHudMiniGamePanel::SetNumber(int number) {
    m_number68 = number;
    m_unkb0 = 0;
    if (number >= 0) {
        m_digits70.clear();
        for (int i = 0; i < DIGIT_COUNT; ++i) {
            const int digit = number % 10;
            m_digits70.push_back(m_teamac == 1 ? digit + DIGITS_TEAM_1 : digit);
            number /= 10;
        }
        m_digit_count6c = 1;
        for (int i = DIGIT_COUNT - 1; i > 0; --i) {
            if (m_digits70[i] > 0) {
                m_digit_count6c = i + 1;
                break;
            }
        }
        m_shownb4 = 1;
    } else {
        m_shownb4 = 0;
    }
}

// The gauge of the other player: only its place is known.
inline void TtlBtlHudMiniGamePanel::SetUnknown() {
    m_unkb0 = 1;
    m_number68 = 0;
    m_digit_count6c = DIGIT_COUNT;
    m_digits70.clear();
    for (int i = 0; i < DIGIT_COUNT; ++i) m_digits70.push_back(s_unknown_digit);
    m_shownb4 = 1;
}

// The bar is full after a quarter of the time.
inline void TtlBtlHudMiniGamePanel::SetTime(int frame, int frame_count) {
    if (m_shownb4) {
        m_time_nowa0 = frame;
        m_time_enda4 = frame_count;
        const int charge = frame_count >> 2;
        m_chargingbc = charge > frame;
        if (charge > frame) {
            m_frame14 = static_cast<float>(frame) * 30.0f / static_cast<float>(charge);
        } else {
            m_frame14 = 30.0f;
        }
    }
}

inline void TtlBtlHudMiniGamePanel::Setup(void* provider, void* auxiliary) {
    if (m_setup10) return;
    for (int i = 0; i < PART_COUNT; ++i) {
        if (m_sprites20[i] == nullptr) {
            Sprite::Sprite* sprite = new (nullptr, -1, nullptr) Sprite::Sprite();
            sprite->Bind(provider, auxiliary);
            sprite->SetFrame(0.0f);
            sprite->SetPaused(1);
            sprite->SetVisible(1);
            m_sprites20[i] = sprite;
        }
    }
    m_setup10 = 1;
}

void TtlBtlHudMiniGamePanel::Update(float seconds) {
    int is_over = 1;
    for (int i = 0; i < PART_COUNT; ++i) {
        Sprite::Sprite* sprite = m_sprites20[i];
        if (sprite != nullptr && m_nodes50[i] >= 0) {
            if (sprite->IsFinished(m_nodes50[i], -1.0f)) {
                sprite->SetPaused(1);
            } else {
                sprite->UpdateFrame();
                is_over = 0;
            }
        }
    }
    if (is_over) {
        ChangePlace(m_place18, m_teamac);
        m_shownb4 = 0;
        m_finishedc0 = 0;
        m_unka8 = 0;
    }
}

// Only the full gauge plays an end, the others disappear.
inline void TtlBtlHudMiniGamePanel::Finish() {
    if (m_finishedc0 || !m_shownb4) return;
    if (m_place18 == PLACE_FULL) {
        m_finishedc0 = 1;
        if (m_teamac == 0) {
            m_nodes50[0] = 10;
            m_nodes50[1] = 17;
            m_nodes50[2] = 30;
            m_nodes50[3] = 31;
            m_nodes50[4] = 32;
            m_nodes50[5] = 33;
        } else {
            m_nodes50[0] = 15;
            m_nodes50[1] = 21;
            m_nodes50[2] = 46;
            m_nodes50[3] = 47;
            m_nodes50[4] = 48;
            m_nodes50[5] = 49;
        }
        Sprite::sub_140365d00(&m_position90, nullptr, nullptr, nullptr, m_sprites20[PART_FRAME], m_nodes50[PART_FRAME], 0.0f,
                              0.0f, 0.0f, 0);
        for (Sprite::Sprite*& sprite : m_sprites20) {
            sprite->SetFrame(0.0f);
            sprite->SetPaused(0);
        }
    } else {
        m_shownb4 = 0;
    }
}

inline void TtlBtlHudMiniGame::Release() {
    m_setup10 = 0;
    for (Sprite::Sprite*& sprite : m_sprites20) {
        if (sprite != nullptr) {
            delete sprite;
            sprite = nullptr;
        }
    }
}

TtlBtlHudMiniGame::TtlBtlHudMiniGame()
    : m_setup10(0),
      m_frame14(0.0f),
      m_state18(STATE_OFF),
      m_sprites20(),
      m_nodes100(),
      m_winner_icons1d0(),
      m_stoppedba0(),
      m_readyba8(0),
      m_unkbac(0),
      m_score_setbb0(),
      m_play_cuebb8(0) {
    for (Sprite::Sprite*& sprite : m_sprites20) sprite = nullptr;
    Release();
    Reset();
    for (int& node : m_nodes100) node = -1;
}

TtlBtlHudMiniGame::~TtlBtlHudMiniGame() {
    Release();
}

void TtlBtlHudMiniGame::SetScore(int team, int score) {
    m_score_setbb0[team] = 1;
    m_stoppedba0[team] = 1;
    m_scores170[team].value00 = score;
    Menu::sub_1408a4a70(CUE_STOP);
}

void TtlBtlHudMiniGame::Draw(Eva::EmDrawContext* context) {
    if (m_state18 == STATE_OFF) return;
    for (ptrdiff_t i = 0; i < PART_COUNT; ++i) {
        Sprite::Sprite* sprite = m_sprites20[i];
        const int node = m_nodes100[i];
        if (sprite == nullptr || node < 0) continue;
        Eva::EmVector position = Eva::EmMathConst::vZero;
        float icon = -1.0f;
        Eva::EmColor32 color(0);
        if (i >= PART_SCORE_0 && i < PART_COUNT) {
            const int team = i < PART_SCORE_1 ? 0 : 1;
            const ptrdiff_t digit = i - (i >= PART_SCORE_1 ? PART_SCORE_1 + 1 : PART_SCORE_0 + 1);
            if (digit >= 0) {
                position.v = _mm_add_ps(position.v, _mm_load_ps(m_scores170[team].position20));
                icon = static_cast<float>(m_scores170[team].digits08[digit]);
            }
        } else if (i == PART_3) {
            icon = 0.0f;
        } else if (i == PART_SIDE) {
            icon = Event::g_141581440->GetSide() ? 1.0f : 2.0f;
        } else if (i == PART_WINNER_0) {
            icon = m_winner_icons1d0[0];
        } else if (i == PART_WINNER_1) {
            icon = m_winner_icons1d0[1];
        }
        sprite->Draw(node, -1.0f, icon, -1.0f, -1.0f, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, nullptr, &position.x, &color, 0,
                     nullptr);
    }
    for (auto& panels : m_panels1e0) {
        for (TtlBtlHudMiniGamePanel& panel : panels) panel.Draw(context);
    }
}

int TtlBtlHudMiniGame::IsFull(int team) {
    return m_panels1e0[team][TtlBtlHudMiniGamePanel::PLACE_FULL].IsShown() && !m_stoppedba0[team];
}

int TtlBtlHudMiniGame::IsBusy() {
    return m_state18 != STATE_OFF;
}

int TtlBtlHudMiniGame::IsStopping(int team) {
    return m_stoppedba0[team];
}

int TtlBtlHudMiniGame::IsReady() {
    return m_readyba8;
}

int TtlBtlHudMiniGame::IsWinnerShown() {
    return m_state18 == STATE_WINNER_SHOWN;
}

int TtlBtlHudMiniGame::IsStopped(int team) {
    return m_stoppedba0[team] && !m_score_setbb0[team];
}

int TtlBtlHudMiniGame::IsFinished() {
    if (!m_stoppedba0[0] || !m_stoppedba0[1]) return 0;
    const int parts[] = {PART_STOP_0, PART_STOP_1, PART_STOP_2, PART_STOP_3};
    for (int part : parts) {
        Sprite::Sprite* sprite = m_sprites20[part];
        if (sprite != nullptr && !(sprite->GetFrameFloat() >= 30.0f)) return 0;
    }
    return 1;
}

void TtlBtlHudMiniGame::Start(int score0, int score1) {
    if (m_state18 != STATE_OFF) return;
    m_scores170[0].value00 = score0;
    m_scores170[1].value00 = score1;
    Open();
    Menu::sub_1408a4a70(CUE_START);
}

void TtlBtlHudMiniGame::Close() {
    if (m_state18 != STATE_WINNER_SHOWN) return;
    const int parts[] = {PART_0, PART_1, PART_3, PART_SIDE, PART_WINNER_0, PART_WINNER_1};
    for (int part : parts) {
        if (Sprite::Sprite* sprite = m_sprites20[part]) {
            sprite->SetFrame(100.0f);
            sprite->SetPaused(0);
            sprite->SetVisible(1);
        }
    }
    for (int team = 0; team < TEAM_COUNT; ++team) {
        for (int i = 0; i < SCORE_PARTS; ++i) EndSprite(m_sprites20[(team == 0 ? PART_SCORE_0 : PART_SCORE_1) + i]);
    }
    HideSprite(m_sprites20[PART_WINNER]);
    m_frame14 = 100.0f;
    m_state18 = STATE_CLOSE;
}

void TtlBtlHudMiniGame::Reset() {
    m_frame14 = 0.0f;
    m_state18 = STATE_OFF;
    for (int team = 0; team < TEAM_COUNT; ++team) {
        m_scores170[team].value00 = 0;
        m_scores170[team].digit_count04 = 0;
        m_scores170[team].digits08.clear();
        m_winner_icons1d0[team] = -1.0f;
        m_stoppedba0[team] = 0;
        m_score_setbb0[team] = 0;
    }
    m_readyba8 = 0;
    m_unkbac = 0;
    m_hiddenbbc = 0;
    for (int i = 0; i < PART_COUNT; ++i) {
        if (Sprite::Sprite* sprite = m_sprites20[i]) {
            sprite->SetFrame(0.0f);
            sprite->SetPaused(1);
            sprite->SetVisible(0);
        }
    }
    for (auto& panels : m_panels1e0) {
        for (TtlBtlHudMiniGamePanel& panel : panels) panel.Reset();
    }
}

// The gauges of this player show the values from the highest to the lowest, that
// of the other player only how far it is.
void TtlBtlHudMiniGame::SetGauge(int team, const TtlGaugeParam* param) {
    static const int s_values[TtlBtlHudMiniGamePanel::PLACE_COUNT] = {4, 3, 2, 1, 1, 0};
    static const int s_places[TtlGaugeParam::kValueCount] = {5, 4, 2, 1, 0};
    if (!param->m_remote) {
        const int is_stopped = m_stoppedba0[team];
        for (int i = 0; i < sizeof(s_values) / sizeof(s_values[0]); ++i) {
            if (!is_stopped) m_panels1e0[team][i].SetNumber(param->m_values[s_values[i]]);
            const int was_charging = m_panels1e0[team][i].IsCharging();
            if (was_charging || !is_stopped) {
                m_panels1e0[team][i].SetTime(param->m_frame, param->m_frame_count);
                if (was_charging && !m_panels1e0[team][i].IsCharging()) m_play_cuebb8 = 1;
            }
        }
    } else {
        int level = TtlGaugeParam::kValueCount - 1;
        for (int i = TtlGaugeParam::kValueCount - 1; i >= 0; --i) {
            if (0 <= param->m_values[i]) level = i;
        }
        const int place = s_places[level];
        for (ptrdiff_t i = 0; i < TtlBtlHudMiniGamePanel::PLACE_COUNT; ++i) {
            TtlBtlHudMiniGamePanel& panel = m_panels1e0[team][i];
            const int was_charging = panel.IsCharging();
            if (place < i) {
                panel.SetNumber(-1);
            } else {
                panel.SetUnknown();
            }
            panel.SetTime(param->m_frame, param->m_frame_count);
            if (was_charging && !panel.IsCharging()) m_play_cuebb8 = 1;
        }
    }
    if (0 <= param->m_values[1] && !m_panels1e0[team][TtlBtlHudMiniGamePanel::PLACE_FULL].IsCharging()) {
        if (m_sprites20[PART_WAIT] != nullptr) m_sprites20[PART_WAIT]->SetVisible(1);
    }
}

void TtlBtlHudMiniGame::SetHidden(int hidden) {
    m_hiddenbbc = hidden;
    for (auto& panels : m_panels1e0) {
        for (TtlBtlHudMiniGamePanel& panel : panels) panel.SetHidden(hidden);
    }
}

void TtlBtlHudMiniGame::Setup(void* provider, void* auxiliary) {
    if (m_setup10) return;
    for (int i = 0; i < PART_COUNT; ++i) {
        if (m_sprites20[i] == nullptr) {
            Sprite::Sprite* sprite = new (nullptr, -1, nullptr) Sprite::Sprite();
            sprite->Bind(provider, auxiliary);
            sprite->SetFrame(0.0f);
            sprite->SetPaused(1);
            sprite->SetVisible(0);
            m_sprites20[i] = sprite;
        }
    }
    m_nodes100[PART_0] = 0;
    m_nodes100[PART_1] = 1;
    m_nodes100[PART_START] = 2;
    m_nodes100[PART_3] = 3;
    m_nodes100[PART_SIDE] = 4;
    m_nodes100[PART_FINISH] = 5;
    m_nodes100[PART_WAIT] = 72;
    m_nodes100[PART_STOP_0] = 66;
    m_nodes100[PART_STOP_1] = 67;
    m_nodes100[PART_STOP_2] = 24;
    m_nodes100[PART_STOP_3] = 25;
    m_nodes100[PART_WINNER_0] = 68;
    m_nodes100[PART_WINNER_1] = 69;
    m_nodes100[PART_WINNER] = 71;
    m_nodes100[PART_SCORE_0] = 58;
    m_nodes100[PART_SCORE_0 + 1] = 60;
    m_nodes100[PART_SCORE_0 + 2] = 61;
    m_nodes100[PART_SCORE_0 + 3] = 62;
    m_nodes100[PART_SCORE_0 + 4] = 63;
    m_nodes100[PART_SCORE_0 + 5] = 64;
    m_nodes100[PART_SCORE_0 + 6] = 65;
    m_nodes100[PART_SCORE_1] = 59;
    m_nodes100[PART_SCORE_1 + 1] = 60;
    m_nodes100[PART_SCORE_1 + 2] = 61;
    m_nodes100[PART_SCORE_1 + 3] = 62;
    m_nodes100[PART_SCORE_1 + 4] = 63;
    m_nodes100[PART_SCORE_1 + 5] = 64;
    m_nodes100[PART_SCORE_1 + 6] = 65;
    for (int team = 0; team < TEAM_COUNT; ++team) {
        const int part = team == 0 ? PART_SCORE_0 : PART_SCORE_1;
        const int node = m_nodes100[part];
        if (Sprite::Sprite* sprite = m_sprites20[part]) {
            Sprite::sub_140365d00(reinterpret_cast<Eva::EmVector*>(m_scores170[team].position20), nullptr, nullptr, nullptr, sprite, node,
                                  0.0f, 0.0f, 0.0f, 0);
        }
    }
    for (int team = 0; team < TEAM_COUNT; ++team) {
        for (int i = 0; i < TtlBtlHudMiniGamePanel::PLACE_COUNT; ++i) {
            m_panels1e0[team][i].Setup(provider, auxiliary);
            m_panels1e0[team][i].SetPlace(i, team);
        }
    }
    m_setup10 = 1;
}

void TtlBtlHudMiniGame::ShowWinner(int team) {
    if (m_sprites20[PART_WAIT] != nullptr) m_sprites20[PART_WAIT]->SetVisible(0);
    if (team == 0) {
        m_winner_icons1d0[0] = 0.0f;
        m_winner_icons1d0[1] = 1.0f;
    } else {
        m_winner_icons1d0[0] = 1.0f;
        m_winner_icons1d0[1] = 0.0f;
    }
    m_nodes100[PART_WINNER] = team == 0 ? 70 : 71;
    Finish();
}

void TtlBtlHudMiniGame::Update(float seconds) {
    UpdateState(seconds);
    const float frames = seconds * 60.0f;
    for (int i = 0; i < PART_COUNT; ++i) {
        m_sprites20[i]->SetFrameDelta(frames);
        m_sprites20[i]->UpdateFrame();
    }
    if (m_play_cuebb8) {
        Menu::sub_1408a4a70(CUE_CHARGED);
        m_play_cuebb8 = 0;
    }
}

__forceinline void TtlBtlHudMiniGame::ChangeDigits(int team) {
    Score& score = m_scores170[team];
    int rest = score.value00;
    score.digits08.clear();
    for (int i = 0; i < DIGIT_COUNT; ++i) {
        score.digits08.push_back(rest % 10);
        rest /= 10;
    }
    int count = 1;
    for (int i = DIGIT_COUNT - 1; i > 0; --i) {
        if (score.digits08[i] > 0) {
            count = i + 1;
            break;
        }
    }
    score.digit_count04 = count;
    int first = 0;
    if (m_stoppedba0[team]) {
        first = DIGITS_STOPPED;
    } else if (team == 1) {
        first = DIGITS_TEAM_1;
    }
    for (unsigned char& digit : score.digits08) digit += first;
    const ptrdiff_t first_part = team == 0 ? PART_SCORE_0 + 1 : PART_SCORE_1 + 1;
    for (int i = 0; i < DIGIT_COUNT; ++i) {
        if (Sprite::Sprite* sprite = m_sprites20[first_part + i]) {
            if (score.digit_count04 > i) {
                sprite->SetVisible(1);
            } else {
                sprite->SetVisible(0);
            }
        }
    }
}

void TtlBtlHudMiniGame::UpdateDigits(int team) {
    ChangeDigits(team);
}

void TtlBtlHudMiniGame::Finish() {
    const int parts[] = {PART_STOP_0, PART_STOP_1, PART_STOP_2, PART_STOP_3};
    for (int part : parts) HideSprite(m_sprites20[part]);
    for (auto& panels : m_panels1e0) {
        for (TtlBtlHudMiniGamePanel& panel : panels) panel.Finish();
    }
    EndSprite(m_sprites20[PART_FINISH]);
    m_state18 = STATE_FINISH;
}

void TtlBtlHudMiniGame::Open() {
    for (int team = 0; team < TEAM_COUNT; ++team) ChangeDigits(team);
    for (int i = PART_SCORE_0; i < PART_COUNT; ++i) {
        if (Sprite::Sprite* sprite = m_sprites20[i]) {
            sprite->SetFrame(0.0f);
            sprite->SetPaused(0);
        }
    }
    const int parts[] = {PART_0, PART_1, PART_3, PART_SIDE, PART_FINISH};
    for (int part : parts) PlaySprite(m_sprites20[part]);
    m_readyba8 = 0;
    m_frame14 = 0.0f;
    m_state18 = STATE_OPENING;
}

void TtlBtlHudMiniGame::UpdateState(float seconds) {
    const float frames = seconds * 60.0f;
    switch (m_state18) {
        case STATE_OPENING:
            m_frame14 += frames;
            if (m_frame14 >= 41.0f) {
                for (int i = PART_SCORE_0; i < PART_COUNT; ++i) {
                    if (m_sprites20[i] != nullptr) m_sprites20[i]->SetPaused(1);
                }
                const int parts[] = {PART_0, PART_1, PART_3, PART_SIDE, PART_FINISH};
                for (int part : parts) HoldSprite(m_sprites20[part]);
                m_state18 = STATE_OPENING;
                PlaySprite(m_sprites20[PART_START]);
                m_frame14 = 0.0f;
                m_state18 = STATE_START;
            }
            break;
        case STATE_START:
            m_frame14 += frames;
            if (m_frame14 >= 80.0f) {
                HideSprite(m_sprites20[PART_START]);
                m_readyba8 = 1;
                m_state18 = STATE_CHARGE;
            }
            break;
        case STATE_CHARGE:
            for (int team = 0; team < TEAM_COUNT; ++team) {
                if (m_score_setbb0[team] && !m_panels1e0[team][TtlBtlHudMiniGamePanel::PLACE_FULL].IsCharging()) {
                    m_score_setbb0[team] = 0;
                    UpdateDigits(team);
                    m_stoppedba0[team] = 1;
                    const int parts[TEAM_COUNT][2] = {{PART_STOP_0, PART_STOP_2}, {PART_STOP_1, PART_STOP_3}};
                    for (int part : parts[team]) PlaySprite(m_sprites20[part]);
                }
            }
            break;
        case STATE_FINISH: {
            int is_over = 1;
            for (auto& panels : m_panels1e0) {
                for (TtlBtlHudMiniGamePanel& panel : panels) {
                    if (panel.IsShown()) {
                        panel.Update(seconds);
                        is_over = 0;
                    }
                }
            }
            if (is_over) {
                const int parts[] = {PART_WINNER_0, PART_WINNER_1};
                for (int part : parts) PlaySprite(m_sprites20[part]);
                PlaySprite(m_sprites20[PART_WINNER]);
                m_frame14 = 0.0f;
                m_state18 = STATE_WINNER;
                Menu::sub_1408a4a70(CUE_WINNER);
            }
            break;
        }
        case STATE_WINNER:
            m_frame14 += frames;
            if (m_frame14 >= 20.0f) {
                const int stopped[] = {PART_STOP_0, PART_STOP_1};
                for (int part : stopped) HideSprite(m_sprites20[part]);
                const int parts[] = {PART_WINNER_0, PART_WINNER_1};
                for (int part : parts) HoldSprite(m_sprites20[part]);
                m_state18 = STATE_WINNER_SHOWN;
            }
            break;
        case STATE_CLOSE:
            m_frame14 += frames;
            if (m_frame14 >= 110.0f) Reset();
            break;
    }
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
