#include "XG/Heap.h"
#include "Game/Battle/TtlHudDamage.h"

#include <algorithm>

#include "Game/Common/TtlSoundUtil.h"
#include "Game/Event/TtlBattleCommon.h"
#include "Game/Sprite/System.h"

namespace XG {
namespace Game {
namespace Event {
int IsFigure(int mob);  // 0x14090a4f0
}
namespace Battle {

namespace {
enum { MAX_DAMAGE = 99999, CUE_DAMAGE = 0x42 };
}

// The nodes of the parts for both teams, and those of the 24 places.
static const int s_team_nodes[7][2] = {{10, 10}, {11, 11}, {12, 12}, {13, 13}, {14, 14}, {16, 17}, {15, 15}};
static const int s_board_nodes[7][2] = {{18, 18}, {19, 19}, {20, 20}, {21, 21}, {22, 22}, {-1, -1}, {-1, -1}};
static const int s_place_nodes[24] = {34, 29, 31, 33, 30, 32, 23, 24, 25, 26, 27, 28,
                                      46, 41, 43, 45, 42, 44, 35, 36, 37, 38, 39, 40};

static inline int Clamp(int value, int low, int high) {
    if (value < low) return low;
    return value > high ? high : value;
}

TtlHudDamage::TtlHudDamage() : m_setup08(0) {
    for (Sprite::Sprite*& sprite : m_sprites28) sprite = nullptr;
    Release();
    Reset();
    m_records10.clear();
    m_records10.reserve(MAX_RECORDS);
}

TtlHudDamage::~TtlHudDamage() {
    Release();
}

void TtlHudDamage::SetView(int view) {
    m_view0c = view;
}

void TtlHudDamage::Clear() {
    m_records10.clear();
}

inline int TtlHudDamage::FindRecord(int mob) const {
    for (int i = 0; i < m_records10.size(); ++i) {
        if (m_records10[i].mob04 == mob) return i;
    }
    return -1;
}

void TtlHudDamage::Show(int mob, int damage, int value_from, int value_to, int percent_from, int percent_to) {
    Event::TtlFigure* figure = Event::g_141581440->GetFigure(mob);
    if (!figure->Func90A360()) return;
    const int max_value = figure->GetMaxValue();
    value_from = Clamp(value_from, 0, max_value);
    value_to = Clamp(value_to, 0, max_value);
    percent_from = Clamp(percent_from, 0, 100);
    percent_to = Clamp(percent_to, 0, 100);
    damage = Clamp(damage, 0, MAX_DAMAGE);
    int index = FindRecord(mob);
    if (index < 0) {
        if (m_records10.size() >= MAX_RECORDS) return;
        index = static_cast<int>(m_records10.size());
        Record record;
        record.index00 = index;
        record.mob04 = mob;
        record.team08 = figure->GetTeam();
        record.state0c = STATE_SHOWN;
        m_records10.push_back(record);
    }
    Record& record = m_records10[index];
    record.damage14 = damage;
    record.value_max24 = static_cast<float>(max_value);
    record.value_from28 = static_cast<float>(value_from);
    record.value_to2c = static_cast<float>(value_to);
    record.value30 = record.value_from28;
    record.percent_from34 = static_cast<float>(percent_from);
    record.percent_to38 = static_cast<float>(percent_to);
    record.percent3c = record.percent_from34;
    int part = PART_PLACE;
    int node = GetNode(figure->GetMob(), part);
    if (Sprite::Sprite* sprite = m_sprites28[part]) {
        Sprite::sub_140365d00(&record.position40, nullptr, nullptr, nullptr, sprite, node, 0.0f, 0.0f, 0.0f, 0);
    }
    SetDigits(&record);
    const int first = record.index00 * PART_COUNT;
    node = GetNode(record.index00, PART_BACK);
    Sprite::Sprite* sprite = m_sprites28[first + PART_BACK];
    if (node >= 0 && sprite != nullptr) {
        sprite->SetFrame(0.0f);
        sprite->SetVisible(1);
        sprite->SetPaused(0);
    }
    if (m_records10.size() == 1) Menu::sub_1408a4a70(CUE_DAMAGE);
}

void TtlHudDamage::Draw(Eva::EmDrawContext* context) {
    if (m_records10.size() == 0) return;
    for (Record& record : m_records10) {
        for (int i = 0; i < record.digit_count18; ++i) {
            DrawPart(&record, i, -1.0f, 1.0f, context, static_cast<float>(record.digits1c[i]));
        }
    }
    for (Record& record : m_records10) DrawPart(&record, PART_BACK, -1.0f, 1.0f, context, -1.0f);
}

void TtlHudDamage::Release() {
    for (int i = 0; i < SPRITE_COUNT; ++i) {
        if (m_sprites28[i] != nullptr) {
            delete m_sprites28[i];
            m_sprites28[i] = nullptr;
        }
    }
    m_records10.clear();
    m_setup08 = 0;
}

int TtlHudDamage::IsBusy() {
    for (Record& record : m_records10) {
        if (record.state0c != STATE_OVER) return 1;
    }
    return 0;
}

void TtlHudDamage::Reset() {
    m_view0c = VIEW_TEAMS;
    m_records10.clear();
}

void TtlHudDamage::Setup(void* provider, void* auxiliary) {
    if (m_setup08) return;
    for (int i = 0; i < SPRITE_COUNT; ++i) {
        if (m_sprites28[i] == nullptr) {
            Sprite::Sprite* sprite = new (nullptr, -1, nullptr) Sprite::Sprite();
            sprite->Bind(provider, auxiliary);
            sprite->SetFrame(0.0f);
            sprite->SetPaused(1);
            sprite->SetVisible(0);
            m_sprites28[i] = sprite;
        }
    }
    m_setup08 = 1;
}

void TtlHudDamage::Update(float seconds) {
    int over = 0;
    for (Record& record : m_records10) {
        record.time10 += seconds;
        const float frames = record.time10 * 60.0f;
        if (frames >= 110.0f) {
            record.value30 = record.value_to2c;
            record.percent3c = record.percent_to38;
            record.state0c = STATE_OVER;
        } else if (frames >= 100.0f) {
            record.state0c = STATE_CLOSE;
        }
        if (record.state0c == STATE_OVER) ++over;
    }
    if (over > 0) {
        auto end = std::remove_if(m_records10.begin(), m_records10.end(),
                                  [](Record record) { return record.state0c == STATE_OVER; });
        m_records10.erase(end, m_records10.end());
    }
    for (Record& record : m_records10) {
        const int first = record.index00 * PART_COUNT;
        const int node = GetNode(record.index00, PART_BACK);
        Sprite::Sprite* sprite = m_sprites28[first + PART_BACK];
        if (node >= 0 && sprite != nullptr && sprite->IsRunning() && sprite->IsFinished(node, -1.0f)) {
            sprite->SetFrame(0.0f);
            sprite->SetVisible(0);
            sprite->SetPaused(1);
        }
    }
    for (Sprite::Sprite* sprite : m_sprites28) {
        if (sprite != nullptr) sprite->UpdateFrame();
    }
}

int TtlHudDamage::GetNode(int mob, int part) const {
    if (!Event::IsFigure(mob) || part == PART_COUNT) return -1;
    Event::TtlFigure* figure = Event::g_141581440->GetFigure(mob);
    const int team = figure->GetTeam();
    if (m_view0c == VIEW_TEAMS) return s_team_nodes[part][team];
    if (part != PART_PLACE) return s_board_nodes[part][team];
    if (figure->GetPlace() == -1) return -1;
    return s_place_nodes[figure->GetPlace()];
}

void TtlHudDamage::SetDigits(Record* record) {
    int rest = record->damage14;
    for (int i = 0; i < DIGIT_COUNT; ++i) {
        record->digits1c[i] = rest % 10;
        rest /= 10;
    }
    record->digit_count18 = 1;
    for (int i = DIGIT_COUNT - 1; i > 0; --i) {
        if (record->digits1c[i] > 0) {
            record->digit_count18 = i + 1;
            break;
        }
    }
    const int first = record->index00 * PART_COUNT;
    for (int i = 0; i < DIGIT_COUNT; ++i) {
        if (Sprite::Sprite* sprite = m_sprites28[first + i]) {
            const int is_used = i < record->digit_count18;
            sprite->SetFrame(0.0f);
            sprite->SetPaused(!is_used);
            sprite->SetVisible(is_used);
        }
    }
}

// The number of the digits moves the nodes so that they stay in the middle.
void TtlHudDamage::DrawPart(const Record* record, int part, float frame, float alpha, Eva::EmDrawContext* context,
                            float digit) {
    Sprite::Sprite* sprite = m_sprites28[record->index00 * PART_COUNT + part];
    int node = GetNode(record->mob04, part);
    if (m_view0c == VIEW_TEAMS && part >= 0 && part < DIGIT_COUNT) {
        int offset = 0;
        if (record->digit_count18 == 1) {
            offset = 10;
        } else if (record->digit_count18 == 2) {
            offset = 9;
        } else if (record->digit_count18 == 3) {
            offset = 7;
        } else if (record->digit_count18 == 4) {
            offset = 4;
        }
        node -= offset;
    }
    if (node >= 0 && sprite != nullptr) {
        sprite->DrawSimple(node, frame, &record->position40.x, alpha, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f, nullptr, digit, -1.0f,
                           -1.0f, nullptr, 0);
    }
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
