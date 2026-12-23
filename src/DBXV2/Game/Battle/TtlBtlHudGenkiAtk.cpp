#include "XG/Heap.h"
#include "Game/Battle/TtlBtlHudGenkiAtk.h"

#include <string>
#include <vector>
#include "Game/Event/TtlBattleCommon.h"
#include "Game/Sprite/System.h"
#include "Game/TtlMessageData.h"
#include "Log/Manager.h"

namespace XG {
namespace Game {
namespace Battle {

int sub_14090d010(int team);  // whether it is 0 or 1
const wchar_t* sub_1402e5260(const wchar_t* text, int first, int second, int third, int fourth);

// Where the texts stand. Nothing in this class sets them.
extern float g_14158f24c;
extern float g_14158f250;
// 30 frames, the time of a full ball. Another function of the HUD uses it too.
extern float g_1414c3c3c;

const int TtlBtlHudGenkiAtk::s_teams[TEAM_COUNT] = {0, 1};
const int TtlBtlHudGenkiAtk::s_team_parts[TEAM_COUNT][6] = {
    {PART_ONES_0, PART_TENS_0, PART_HUNDREDS_0, 12, PART_NAME_0, 23},
    {PART_ONES_1, PART_TENS_1, PART_HUNDREDS_1, 16, PART_NAME_1, 24},
};

namespace {
const char* const LOG_NAME = "Ttl GenkiPhase";
}  // namespace

TtlBtlHudGenkiAtk::TtlBtlHudGenkiAtk()
    : m_setup10(0),
      m_state14(STATE_OFF),
      m_step18(0),
      m_frame1c(0.0f),
      m_percents20{0, 0},
      m_is_first_side24(0),
      m_positions430{Eva::EmMathConst::vZero, Eva::EmMathConst::vZero} {
    Release();
    Reset();
}

TtlBtlHudGenkiAtk::~TtlBtlHudGenkiAtk() {
    Release();
}

void TtlBtlHudGenkiAtk::ClearTexts() {
    for (HudText& text : m_texts450) {
        text.SetText(L"", 1);
        text.SetVisible(0);
    }
}

void TtlBtlHudGenkiAtk::DrawTexts(Eva::EmDrawContext* context) {
    if (m_state14 == STATE_OFF) return;
    for (HudText& text : m_texts450) {
        if (text.IsReady()) text.Draw(context);
    }
}

void TtlBtlHudGenkiAtk::Draw() {
    if (m_state14 == STATE_OFF) return;
    for (Part& part : m_parts28) {
        const Eva::EmVector position = sub_14090d010(part.m_team14) ? m_positions430[part.m_team14] : Eva::EmMathConst::vZero;
        if (part.m_sprite00 == nullptr) continue;
        part.m_sprite00->DrawSimple(part.m_node08, -1.0f, &position.x, 1.0f, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f, nullptr,
                                    part.m_value18, -1.0f, -1.0f, nullptr, 0);
    }
}

void TtlBtlHudGenkiAtk::Release() {
    for (Part& part : m_parts28) {
        if (part.m_sprite00 != nullptr) {
            delete part.m_sprite00;
            part.m_sprite00 = nullptr;
        }
    }
    for (HudText& text : m_texts450) {
        if (text.IsReady()) text.Release();
    }
    m_setup10 = 0;
}

char TtlBtlHudGenkiAtk::GetPercent(int team) {
    if (sub_14090d010(team)) return m_percents20[team];
    return 0;
}

int TtlBtlHudGenkiAtk::IsActive(int team) {
    return sub_14090d010(team) && m_percents20[team] >= 0;
}

int TtlBtlHudGenkiAtk::IsReady() {
    switch (m_state14) {
        case STATE_OFF:
            return 1;
        case STATE_TITLE:
            if (80.0f < m_frame1c) return 1;
            break;
        case STATE_GROW:
            if (m_step18 >= 1 && g_1414c3c3c < m_frame1c) return 1;
            break;
        case STATE_FULL:
            if (g_1414c3c3c + 40.0f < m_frame1c) return 1;
            break;
        case STATE_CLOSE:
            if (20.0f < m_frame1c) return 1;
            break;
        case STATE_THROW: {
            float end = 0.0f;
            if (m_percents20[0] == FULL_PERCENT) end = 75.0f;
            if (m_percents20[1] == FULL_PERCENT) end = 75.0f;
            if (end < m_frame1c) return 1;
            break;
        }
        case STATE_THROW_END:
            if (5.0f < m_frame1c) return 1;
            break;
    }
    return 0;
}

// The second digit is hidden below 10 percent and the third below 100.
void TtlBtlHudGenkiAtk::ShowTeamParts(int team, float start, float end) {
    if (!sub_14090d010(team)) return;
    for (unsigned int index : s_team_parts[team]) {
        if (index < PART_NAME_0) m_parts28[index].m_team14 = team;
        ShowPart(index, start, end);
        if (index == PART_TENS_0 || index == PART_TENS_1) {
            if (m_percents20[team] < 10) m_parts28[index].m_sprite00->SetVisible(0);
        } else if (index == PART_HUNDREDS_0 || index == PART_HUNDREDS_1) {
            if (m_percents20[team] < 100) m_parts28[index].m_sprite00->SetVisible(0);
        }
    }
}

void TtlBtlHudGenkiAtk::ShowPart(unsigned int index, float start, float end) {
    if (index >= PART_COUNT) return;
    Part& part = m_parts28[index];
    Sprite::Sprite* sprite = part.m_sprite00;
    if (sprite == nullptr) return;
    sprite->SetFrame(start);
    sprite->SetPaused(0);
    sprite->SetVisible(1);
    part.m_start0c = start;
    part.m_end10 = end;
}

void TtlBtlHudGenkiAtk::Reset() {
    ChangeState(STATE_OFF);
    ClearTexts();
    m_step18 = 0;
    m_frame1c = 0.0f;
    for (char& percent : m_percents20) percent = 0;
}

void TtlBtlHudGenkiAtk::ChangeState(unsigned int state) {
    if (state == m_state14) return;
    m_state14 = state;
    m_step18 = 0;
    m_frame1c = 0.0f;
    switch (state) {
        case STATE_OFF:
            for (Part& part : m_parts28) HidePart(part.m_node08);
            break;
        case STATE_TITLE:
            ShowPart(PART_TITLE, 0.0f, 80.0f);
            break;
        case STATE_GROW:
            HidePart(PART_TITLE);
            if (IsActive(0)) {
                ShowPart(PART_BALL_OPEN_0, 0.0f, 20.0f);
                ShowTeamParts(0, 0.0f, 20.0f);
            }
            if (IsActive(1)) {
                ShowPart(PART_BALL_OPEN_1, 0.0f, 20.0f);
                ShowTeamParts(1, 0.0f, 20.0f);
            }
            break;
        case STATE_FULL:
            if (m_percents20[0] == FULL_PERCENT) {
                HidePart(PART_BALL_0);
                ShowPart(PART_BALL_FULL_0, 0.0f, 40.0f);
                ShowPart(PART_FLASH_0, 0.0f, 35.0f);
                ShowTeamParts(0, 50.0f, 70.0f);
            }
            if (m_percents20[1] == FULL_PERCENT) {
                HidePart(PART_BALL_1);
                ShowPart(PART_BALL_FULL_1, 0.0f, 40.0f);
                ShowPart(PART_FLASH_1, 0.0f, 35.0f);
                ShowTeamParts(1, 50.0f, 70.0f);
            }
            break;
        case STATE_CLOSE:
            if (m_percents20[0] == FULL_PERCENT) {
                HidePart(PART_BALL_FULL_0);
                HidePart(PART_FLASH_0);
            } else {
                HidePart(PART_BALL_0);
            }
            if (m_percents20[1] == FULL_PERCENT) {
                HidePart(PART_BALL_FULL_1);
                HidePart(PART_FLASH_1);
            } else {
                HidePart(PART_BALL_1);
            }
            if (IsActive(0)) {
                ShowPart(PART_BALL_CLOSE_0, 0.0f, 20.0f);
                ShowTeamParts(0, 100.0f, 120.0f);
            }
            if (IsActive(1)) {
                ShowPart(PART_BALL_CLOSE_1, 0.0f, 20.0f);
                ShowTeamParts(1, 100.0f, 120.0f);
            }
            break;
        case STATE_THROW:
            ClearTexts();
            if (m_percents20[0] == FULL_PERCENT) {
                m_parts28[PART_WINDOW].m_value18 = 0.0f;
                ShowPart(PART_THROW_0, 0.0f, 75.0f);
                ShowPart(PART_WINDOW, 0.0f, 5.0f);
                TtlMessageData* data = Event::g_141581440->GetMessageData();
                std::vector<std::wstring> lines;
                data->GetLines(0, L"TB_GENKIPHASE_000", lines);
                const unsigned int count = lines.size() > TEXT_COUNT ? TEXT_COUNT : static_cast<unsigned int>(lines.size());
                for (unsigned int i = 0; i < count; ++i) {
                    const std::wstring& line = lines[i];
                    m_texts450[i].SetText(sub_1402e5260(line.c_str(), 24, 0, -1, -1), 1);
                    m_texts450[i].SetVisible(1);
                    ShowPart(PART_LINE + i, 0.0f, 5.0f);
                }
            }
            if (m_percents20[1] == FULL_PERCENT) {
                const float side = m_is_first_side24 ? 1.0f : 0.0f;
                m_parts28[PART_WINDOW].m_value18 = 1.0f;
                m_parts28[PART_THROW_1].m_value18 = side;
                ShowPart(PART_THROW_1, 0.0f, 75.0f);
            }
            break;
        case STATE_THROW_END:
            if (m_parts28[PART_WINDOW].m_sprite00 != nullptr && m_parts28[PART_WINDOW].m_sprite00->IsVisible()) {
                ShowPart(PART_WINDOW, 100.0f, 105.0f);
            }
            for (unsigned int i = 0; i < TEXT_COUNT; ++i) {
                Sprite::Sprite* sprite = m_parts28[PART_LINE + i].m_sprite00;
                if (sprite != nullptr && sprite->IsVisible()) ShowPart(PART_LINE + i, 100.0f, 105.0f);
            }
            break;
        case STATE_RESULT: {
            ClearTexts();
            const wchar_t* name = Event::g_141581440->Func9196E0(m_percents20[0] == FULL_PERCENT)
                                      ? L"TB_GENKIPHASE_001"
                                      : L"TB_GENKIPHASE_002";
            TtlMessageData* data = Event::g_141581440->GetMessageData();
            {
                std::vector<std::wstring> lines;
                data->GetLines(0, name, lines);
                const unsigned int count = lines.size() > TEXT_COUNT ? TEXT_COUNT : static_cast<unsigned int>(lines.size());
                for (unsigned int i = 0; i < count; ++i) {
                    m_texts450[i].SetText(lines[i].c_str(), 1);
                    m_texts450[i].SetVisible(1);
                    ShowPart(PART_LINE + i, 0.0f, 5.0f);
                }
            }
            ShowPart(PART_WINDOW, 0.0f, 5.0f);
            break;
        }
    }
    UpdatePositions();
}

void TtlBtlHudGenkiAtk::SetSize(int team, float size) {
    if (!sub_14090d010(team)) return;
    char percent;
    if (size >= 0.0f) {
        const float value = size * 100.0f;
        percent = static_cast<char>(value < 0.0f ? 0.0f : value > 100.0f ? 100.0f : value);
    } else {
        percent = -1;
    }
    m_percents20[team] = percent;
    if (team == 0) {
        m_parts28[PART_ONES_0].m_value18 = static_cast<unsigned char>(m_percents20[team] % 10);
        m_parts28[PART_TENS_0].m_value18 = static_cast<unsigned char>(m_percents20[team] / 10 % 10);
        m_parts28[PART_HUNDREDS_0].m_value18 = 1.0f;
        m_parts28[PART_NAME_0].m_value18 = 0.0f;
    } else {
        m_parts28[PART_ONES_1].m_value18 = static_cast<unsigned char>(m_percents20[team] % 10);
        m_parts28[PART_TENS_1].m_value18 = static_cast<unsigned char>(m_percents20[team] / 10 % 10);
        m_parts28[PART_HUNDREDS_1].m_value18 = 1.0f;
        m_parts28[PART_NAME_1].m_value18 = m_is_first_side24 ? 2.0f : 1.0f;
    }
}

void TtlBtlHudGenkiAtk::Setup(void* provider, void* auxiliary) {
    if (m_setup10) return;
    for (unsigned int i = 0; i < PART_COUNT; ++i) {
        Part& part = m_parts28[i];
        if (part.m_sprite00 != nullptr) continue;
        Sprite::Sprite* sprite = new (nullptr, -1, nullptr) Sprite::Sprite();
        sprite->Bind(provider, auxiliary);
        sprite->SetFrame(0.0f);
        sprite->SetPaused(1);
        sprite->SetVisible(0);
        part.m_sprite00 = sprite;
        part.m_node08 = i;
        part.m_start0c = 0.0f;
        part.m_end10 = 0.0f;
        part.m_team14 = -1;
    }
    for (HudText& text : m_texts450) {
        text.Init(L"", 1, 0, 0, 632.0f, 64.0f, 1, 1, 0);
        text.SetVisible(1);
    }
    m_setup10 = 1;
    Log::OutputString(LOG_NAME, "TtlBtlHudGenkiAtk::Setup()\n");
}

void TtlBtlHudGenkiAtk::SetState(int state, int force) {
    if (!IsReady() && !force) return;
    ChangeState(state);
    Log::OutputString(LOG_NAME, "TtlBtlHudGenkiAtk::Start(%d)\n", state);
}

void TtlBtlHudGenkiAtk::HidePart(unsigned int index) {
    if (index >= PART_COUNT) return;
    Sprite::Sprite* sprite = m_parts28[index].m_sprite00;
    if (sprite == nullptr) return;
    sprite->SetPaused(1);
    sprite->SetVisible(0);
}

void TtlBtlHudGenkiAtk::Update(float seconds) {
    if (m_state14 == STATE_OFF) return;
    UpdatePositions();
    for (Part& part : m_parts28) {
        if (m_state14 == STATE_GROW && sub_14090d010(part.m_team14)) {
            if (part.m_node08 == PART_TENS_0 || part.m_node08 == PART_TENS_1) {
                if (m_percents20[part.m_team14] < 10) {
                    part.m_sprite00->SetVisible(0);
                } else {
                    part.m_sprite00->SetVisible(1);
                }
            } else if (part.m_node08 == PART_HUNDREDS_0 || part.m_node08 == PART_HUNDREDS_1) {
                if (m_percents20[part.m_team14] < 100) {
                    part.m_sprite00->SetVisible(0);
                } else {
                    part.m_sprite00->SetVisible(1);
                }
            }
        }
        Sprite::Sprite* sprite = part.m_sprite00;
        if (sprite == nullptr) continue;
        sprite->UpdateFrame();
        if (sprite->IsRunning() && part.m_end10 >= 0.0f) {
            const float frame = sprite->GetFrameFloat();
            if (frame > part.m_end10) {
                sprite->SetFrame(part.m_end10);
                sprite->SetPaused(1);
            }
            part.m_start0c = sprite->GetFrameFloat();
        }
    }
    unsigned int index = PART_LINE;
    HudText* text = m_texts450;
    for (int i = 0; i < TEXT_COUNT; ++i, ++index, ++text) {
        if (!text->IsReady()) continue;
        Sprite::Sprite* sprite = m_parts28[index].m_sprite00;
        if (sprite == nullptr) continue;
        Eva::EmVector position = Eva::EmMathConst::vZero;
        Sprite::sub_140365d00(&position, nullptr, nullptr, nullptr, sprite, index, 0.0f, 0.0f, 0.0f, 0);
        position.x = g_14158f24c;
        position.y = g_14158f250;
        position.z = g_14158f250;
        text->Place(sprite, index, position, 1.0f, Eva::EmMathConst::vOne, 1);
    }
    if (m_state14 == STATE_GROW && m_step18 == 0 && m_frame1c > 20.0f) {
        if (IsActive(0)) {
            HidePart(PART_BALL_OPEN_0);
            ShowPart(PART_BALL_0, 0.0f, -1.0f);
        }
        if (IsActive(1)) {
            HidePart(PART_BALL_OPEN_1);
            ShowPart(PART_BALL_1, 0.0f, -1.0f);
        }
        ++m_step18;
        m_frame1c = 0.0f;
    }
    m_frame1c += seconds * 60.0f;
}

void TtlBtlHudGenkiAtk::UpdatePositions() {
    const unsigned int places[2][TEAM_COUNT] = {{PART_PLACE_FULL_0, PART_PLACE_FULL_1}, {PART_PLACE_0, PART_PLACE_1}};
    for (int team : s_teams) {
        const unsigned int index = m_percents20[team] == FULL_PERCENT ? places[0][team] : places[1][team];
        Part& part = m_parts28[index];
        if (part.m_sprite00 == nullptr) continue;
        const float frame = part.m_sprite00->GetFrameFloat();
        Sprite::sub_140365d00(&m_positions430[team], nullptr, nullptr, nullptr, part.m_sprite00, part.m_node08, frame, 0.0f,
                              0.0f, 0);
    }
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
