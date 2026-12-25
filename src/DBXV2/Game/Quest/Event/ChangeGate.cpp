#include "Game/Quest/Event/ChangeGate.h"
#include "Game/Battle/NeAreaLock.h"
#include "Game/Common/ScrFade.h"
#include "Game/Quest/Event/ChangeView.h"
#include "Eva/EmMath.h"
#include "XG/Heap.h"

#include <algorithm>

void xv2p_DprintfPatched2(const char* format, ...);  // debug print

// The target keeps these standard-library members as separate instantiations.
extern template void std::vector<short>::_Tidy();  // sub_140070700
extern template short* std::vector<short>::_Emplace_reallocate<const short&>(short* const,
                                                                             const short&);  // sub_14007bc00
extern template void std::vector<XG::Game::Quest::Event::ChangeGateEntry>::_Tidy();  // sub_1400b7880
extern template XG::Game::Quest::Event::ChangeGateEntry*
std::vector<XG::Game::Quest::Event::ChangeGateEntry>::_Emplace_reallocate<XG::Game::Quest::Event::ChangeGateEntry>(
    XG::Game::Quest::Event::ChangeGateEntry* const,
    XG::Game::Quest::Event::ChangeGateEntry&&);  // sub_14010e580

namespace XG {
namespace Game {
namespace Quest {

// GUESS: names. The battle camera and its shake flags.
struct GateCamera {
    void SetFlags(int flags, float a, float b);  // sub_1400b8b30
    void ClearFlags(int flags);                  // sub_1400b8d30
};
extern GateCamera* g_14157f168;

// GUESS: names. The name of the stage's spawn point, a map object found by
// name (with its position and direction), and the yaw of a direction.
const char* GetSpawnName(int stage, int area);  // sub_1408155d0
ChangeMapObject* FindMapObject(const char* name, Eva::EmVector* pos, Eva::EmVector* dir);  // sub_140815c00
void MakeDirection(Eva::EmVector* dir, float* out, float* angle, float* out2);  // sub_1402792a0

namespace Event {

namespace {

// GUESS: an inlined helper. Is the named gate of the stage open (state 2)?
inline int IsGateOpenByName(int stage, const char* name) {
    if (static_cast<unsigned int>(stage) > 0x43 || name == nullptr) {
        return 0;
    }
    if (g_1415681c0 == nullptr) {
        return 0;
    }
    ChangeStageGates* gates = &g_1415681c0->m_gates6f38;
    if (gates->FindGateByName(stage, name) != nullptr && gates->GetExtraByName(stage, name) == 2) {
        return 1;
    }
    return 0;
}

// GUESS: inlined helpers. A row of the matrix, scaled; the copy of the row keeps the order
// of the sums.
inline Eva::EmVector Scale(const Eva::EmVector& row, float scale) {
    Eva::EmVector r = row;
    r.v = _mm_mul_ps(r.v, _mm_set1_ps(scale));
    return r;
}
inline Eva::EmVector Sum(const Eva::EmVector& a, const Eva::EmVector& b) {
    Eva::EmVector r;
    r.v = _mm_add_ps(a.v, b.v);
    return r;
}
// A direction turned by a matrix.
inline Eva::EmVector Turn(Eva::EmVector v, const Eva::EmMatrix& m) {
    return Sum(Sum(Scale(m.Row(0), v.x), Scale(m.Row(1), v.y)), Scale(m.Row(2), v.z));
}
inline Eva::EmVector Add(const Eva::EmVector& a, const Eva::EmVector& b) {
    Eva::EmVector r = a;
    r.v = _mm_add_ps(r.v, b.v);
    return r;
}

// GUESS: an inlined helper. Whether the motion has ended or another one runs.
inline int IsMotionDone(ChangeChara* chara, int id) {
    ChangeMotion& motion = chara->m_motion11d0;
    int done = motion.m_idb8 == id && motion.IsPlaying() ? 1 : 0;
    if (chara->m_motion11d0.m_idb8 != id) done = 1;
    return done;
}

}  // namespace

ChangeGate::ChangeGate() : m_name38(nullptr) {
    m_locked08.clear();
    m_closed20.clear();
}

void ChangeGate::SetGateLock(short gate, short state, int mode) {
    if (gate < 0) {
        return;
    }
    int id = gate;
    if (state == 2) {
        for (std::vector<short>::iterator it = m_locked08.begin(); it != m_locked08.end(); ++it) {
            if (*it == gate) {
                m_locked08.erase(it);
                break;
            }
        }
        ChangeBattleSystem* battle = g_1415681c0;
        for (std::vector<ChangeGateEntry>::iterator entry = m_closed20.begin(); entry != m_closed20.end();) {
            if (battle->m_area4a68 != nullptr) {
                battle->m_area4a68->SetGate(entry->m_stage, entry->m_target, 2);
            }
            entry = m_closed20.erase(entry);
        }
        xv2p_DprintfPatched2(" AreaChange::GateOpen[%d] ", id);
    } else {
        m_locked08.push_back(gate);
        ChangeBattleSystem* battle = g_1415681c0;
        ChangeStageList* list = g_1415681b8->GetStageList();
        if (list != nullptr && list->GetStages() != nullptr) {
            ChangeStageGates* gates = &battle->m_gates6f38;
            for (int i = 0; i < sizeof(short[16]) / sizeof(short); ++i) {
                int stage = list->GetStages()[i];
                for (unsigned int j = 0; j < 9; j++) {
                    int target = gates->GetTarget(stage, j);
                    ChangeStageGate* entry = gates->FindGate(stage, target);
                    int extra = gates->GetExtraByTarget(stage, target);
                    if (entry == nullptr) {
                        break;
                    }
                    if ((id == stage || id == target) && extra == 2) {
                        m_closed20.push_back(ChangeGateEntry(stage, entry->m_target08, 2));
                        if (battle->m_area4a68 != nullptr) {
                            battle->m_area4a68->SetGate(stage, entry->m_target08, 1);
                        }
                    }
                }
            }
        }
        xv2p_DprintfPatched2(" AreaChange::GateLock[%d] ", id);
    }
    ChangeQuestSystem* quest = g_1415681b8;
    if (quest != nullptr) {
        int player = quest->m_session930->GetPlayer();
        if (quest->GetGateOwner(id) == player ||
            (quest->GetGateOwner(id) < 0 && quest->m_session930->IsHost())) {
            Battle::NeAreaLock::GetInstancePtr()->Request(gate, state);
        }
    }
    ChangeBattleSystem* battle = g_1415681c0;
    ChangeField* field = battle->m_field4a58;
    if (battle->m_stage6f20 == id) {
        ChangeGateLock* lock = &field->m_lock1b4a8;
        if (lock->IsLocked()) {
            lock->Unlock();
        }
    } else if (field != nullptr) {
        ChangeGateLock* lock = &field->m_lock1b4a8;
        if (state == 2) {
            lock->Unlock();
        } else if (mode != 0) {
            lock->Lock(mode == 1, id);
        }
    }
}

void ChangeGate::vf09() {
    if (g_1415681b8 != nullptr && g_1415681b8->m_bgm950 != nullptr) {
        g_1415681b8->m_bgm950->Stop();
    }
}

int ChangeGate::vf03(ChangeChara* chara) {
    const char* name = chara->m_gate1fd0.GetGate()->m_name28.c_str();
    ChangeBattleSystem* battle = g_1415681c0;
    if (battle != nullptr) {
        ChangeStageGate* gate = battle->m_gates6f38.FindGateByName(battle->m_stage6f20, name);
        if (gate != nullptr) {
            return gate->m_target08;
        }
    }
    return -1;
}

int ChangeGate::vf01(ChangeChara* chara) {
    ChangeBattleSystem* battle = g_1415681c0;
    if (chara->m_gate1fd0.GetGate() != nullptr) {
        const char* name = chara->m_gate1fd0.GetGate()->m_name28.c_str();
        if (IsGateOpenByName(battle->m_stage6f20, name) && !battle->IsPaused() &&
            chara->m_gate1fd0.IsReady()) {
            int state = chara->m_state15c0;
            if ((state == 1 || state == 2 || state == 8 || state == 13) &&
                chara->GetController()->m_inputf0->IsIdle()) {
                return 1;
            }
        }
    }
    return 0;
}

int ChangeGate::vf02(ChangeChara* chara, int target) {
    ChangeBattleSystem* battle = g_1415681c0;
    ChangeArea* area = battle->m_area4a68;
    if (chara != nullptr && area != nullptr && chara->m_gate1fd0.GetGate() != nullptr) {
        if (battle->IsVersus()) {
            ChangeStageGate* gate = battle->m_gates6f38.FindGateByName(
                area->m_area928, chara->m_gate1fd0.GetGate()->m_name28.c_str());
            if (gate->m_team18 != 0 && gate->m_team18 != battle->GetTeam(chara->m_player44)) {
                return 0;
            }
        }
        int current = area->m_area928;
        if (current == chara->GetArea() &&
            battle->m_gates6f38.GetExtraByName(area->m_area928,
                                               chara->m_gate1fd0.GetGate()->m_name28.c_str()) == 2) {
            return 1;
        }
    }
    return 0;
}

void ChangeGate::Lock(short gate, int mode) {
    SetGateLock(gate, 1, mode);
}

void ChangeGate::Unlock(short gate) {
    if (m_locked08.size() > 0) {
        SetGateLock(gate, 2, 0);
    }
}

int ChangeGate::IsGateOpen(int stage, int target) {
    if (static_cast<unsigned int>(stage) > 0x43 || static_cast<unsigned int>(target) > 0x43) {
        return 0;
    }
    if (g_1415681c0 == nullptr) {
        return 0;
    }
    ChangeStageGates* gates = &g_1415681c0->m_gates6f38;
    if (gates->FindGate(stage, target) != nullptr && gates->GetExtraByTarget(stage, target) == 2) {
        return 1;
    }
    return 0;
}

int ChangeGate::vf11(ChangeChara* chara) {
    return IsMotionDone(chara, 0xd6);
}

int ChangeGate::vf05(ChangeChara* chara) {
    int done = IsMotionDone(chara, 0xd5);
    if (done) {
        g_14157f168->SetFlags(0x4000, 0.0f, 0.0f);
    }
    return done;
}

void ChangeGate::vf10(ChangeChara* chara) {
    g_14157f168->ClearFlags(0x4000);
    g_14157f168->SetFlags(0x200, 0.0f, 0.0f);
    Common::ScrFade* fade = Common::ScrFade::GetInstancePtr();
    fade->SetDuration(8.0f);
    {
        Common::ScrFade::Color white;
        white.rgba = 0xffffffff;
        fade->SetColor(white);
    }
    fade->StartFadeIn();
    if (chara == nullptr) {
        return;
    }
    chara->Stop(0);
    Eva::EmVector pos;
    Eva::EmVector dir;
    ChangeMapObject* spawn =
        FindMapObject(GetSpawnName(g_1415681c0->m_stage6f20, g_1415681c0->m_area6f24), &pos, &dir);
    if (spawn != nullptr) {
        Eva::EmVector offset(0.0f, -0.5f, 1.0f, 1.0f);
        chara->SetPosition(Add(pos, Turn(offset, spawn->m_matrixa0)), 0);
        float angle = 0.0f;
        MakeDirection(&dir, nullptr, &angle, nullptr);
        chara->SetDirection(dir, 1);
        chara->SetAngle(-angle, 0);
    }
    chara->SetSkill(0x3b);
    chara->SetMotion(0xd6);
    chara->ResetAction();
    m_name38 = nullptr;
}

void ChangeGate::vf04(ChangeChara* chara) {
    if (chara == nullptr) {
        return;
    }
    if (chara->m_gate1fd0.GetGate() == nullptr) {
        return;
    }
    m_name38 = chara->m_gate1fd0.GetGate()->m_name28.c_str();
    ChangeMapObject* gate = chara->m_gate1fd0.GetGate();
    if (gate != nullptr) {
        Eva::EmVector offset(0.0f, 0.0f, 10.0f, 1.0f);
        chara->SetPosition(Add(gate->m_matrixa0.Row(3), Turn(offset, gate->m_matrixa0)), 0);
        ChangeBattleSystem* battle = g_1415681c0;
        const int player = chara->m_player44;
        ChangeWarp& warp = battle->m_warpsd190[player];
        warp.Clear();
        warp.Start(chara, gate);
        battle->StartWarp(player);
    }
    chara->SetSkill(0x3b);
    chara->SetMotion(0xd5);
}

}  // namespace Event
}  // namespace Quest
}  // namespace Game
}  // namespace XG
