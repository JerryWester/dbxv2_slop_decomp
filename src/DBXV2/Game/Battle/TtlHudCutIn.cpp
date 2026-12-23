#include "XG/Heap.h"
#include "Game/Battle/TtlHudCutIn.h"

#include "Game/Common/TtlSoundUtil.h"
#include "Game/Event/TtlBattleCommon.h"

namespace XG {
namespace Game {
namespace Battle {

namespace {
struct CutInData {
    int nodes00[TtlHudCutIn::SPRITE_COUNT];
    int cue10;
};
}

// For each kind one entry per team. There is only one kind.
static const CutInData s_cut_ins[][2] = {
    {{{-1, -1, 20, -1}, 0x23}, {{-1, -1, 20, -1}, 0x23}},
};

inline void TtlHudCutIn::Release() {
    for (int i = 0; i < SPRITE_COUNT; ++i) {
        if (m_sprites10[i] != nullptr) {
            delete m_sprites10[i];
            m_sprites10[i] = nullptr;
        }
    }
    m_setup08 = 0;
}

TtlHudCutIn::TtlHudCutIn() : m_setup08(0), m_mob0c(-1) {
    for (Sprite::Sprite*& sprite : m_sprites10) sprite = nullptr;
    Release();
    Reset();
}

TtlHudCutIn::~TtlHudCutIn() {
    Release();
}

void TtlHudCutIn::Draw(Eva::EmDrawContext* context) {
    for (int i = 0; i < SPRITE_COUNT; ++i) {
        if (m_nodes30[i] >= 0 && m_sprites10[i] != nullptr) {
            m_sprites10[i]->Draw(m_nodes30[i], -1.0f, -1.0f, -1.0f, -1.0f, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, nullptr,
                                 nullptr, nullptr, 0, nullptr);
        }
    }
}

void TtlHudCutIn::Reset() {
    for (int i = 0; i < SPRITE_COUNT; ++i) m_nodes30[i] = -1;
}

void TtlHudCutIn::Setup(void* provider, void* auxiliary) {
    if (m_setup08) return;
    for (int i = 0; i < SPRITE_COUNT; ++i) {
        if (m_sprites10[i] == nullptr) {
            Sprite::Sprite* sprite = new (nullptr, -1, nullptr) Sprite::Sprite();
            sprite->Bind(provider, auxiliary);
            sprite->SetFrame(0.0f);
            sprite->SetPaused(1);
            sprite->SetVisible(0);
            m_sprites10[i] = sprite;
        }
    }
    m_setup08 = 1;
}

int TtlHudCutIn::Show(int kind, int mob) {
    m_mob0c = mob;
    Event::TtlFigure* figure = Event::g_141581440->GetFigure(mob);
    if (!figure->Func90A360() || !figure->Func90A1F0()) return 0;
    const CutInData& data = s_cut_ins[kind][figure->GetTeam()];
    int is_shown = 0;
    for (int i = 0; i < SPRITE_COUNT; ++i) {
        m_nodes30[i] = data.nodes00[i];
        if (Sprite::Sprite* sprite = m_sprites10[i]) {
            sprite->SetFrame(0.0f);
            if (m_nodes30[i] >= 0) {
                sprite->SetPaused(0);
                sprite->SetVisible(1);
                is_shown = 1;
            } else {
                sprite->SetPaused(1);
                sprite->SetVisible(0);
            }
        }
    }
    if (is_shown && data.cue10 >= 0) Menu::sub_1408a4a70(data.cue10);
    return is_shown;
}

void TtlHudCutIn::Update() {
    for (int i = 0; i < SPRITE_COUNT; ++i) {
        if (m_nodes30[i] < 0) continue;
        Sprite::Sprite* sprite = m_sprites10[i];
        if (sprite == nullptr) continue;
        if (sprite->IsFinished(m_nodes30[i], -1.0f)) {
            sprite->SetFrame(0.0f);
            sprite->SetPaused(1);
            sprite->SetVisible(0);
            m_nodes30[i] = -1;
        } else {
            sprite->UpdateFrame();
        }
    }
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
