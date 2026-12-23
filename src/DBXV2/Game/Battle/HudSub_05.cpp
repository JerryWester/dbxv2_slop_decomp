#include "XG/Heap.h"
#include <algorithm>
#include "Eva/IEmSpriteSystem.h"
#include "Game/Battle/HudSub_05.h"
#include "Game/Sprite/Sprite.h"
#include "Game/Sprite/System.h"

namespace std {
extern template basic_string<wchar_t>::~basic_string();                                   // 0x140049330
extern template basic_string<wchar_t>& basic_string<wchar_t>::operator=(const wchar_t*);  // 0x14019d500
}  // namespace std

namespace XG {
namespace Game {
namespace Battle {

using Eva::EmMathConst;

namespace {

const float kNameScale = 0.6f;
const float kNameRise = 16.0f;
const float kIconGap = 12.0f;
const float kScreenStart = 0.05f;
const float kScreenEnd = 0.95f;

}  // namespace

HudSub_05::HudSub_05() : m_mode(MODE_GAUGE), m_fallen(-1), m_team(0) {
    memset(m_sprites, 0, sizeof(m_sprites));
    memset(m_nodes, 0, sizeof(m_nodes));
    m_order.resize(FIGHTER_NUM);
    for (int i = 0; i < FIGHTER_NUM; ++i) {
        Entry*& entry = m_order[i];
        entry = &m_entries[i];
    }
    Release();
    Reset();
    for (int i = 0; i < SPRITE_NUM; ++i) m_nodes[i] = -1;
}

HudSub_05::~HudSub_05() { Release(); }

void HudSub_05::DrawName(Eva::EmDrawContext* context, unsigned int order) {
    if (m_order.size() <= order) return;
    Entry* entry = m_order[order];
    if (entry && entry->is_visible && !entry->is_name_hidden) {
        entry->text.CallCb690(reinterpret_cast<std::uintptr_t>(context));
    }
}

void HudSub_05::DrawSprites(Eva::EmDrawContext*, unsigned int order) {
    if (m_order.size() <= order) return;
    Entry* entry = m_order[order];
    if (!entry || !entry->is_visible) return;
    const int fighter = entry->fighter;
    if (fighter < 0) return;
    Eva::EmSpriteScreen screen;
    Eva::IEmSpriteSystem::GetInstance()->GetScreen(&screen);
    Eva::EmVector position = entry->position;
    position.x *= screen.width;
    position.y *= screen.height;
    position.y -= kNameRise;
    switch (m_mode) {
        case MODE_GAUGE_ONLY:
            position.y += 2.0f * kNameRise;
            break;
        case MODE_ICON:
            if (!entry->is_name_hidden) {
                Common::Message::TextParam* param = entry->text.GetParam();
                Eva::EmVector icon = position;
                const float half = entry->text.GetEntryFloat4c() * 0.5f;
                icon.x -= param->GetFloat18() * half;
                icon.x -= kIconGap;
                icon.y += kIconGap;
                if (m_sprites[fighter]) {
                    m_sprites[fighter]->DrawSimple(m_nodes[fighter], -1.0f, &icon.x, 1.0f, 0.0f, 1.0f, 1.0f, 1.0f,
                                                   1.0f, nullptr, -1.0f, -1.0f, -1.0f, nullptr, 0);
                }
                position.y += 2.0f * kNameRise;
            }
            break;
    }
    if (m_sprites[fighter + FIGHTER_NUM]) {
        m_sprites[fighter + FIGHTER_NUM]->DrawSimple(m_nodes[fighter + FIGHTER_NUM], -1.0f, &position.x, 1.0f, 0.0f,
                                                     1.0f, 1.0f, 1.0f, 1.0f, nullptr, -1.0f, -1.0f, -1.0f, nullptr,
                                                     0);
    }
}

void HudSub_05::Release() {
    for (int i = 0; i < FIGHTER_NUM; ++i) {
        if (m_entries[i].text.HasSlot()) m_entries[i].text.ReleaseSlot();
    }
    for (int i = 0; i < SPRITE_NUM; ++i) {
        if (m_sprites[i]) {
            delete m_sprites[i];
            m_sprites[i] = nullptr;
        }
    }
}

Eva::EmVector HudSub_05::GetPosition(int fighter) const { return m_entries[fighter].position; }

void HudSub_05::Reset() {
    m_fallen = -1;
    m_team = 0;
    m_mode = MODE_GAUGE;
    m_own = -1;
    m_partner = -1;
    for (int i = 0; i < FIGHTER_NUM; ++i) {
        m_entries[i].Clear();
        m_entries[i].fighter = i;
    }
}

void HudSub_05::SetVisible(int fighter, int is_visible) {
    if (fighter >= 0 && fighter < FIGHTER_NUM) m_entries[fighter].is_visible = is_visible;
}

void HudSub_05::SetFighters(int own, int partner, int fallen, int team) {
    m_own = own;
    m_partner = partner;
    m_fallen = fallen;
    m_team = team;
}

void HudSub_05::SetFighter(int fighter, int is_name_hidden, int is_fallen, int is_always_shown, const wchar_t* name,
                           int team, int icon, float life, float life_max, float revival, float revival_max,
                           const Eva::EmVector* position, void*, const Eva::EmMatrix* view,
                           const Eva::EmMatrix* projection) {
    if (fighter < 0 || fighter >= FIGHTER_NUM) return;
    if (m_own >= 0 && m_own < FIGHTER_NUM && view && projection) {
        if (m_partner >= 0) {
            if (m_own == fighter) {
                icon = 0;
            } else if (m_partner == fighter) {
                icon = 1;
            } else {
                m_entries[fighter].is_visible = 0;
                return;
            }
        } else {
            if (m_team != team && !(life > 0.0f) && !is_always_shown) {
                m_entries[fighter].is_visible = 0;
                return;
            }
            if (fighter == m_own) {
                if (life > 0.0f) {
                    m_entries[fighter].is_visible = 0;
                    UpdateGauge(fighter, team, life, life_max, 0);
                } else {
                    UpdateGauge(fighter, team, revival, revival_max, 1);
                }
            } else if (m_team == team && is_fallen && !(life > 0.0f) && fighter == m_fallen) {
                UpdateGauge(fighter, team, revival, revival_max, 1);
            } else {
                UpdateGauge(fighter, team, life, life_max, 0);
            }
        }

        int is_visible = 0;
        if (m_entries[fighter].is_visible && m_entries[fighter].position.x >= kScreenStart &&
            m_entries[fighter].position.x < kScreenEnd && m_entries[fighter].position.y >= kScreenStart &&
            m_entries[fighter].position.y <= kScreenEnd) {
            is_visible = m_entries[fighter].position.z <= 1.0f;
        }
        m_entries[fighter].is_name_hidden = is_name_hidden;
        m_entries[fighter].is_visible = is_visible;
        Eva::EmVector head = *position;
        head.y += 0.5f;
        Eva::EmVector projected;
        m_entries[fighter].position = *Sprite::sub_140365900(&projected, &head, view, projection);
        if (m_mode == MODE_ICON) {
            Sprite::Sprite* sprite = m_sprites[fighter];
            if (sprite) {
                sprite->SetPaused(1);
                sprite->SetVisible(0);
                if (m_entries[fighter].is_visible) {
                    if (icon < 0) icon = ICON_NONE;
                    const int frame = m_team == team ? icon : icon + ICON_TEAM_FRAMES;
                    sprite->SetFrame(static_cast<float>(frame));
                    sprite->SetPaused(1);
                    sprite->SetVisible(1);
                }
            }
        }
        UpdateName(fighter, name);
    } else {
        m_entries[fighter].is_visible = 0;
    }
}

void HudSub_05::Bind(int sprite, void* provider, void* auxiliary, int node) {
    if (m_sprites[sprite] || node < 0) return;
    Sprite::Sprite* created = new (nullptr, -1, nullptr) Sprite::Sprite;
    created->Bind(provider, auxiliary);
    created->SetFrame(0.0f);
    created->SetPaused(1);
    created->SetVisible(0);
    m_sprites[sprite] = created;
    m_nodes[sprite] = node;
}

int HudSub_05::IsFarther(const Entry* left, const Entry* right) { return right->position.z < left->position.z; }

void HudSub_05::Update() {
    std::sort(m_order.begin(), m_order.end(), IsFarther);
    for (int i = 0; i < SPRITE_NUM; ++i) {
        Sprite::Sprite* sprite = m_sprites[i];
        if (sprite) sprite->UpdateFrame();
    }
}

void HudSub_05::UpdateGauge(int fighter, int team, float value, float whole, int is_revival) {
    Sprite::Sprite* sprite = m_sprites[fighter + FIGHTER_NUM];
    if (!sprite) return;
    if (m_entries[fighter].is_visible && static_cast<int>(whole) > 0) {
        int is_visible;
        if (is_revival) {
            is_visible = 1;
            m_nodes[fighter + FIGHTER_NUM] = REVIVAL_NODE;
        } else {
            is_visible = m_mode == MODE_GAUGE;
            m_nodes[fighter + FIGHTER_NUM] = -1;
        }
        sprite->SetFrame(value / whole * 100.0f);
        sprite->SetPaused(1);
        sprite->SetVisible(is_visible);
    } else {
        sprite->SetPaused(1);
        sprite->SetVisible(0);
    }
}

void HudSub_05::UpdateName(int fighter, const wchar_t* name) {
    if (!name) return;
    if (!m_entries[fighter].is_visible) return;
    Eva::EmSpriteScreen screen;
    Eva::IEmSpriteSystem::GetInstance()->GetScreen(&screen);
    Common::Message::TextDraw& text = m_entries[fighter].text;
    if (text.HasSlot()) {
        if (m_entries[fighter].name != name) text.SetHtmlText(name);
    } else {
        Common::Message::TextParam* param = text.GetParam();
        param->SetWidth(256.0f);
        param->SetHeight(100.0f);
        param->SetWord30(0);
        param->SetFloat1c(kNameScale);
        param->SetFloat20(kNameScale);
        param->SetWord28(0);
        param->SetWord2c(0);
        text.ConfigureTextSlot(1, name, 1, 0, 0, 0, 0);
    }
    m_entries[fighter].name = name;
    Eva::EmVector position = m_entries[fighter].position;
    position.x *= screen.width;
    position.x -= text.GetEntryFloat4c() * 0.5f * kNameScale;
    position.x += kIconGap;
    position.y *= screen.height;
    position.y -= kNameRise;
    Common::Message::TextParam* param = text.GetParam();
    param->SetFloat08(position.x);
    param->SetFloat0c(position.y);
    text.RefreshParameters();
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
