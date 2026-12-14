#include "Game/Quest/Style/StyleHypnoBattle.h"
#include "Game/Quest/Style/StyleViews.h"
#include "Game/Quest/QuestBGM.h"

void xv2p_DprintfPatched2(const char* format, ...);
XG::Game::Quest::Style::StyleCast* QmlIdToEventCast(int id);

namespace XG {
namespace Game {
namespace Quest {

int GetPlayerCount();             // 0x140815fa0
int GetPlayerCastId(int player);  // sub_140815d80

namespace Style {

extern StyleBattleSystem* g_1415681c0;
extern StyleQuestSystem* g_1415681b8;

StyleHypnoBattle::StyleHypnoBattle(int stage) : m_stage10(stage), m_hypno14(-1), m_timer18(0.0f) {}

void StyleHypnoBattle::OnHit(StyleCast* cast, int damage, float power, int flags) {
    StyleQuestSystem* quest = g_1415681b8;
    if ((cast->m_flags2f8 & 0x80000) && !cast->IsBusy() && cast->IsPlayable()) {
        StyleCast* hypno = quest->FindObject(m_hypno14);
        if (hypno != nullptr && !(cast->m_flags2fc & 0x80000)) {
            hypno->Hit(damage, 3, power, flags, cast->GetIndex());
        }
    }
    if (cast->GetIndex() == m_hypno14 && !(cast->m_flags2fc & 0x80000) && quest->m_map960 != nullptr) {
        StyleCast* player = quest->m_map960->GetPlayerCast();
        if (player != nullptr) {
            player->Hit(damage, 2, power, flags, cast->GetIndex());
        }
    }
}

void StyleHypnoBattle::vf16() {
    m_stage10 = -1;
    m_hypno14 = -1;
}

int StyleHypnoBattle::GetCastIndex(int player) {
    if (player >= 0 && player < GetPlayerCount()) {
        StyleCast* cast = QmlIdToEventCast(GetPlayerCastId(player));
        if (cast != nullptr) {
            int index = cast->GetPlayerIndex();
            if (index >= 0 && index < GetPlayerCount()) {
                return index;
            }
            return player;
        }
    }
    return -1;
}

float StyleHypnoBattle::GetPower(int player) {
    if (player >= 0 && player < GetPlayerCount() && g_1415681b8 != nullptr) {
        StyleCast* cast = g_1415681b8->FindPlayerCast(player);
        if (cast != nullptr) {
            if (!(cast->m_flags2f8 & 0x80000)) {
                return cast->m_power308;
            }
            return cast->m_power3a0;
        }
    }
    return 0.0f;
}

int StyleHypnoBattle::vf15() {
    StyleQuestSystem* quest = g_1415681b8;
    if (quest != nullptr && quest->m_map960 != nullptr) {
        unsigned int count = quest->m_map960->GetAllyCount();
        for (unsigned int i = 0; i < count; i++) {
            StyleCast* ally = quest->GetAlly(i);
            if (ally != nullptr && (ally->m_flags2f8 & 0x20) && !ally->IsHidden() &&
                !(ally->m_flags2f8 & 0x80000)) {
                return 0;
            }
        }
    }
    return 2;
}

void StyleHypnoBattle::UpdateHypno(float dt) {
    StyleEffects* effects = GetStyleEffects();
    StyleBattleSystem* battle = g_1415681c0;
    StyleQuestSystem* quest = g_1415681b8;
    int local = battle->m_local7c.GetIndex();
    if (IsHypnotized(local) && battle->m_stage6f20 == m_stage10) {
        StyleChara* chara = battle->GetPlayer(battle->m_local7c.GetIndex());
        if (chara != nullptr) {
            m_timer18 -= dt;
            if (m_timer18 < 0.0f) {
                ResetTimer();
                int count = 0;
                int targets[13] = {-1};
                for (int i = 0; i < GetPlayerCount() - 1; i++) {
                    StyleChara* other = battle->GetPlayer(i);
                    if (other != nullptr && !other->IsDown() && !IsHypnotized(i)) {
                        targets[count++] = i;
                    }
                }
                if (count != 0) {
                    int pick = chara->m_random90.Next() % count;
                    int target = targets[pick];
                    if (target != local && target != m_hypno14) {
                        StyleCast* cast = QmlIdToEventCast(GetPlayerCastId(target));
                        if (cast != nullptr) {
                            cast->Provoke();
                        }
                    }
                }
            }
        }
    }
    if (battle->m_stage6f20 == m_stage10) {
        if (quest->m_map960 != nullptr) {
            unsigned int count = quest->m_map960->GetAllyCount();
            for (unsigned int i = 0; i < count; i++) {
                StyleCast* ally = quest->GetAlly(i);
                if (ally != nullptr && (ally->m_flags2f8 & 0x20) && ally->GetIndex() != m_hypno14) {
                    StyleCast* player = quest->m_map960 != nullptr ? quest->m_map960->GetPlayerCast() : nullptr;
                    int playerIndex = player != nullptr ? player->GetIndex() : -1;
                    if (ally->GetIndex() != playerIndex) {
                        ally->Activate();
                    }
                }
            }
        }
        StyleCast* hypno = quest->GetCast(m_hypno14);
        if (hypno != nullptr) {
            StyleChara* chara = hypno->GetChara();
            if (chara != nullptr) {
                if (quest->IsScriptRunning()) {
                    chara->SetControl(0);
                } else {
                    chara->SetControl(1);
                }
            }
            if (!quest->IsScriptRunning() && hypno->IsHidden()) {
                StyleCast* own = FindQuestCast(battle->GetLocalChara());
                if (!own->IsHidden() && (own->m_flags2f8 & 0x80000)) {
                    effects->Stop(m_hypno14);
                    own->SetHypnotized(1);
                }
            }
        }
    }
    if (quest->m_bgm950 != nullptr) {
        quest->m_bgm950->SetFlag(4, battle->m_stage6f20 == m_stage10);
    }
}

int StyleHypnoBattle::IsHypnotized(int player) {
    if (player >= 0 && player < GetPlayerCount() && g_1415681b8 != nullptr) {
        StyleCast* cast = g_1415681b8->FindPlayerCast(player);
        if (cast != nullptr) {
            if (!(cast->m_flags2f8 & 0x80000)) {
                return IsPlayerDown(player);
            }
            return 1;
        }
    }
    return 0;
}

int StyleHypnoBattle::IsPlayerDown(int player) {
    if (player >= 0 && player < GetPlayerCount() && g_1415681c0 != nullptr) {
        StyleChara* chara = g_1415681c0->GetPlayer(player);
        if (chara != nullptr && (chara->m_state15c0 == 0x30 || chara->m_state15c0 == 0x51)) {
            return 1;
        }
    }
    return 0;
}

void StyleHypnoBattle::vf19(int player) {
    StyleQuestSystem* quest = g_1415681b8;
    StyleBattleSystem* battle = g_1415681c0;
    if (battle->IsGbbMode()) {
        StyleChara* chara = battle->GetPlayer(player);
        if (chara != nullptr) {
            StyleCast* cast = quest->GetCast(chara->m_id2300);
            if (cast != nullptr && !(cast->m_flags2f8 & 0x80000)) {
                ResetTimer();
                cast->Release(m_stage10, cast->GetStage());
            }
        }
    }
}

void StyleHypnoBattle::vf03(StyleCast* attacker, StyleCast* target) {
    if (attacker != nullptr && target != nullptr && (target->m_flags2fc & 0x4000000)) {
        int team = target->GetTeam();
        if (team == 6) {
            target->m_ai40.SetTarget(team - 7);
        }
    }
}

void StyleHypnoBattle::vf05() {
    if (m_stage10 < 0) {
        xv2p_DprintfPatched2("Error! HypnoStage Unregistered!");
    }
    StyleQuestSystem* quest = g_1415681b8;
    for (int i = 0; i < quest->GetCastCount(); i++) {
        StyleCast* cast = QmlIdToEventCast(i);
        if (cast == nullptr) {
            continue;
        }
        if (cast->IsPlayable() || cast->m_kind2dc == 1) {
            cast->SetMode(5);
        }
        if (!(cast->m_flags2fc & 0x4000000)) {
            continue;
        }
        if (cast->GetTeam() == 6) {
            m_hypno14 = cast->GetIndex();
            cast->m_flags2f8 |= 0x4000;
            cast->m_flags2fc |= 0x8003;
            cast->m_timer36c = 400;
            continue;
        }
        cast->m_flags2f8 &= ~4u;
        if (cast->IsSpawned() && !(cast->m_flags2fc & 0x80000)) {
            cast->Reset(0, 0, 0);
        }
        StyleCast* master = QmlIdToEventCast(cast->GetTeam());
        if (master != nullptr) {
            master->SetMaster(cast->GetIndex());
        }
    }
}

void StyleHypnoBattle::Update(float dt) {
    UpdateHypno(dt);
}

void StyleHypnoBattle::ResetTimer() {
    StyleBattleSystem* battle = g_1415681c0;
    StyleChara* chara = battle->GetPlayer(battle->m_local7c.GetIndex());
    if (chara != nullptr) {
        m_timer18 = chara->m_random90.NextFloat() * 2.0f + 3.0f;
    }
}

}  // namespace Style
}  // namespace Quest
}  // namespace Game
}  // namespace XG
