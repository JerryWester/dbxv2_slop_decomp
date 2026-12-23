#include "XG/Heap.h"
#include "Game/Battle/TtlHudAnnounce.h"

#include "Game/Common/TtlSoundUtil.h"
#include "Game/Event/TtlBattleCommon.h"
#include "Game/Sprite/System.h"

namespace XG {
namespace Game {
namespace Battle {

namespace {
// What the texts show: two nodes, their sprites and the sound.
struct TextData {
    int nodes00[2];
    int sprites08[2];
    int cue10;
};

enum { NODE_TEAM_0 = 7, NODE_TEAM_1 = 8, NODE_LAST_TURN = 8 };
}

static const int s_resources[TtlHudAnnounce::SPRITE_COUNT] = {0, 0, 1, 2, 3, 3};
static const TextData s_texts[] = {
    {{0, 1}, {0, 1}, 0x20},
    {{2, 3}, {0, 1}, 0x1f},
    {{4, -1}, {2, -1}, 0x44},
    {{6, -1}, {2, -1}, 0x44},
    {{5, -1}, {2, -1}, 0x1f},
    {{0, -1}, {2, -1}, 0x4b},
    {{1, -1}, {2, -1}, 0x4c},
    {{2, -1}, {2, -1}, -1},
    {{3, -1}, {2, -1}, -1},
    {{0, -1}, {3, -1}, 0x45},
    {{23, 24}, {4, 5}, 0x22},
};

inline void TtlHudAnnounce::Release() {
    for (int i = 0; i < SPRITE_COUNT; ++i) {
        if (m_sprites18[i] != nullptr) {
            delete m_sprites18[i];
            m_sprites18[i] = nullptr;
        }
    }
    m_setup10 = 0;
}

TtlHudAnnounce::TtlHudAnnounce() : m_setup10(0) {
    for (Sprite::Sprite*& sprite : m_sprites18) sprite = nullptr;
    Release();
    Reset();
}

TtlHudAnnounce::~TtlHudAnnounce() {
    Release();
}

void TtlHudAnnounce::Draw(Eva::EmDrawContext* context) {
    for (int i = 0; i < SPRITE_COUNT; ++i) {
        if (m_nodes48[i] >= 0 && m_sprites18[i] != nullptr) {
            m_sprites18[i]->DrawSimple(m_nodes48[i], -1.0f, &m_position80.x, 1.0f, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f, nullptr,
                                       m_numbers60[i], -1.0f, -1.0f, nullptr, 0);
        }
    }
}

int TtlHudAnnounce::IsBusy() {
    for (int i = 0; i < SPRITE_COUNT; ++i) {
        if (m_sprites18[i] != nullptr && m_nodes48[i] >= 0 && !m_sprites18[i]->IsFinished(m_nodes48[i], -1.0f)) return 1;
    }
    return 0;
}

void TtlHudAnnounce::Show(int text, int team) {
    Event::TtlBattleLogic* logic = Event::g_141581440;
    const TextData& data = s_texts[text];
    Sprite::Sprite* first = data.sprites08[0] != -1 ? m_sprites18[data.sprites08[0]] : nullptr;
    Sprite::Sprite* second = data.sprites08[1] != -1 ? m_sprites18[data.sprites08[1]] : nullptr;
    if (first == nullptr) return;
    first->SetFrame(0.0f);
    first->SetPaused(0);
    first->SetVisible(1);
    if (second != nullptr) {
        second->SetFrame(0.0f);
        second->SetPaused(0);
        second->SetVisible(1);
    }
    m_nodes48[data.sprites08[0]] = data.nodes00[0];
    if (data.sprites08[1] != -1) m_nodes48[data.sprites08[1]] = data.nodes00[1];
    m_position80 = Eva::EmMathConst::vZero;
    switch (text) {
        case TEXT_TURN:
            if (!logic->Func919460()) {
                m_numbers60[data.sprites08[0]] = static_cast<float>(logic->Func918710());
            } else {
                m_numbers60[data.sprites08[0]] = -1.0f;
                m_nodes48[data.sprites08[0]] = NODE_LAST_TURN;
            }
            break;
        case TEXT_TEAM:
            Sprite::sub_140365d00(&m_position80, nullptr, nullptr, nullptr, m_sprites18[data.sprites08[0]],
                                  team != 0 ? NODE_TEAM_1 : NODE_TEAM_0, 0.0f, 0.0f, 0.0f, 0);
            break;
        default:
            m_numbers60[data.sprites08[0]] = -1.0f;
            m_position80 = Eva::EmMathConst::vZero;
            break;
    }
    if (data.cue10 >= 0) Menu::sub_1408a4a70(data.cue10);
}

void TtlHudAnnounce::Clear() {
    for (int i = 0; i < SPRITE_COUNT; ++i) {
        if (Sprite::Sprite* sprite = m_sprites18[i]) {
            sprite->SetFrame(0.0f);
            sprite->SetPaused(1);
            sprite->SetVisible(0);
            m_nodes48[i] = -1;
        }
    }
}

void TtlHudAnnounce::Reset() {
    for (unsigned char i = 0; i < SPRITE_COUNT; ++i) {
        m_nodes48[i] = -1;
        m_numbers60[i] = -1.0f;
    }
}

void TtlHudAnnounce::Setup(const Resources* resources) {
    if (m_setup10) return;
    for (int i = 0; i < SPRITE_COUNT; ++i) {
        if (m_sprites18[i] == nullptr) {
            const int index = s_resources[i];
            Sprite::Sprite* sprite = new (nullptr, -1, nullptr) Sprite::Sprite();
            sprite->Bind(resources->providers00[index], resources->auxiliaries20[index]);
            sprite->SetFrame(0.0f);
            sprite->SetPaused(1);
            sprite->SetVisible(0);
            m_sprites18[i] = sprite;
        }
    }
    m_setup10 = 1;
}

void TtlHudAnnounce::Update() {
    for (int i = 0; i < SPRITE_COUNT; ++i) {
        if (m_nodes48[i] < 0) continue;
        Sprite::Sprite* sprite = m_sprites18[i];
        if (sprite == nullptr) continue;
        if (sprite->IsFinished(m_nodes48[i], -1.0f)) {
            sprite->SetFrame(0.0f);
            sprite->SetPaused(1);
            sprite->SetVisible(0);
            m_nodes48[i] = -1;
        } else {
            sprite->UpdateFrame();
        }
    }
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
