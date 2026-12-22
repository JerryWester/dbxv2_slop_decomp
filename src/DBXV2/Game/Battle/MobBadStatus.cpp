#include "Game/Battle/MobBadStatus.h"
#include "Eva/EmCamera.h"
#include "Game/Battle/CameraManager.h"
#include "Game/Battle/Mob.h"
#include "Game/Battle/MobStateTuning.h"
#include "Game/Sound/Handle.h"
#include "Game/Sound/System.h"
#include <cstring>

// Views of what this unit reads.
struct MobStatusRates {
    unsigned char m_pad00[0x14];
    float m_moveDown14;
    float m_candySeconds18;
    float m_poison1c;
};
struct MobStatusRateHolder {
    const MobStatusRates* sub_1402f5220();
};
extern MobStatusRateHolder* dat_141568320;
struct MobStatusBattle {
    int xv2p_ProtectIsGbbMode();
    int sub_140155e40();
};
extern MobStatusBattle* dat_1415681c0;
extern XG::Game::Battle::CameraManager* dat_14157f168;
void sub_140078380(XG::Game::Battle::Mob* mob, XG::Game::Battle::Mob* target, int arg);  // aims at the target

struct MobStatusVfxParam {
    MobStatusVfxParam() {
        m_effectId00 = 0;
        m_owner08 = nullptr;
        m_pos10 = XG::Eva::EmMathConst::vW;
        m_dir20 = XG::Eva::EmMathConst::vY;
        m_rot30 = XG::Eva::EmMathConst::vW;
        m_scale40 = XG::Eva::EmMathConst::vOne;
        m_value50 = 0;
        m_value54 = 0.0f;
        m_value58 = 0;
        m_value5c = 0;
        m_value60 = 0;
        m_value64 = -1;
        m_value68 = 0;
        XG::Eva::EmVector zero;
        zero.x = 0.0f;
        zero.y = 0.0f;
        zero.z = 0.0f;
        zero.w = 0.0f;
        m_value70 = zero;
    }
    int m_effectId00;
    void* m_owner08;
    XG::Eva::EmVector m_pos10;
    XG::Eva::EmVector m_dir20;
    XG::Eva::EmVector m_rot30;
    XG::Eva::EmVector m_scale40;
    int m_value50;
    float m_value54;
    unsigned short m_value58;
    unsigned int m_value5c;
    unsigned int m_value60;
    int m_value64;
    int m_value68;
    XG::Eva::EmVector m_value70;
};
struct MobStatusVfx {
    void nt_effects_and_vfx_140965080(const MobStatusVfxParam* param, int arg3, int arg4, int stop, int arg6, int arg7);
};
extern MobStatusVfx* dat_141568368;
struct MobStatusTrail {
    void sub_140102810();
};

namespace XG {
namespace Game {
namespace Battle {

namespace {

// The icons over the health bar, two for each status.
enum { kIconPoison = 3, kIconMoveDown = 5, kIconProvocation = 7, kIconMarking = 9 };

__forceinline void ShowIcon(MobObj11A8* icons, int icon, int on, int time) {
    icons->Func11CD40(icon, on, &time, -1);
}

__forceinline void Subtract(MobStatusTime* time, const MobStatusTime* step) {
    *time = MobStatusTime(time->ToFloat() - step->ToFloat());
}

}  // namespace

__forceinline void MobStatusSound::Stop() {
    Menu::sub_140363bf0(m_handle00);
    m_handle00 = nullptr;
}

MobBadStatus::MobBadStatus() : m_sound1e0() {
    std::memset(m_imps010, 0, sizeof(m_imps010));
    m_imps010[kCandy] = &m_candy0c0;
    m_imps010[kStun] = &m_stun0d0;
    m_imps010[kPoison] = &m_poison0e0;
    m_imps010[kMoveDown] = &m_moveDown0f8;
    m_imps010[kProvocation] = &m_provocation110;
    m_imps010[kMarking] = &m_marking120;
    ClearInline();
}

MobBadStatus::~MobBadStatus() {}

void BadStatusCandy::End(Mob* mob) {
    MobPlayStatusVfx(mob, 1);
    MobStatusVfxParam param;
    param.m_effectId00 = 0x4f;
    param.m_owner08 = &mob->m_vfx9e0;
    dat_141568368->nt_effects_and_vfx_140965080(&param, 0, 0, 0, -1, -1);
    MobStatusTrail* trail = *reinterpret_cast<MobStatusTrail**>(reinterpret_cast<unsigned char*>(&mob->m_vfx9e0) + 0x20);
    if (trail != nullptr) {
        trail->sub_140102810();
    }
    mob->m_flags78 &= 0xffff7fdf;
}

void BadStatusMarking::End(Mob* mob) {
    if (mob != nullptr && mob->m_bad_status.m_obj1f8 != nullptr) {
        ShowIcon(mob->m_bad_status.m_obj1f8, kIconMarking, 0, 0);
        MobStatusVfxParam param;
        param.m_effectId00 = 0x15;
        param.m_owner08 = *reinterpret_cast<void**>(reinterpret_cast<unsigned char*>(mob->m_bad_status.m_obj1f8) + 0xc0);
        dat_141568368->nt_effects_and_vfx_140965080(&param, 0, 6, 0, -1, -1);
    }
}

void BadStatusMoveDown::End(Mob* mob) {
    if (mob != nullptr && mob->m_bad_status.m_obj1f8 != nullptr) {
        ShowIcon(mob->m_bad_status.m_obj1f8, kIconMoveDown, 0, 0);
    }
}

void BadStatusPoison::End(Mob* mob) {
    if (mob->m_sub11d0.m_state3f0 == 1) {
        mob->ChangeState(1);
    }
    if (mob->m_bad_status.m_obj1f8 != nullptr) {
        ShowIcon(mob->m_bad_status.m_obj1f8, kIconPoison, 0, 0);
    }
}

void BadStatusProvocation::End(Mob* mob) {
    m_by08 = nullptr;
    if (mob != nullptr && mob->m_bad_status.m_obj1f8 != nullptr) {
        ShowIcon(mob->m_bad_status.m_obj1f8, kIconProvocation, 0, 0);
    }
}

void MobBadStatus::GetScale(int status, float* out) const { *out = m_scales130[status]; }

MobStatusTime MobBadStatus::GetStunTime() const {
    const BadStatusStun* stun = static_cast<const BadStatusStun*>(m_imps010[kStun]);
    if (stun != nullptr) {
        return stun->m_time08;
    }
    return MobStatusTime(0);
}

void MobBadStatus::GetTime(int status, MobStatusTime* out) const { out->m_raw00 = m_times188[status]; }

void BadStatusCandy::Reset(Mob* mob) { m_time08 = 0; }

void MobBadStatus::Cancel(int status) {
    if (m_imps010[status] != nullptr) {
        m_imps010[status]->Reset(m_owner000);
    }
    m_active008 &= ~(1 << status);
    m_scales130[status] = 1.0f;
    m_times188[status] = 0;
}

// Some states end a stun.
void MobBadStatus::OnStateChange(int state) {
    if (static_cast<unsigned int>(state - 14) > 2 && state != 0x26) {
        m_owner000->m_flags68 &= ~2u;
    }
}

__forceinline void MobBadStatus::ClearInline() {
    m_owner000 = nullptr;
    m_active008 = 0;
    for (int i = 0; i < kCount; ++i) {
        m_scales130[i] = 1.0f;
        m_times188[i] = 0;
    }
    m_sound1e0.Stop();
}

void MobBadStatus::Clear() { ClearInline(); }

void MobBadStatus::SetOwner(Mob* mob) { m_owner000 = mob; }

void MobBadStatus::SetScale(int status, float scale) { m_scales130[status] = scale; }

void MobBadStatus::SetTime(int status, const int* time) { m_times188[status] = *time; }

void BadStatusCandy::Start(Mob* mob, float scale, const MobStatusTime* time) {
    m_time08 = MobStatusTime(dat_141568320->sub_1402f5220()->m_candySeconds18 * 60.0f);
    MobPlayStatusVfx(mob, 0);
    mob->m_flags78 |= 0x8020;
}

void BadStatusMarking::Start(Mob* mob, float scale, const MobStatusTime* time) {
    m_time08 = *time;
    m_endless0c = m_time08 == MobStatusTime(0);
    if (mob->m_bad_status.m_obj1f8 != nullptr) {
        ShowIcon(mob->m_bad_status.m_obj1f8, kIconMarking, 1, time->m_raw00);
    }
}

void BadStatusMoveDown::Start(Mob* mob, float scale, const MobStatusTime* time) {
    if (mob == nullptr) {
        return;
    }
    m_rate08 = scale * dat_141568320->sub_1402f5220()->m_moveDown14;
    MobStatusTime frames;
    int endless;
    if (time->m_raw00 == 0) {
        frames = MobStatusTime(0);
        endless = 1;
    } else {
        endless = 0;
        frames = MobStatusTime(time->ToFloat() * 60.0f);
    }
    m_time0c = frames;
    m_endless10 = endless;
    if (mob->m_bad_status.m_obj1f8 != nullptr) {
        ShowIcon(mob->m_bad_status.m_obj1f8, kIconMoveDown, 1, time->m_raw00);
    }
}

void BadStatusPoison::Start(Mob* mob, float scale, const MobStatusTime* time) {
    const MobStatusRates* rates = dat_141568320->sub_1402f5220();
    float health = mob->m_stats0b0.m_factor054;
    m_damage08 = (health < 50000.0f ? health : 50000.0f) * rates->m_poison1c * (1.0f / 6000.0f) * scale;
    MobStatusTime frames;
    int endless;
    if (time->m_raw00 == 0) {
        frames = MobStatusTime(0);
        endless = 1;
    } else {
        endless = 0;
        frames = MobStatusTime(time->ToFloat() * 60.0f);
    }
    m_time0c = frames;
    m_endless10 = endless;
    if (mob->m_bad_status.m_obj1f8 != nullptr) {
        ShowIcon(mob->m_bad_status.m_obj1f8, kIconPoison, 1, time->m_raw00);
    }
}

void BadStatusProvocation::Start(Mob* mob, float scale, const MobStatusTime* time) {
    if (mob != nullptr) {
        int kind = mob->GetControlKind();
        if ((kind != 0 && kind != 2) || !mob->IsLocalPlayer() || static_cast<unsigned int>(mob->m_sub1fd0.GetKind()) <= 1) {
            if (m_by08 != nullptr) {
                sub_140078380(mob, m_by08, 0);
                m_by08 = nullptr;
            } else {
                sub_140078380(mob, mob->m_link1e20[0], 0);
            }
            if (mob->m_bad_status.m_obj1f8 != nullptr) {
                ShowIcon(mob->m_bad_status.m_obj1f8, kIconProvocation, 1, time->m_raw00);
            }
            return;
        }
    }
    m_by08 = nullptr;
}

void BadStatusStun::Start(Mob* mob, float scale, const MobStatusTime* time) {
    if (mob->m_stunFrames1df4 > 0.0f && !mob->IsStaminaBreakStarting()) {
        m_time08 = MobStatusTime(mob->m_stunFrames1df4);
    } else {
        m_time08 = MobStatusTime(mob->m_stunFrames1df0);
    }
}

int BadStatusCandy::Update(Mob* mob, const MobStatusTime* step) {
    if (m_time08.m_raw00 <= 0) {
        mob->m_dashBackwards8c = 2;
        mob->ChangeState(0xf);
        return 1;
    }
    m_time08.m_raw00 -= step->m_raw00;
    return 0;
}

int BadStatusMarking::Update(Mob* mob, const MobStatusTime* step) {
    if (m_endless0c == 0) {
        if (m_time08.m_raw00 <= 0) {
            return 1;
        }
        Subtract(&m_time08, step);
    }
    return 0;
}

int BadStatusMoveDown::Update(Mob* mob, const MobStatusTime* step) {
    if (m_endless10 == 0) {
        if (m_time0c.m_raw00 <= 0) {
            return 1;
        }
        Subtract(&m_time0c, step);
        ShowIcon(mob->m_bad_status.m_obj1f8, kIconMoveDown, 1, m_time0c.m_raw00);
    }
    return 0;
}

// Poison never kills: it ends at the last point of health.
int BadStatusPoison::Update(Mob* mob, const MobStatusTime* step) {
    if (mob->vf62()) {
        return 1;
    }
    MobStatusBattle* battle = dat_1415681c0;
    if (battle != nullptr && battle->xv2p_ProtectIsGbbMode() && battle->sub_140155e40()) {
        return 0;
    }
    mob->Damage(step->ToFloat() * m_damage08, 0.0f, 0, 1, 1, 0);
    if (mob->m_stats0b0.m_value50 <= 1.0f) {
        return 1;
    }
    if (m_endless10 == 0) {
        if (m_time0c.m_raw00 <= 0) {
            return 1;
        }
        m_time0c.m_raw00 -= step->m_raw00;
        ShowIcon(mob->m_bad_status.m_obj1f8, kIconPoison, 1, m_time0c.m_raw00);
    }
    return 0;
}

int BadStatusProvocation::Update(Mob* mob, const MobStatusTime* step) {
    if (mob != nullptr && mob->m_sub1fd0.HasFighter()) {
        int ends = 0;
        if (mob->m_sub1fd0.m_target050->vf62()) {
            ends = 1;
        }
        if (mob->m_sub1fd0.GetTarget()->m_sub11d0.m_state3f0 == 0x30) {
            ends = 1;
        }
        if (mob->m_sub1fd0.GetTarget()->m_sub11d0.m_state3f0 == 0x51) {
            ends = 1;
        }
        if (ends == 0) {
            return 0;
        }
    }
    m_by08 = nullptr;
    return 1;
}

void MobBadStatus::Update(const MobStatusTime* step) {
    unsigned int now = m_owner000->m_flags68;
    unsigned int immune = m_owner000->m_immune6c;
    unsigned int started = ~m_active008 & now;
    unsigned int ended = ~now & m_active008;
    for (unsigned int i = 0; i < kCount; ++i) {
        if (m_imps010[i] == nullptr) {
            continue;
        }
        unsigned int bit = 1u << i;
        UpdateSound(i);
        if ((immune & bit) != 0) {
            if ((now & bit) != 0) {
                if ((started & bit) == 0) {
                    m_imps010[i]->End(m_owner000);
                }
                m_owner000->m_flags68 &= ~bit;
            } else if ((ended & bit) != 0) {
                m_imps010[i]->End(m_owner000);
            }
        } else if ((started & bit) != 0) {
            MobStatusTime time(m_times188[i]);
            m_imps010[i]->Start(m_owner000, m_scales130[i], &time);
        } else if ((ended & bit) != 0) {
            m_imps010[i]->End(m_owner000);
        } else if ((now & bit) != 0) {
            MobStatusTime time(*step);
            if (m_imps010[i]->Update(m_owner000, &time)) {
                m_owner000->m_flags68 &= ~bit;
            }
        }
    }
    m_active008 = now;
}

// The voice line of the one who turned the fighter into candy.
void MobBadStatus::UpdateSound(int status) {
    unsigned int before = m_active008;
    unsigned int now = m_owner000->m_flags68;
    unsigned int ended = ~now & before;
    unsigned int bit = 1 << status;
    unsigned int started = ~before & bit;
    if (status != kCandy) {
        return;
    }
    if ((now & started) != 0) {
        if (m_sound1e0.m_handle00 != nullptr) {
            m_sound1e0.Stop();
        }
        Mob* mob = m_owner000;
        if (mob != nullptr) {
            Mob* by = mob->m_link1e20[0];
            if (by != nullptr) {
                MobObj9D8* sounds = by->m_obj9d8;
                if (sounds != nullptr) {
                    int slot = by->GetSkillSlot();
                    if (static_cast<unsigned int>(slot) <= 8) {
                        int bank = reinterpret_cast<const int*>(reinterpret_cast<const unsigned char*>(sounds) + 0x10)[slot];
                        if (bank >= 0) {
                            m_sound1e0.m_handle00 = Sound::CreateHandle(bank, 0);
                        }
                    }
                }
            }
        }
        if (m_sound1e0.m_handle00 != nullptr) {
            m_sound1e0.m_handle00->PlayCue(4, 0, 0, 0, 0);
        }
    } else if ((ended & bit) != 0) {
        if (m_sound1e0.m_handle00 != nullptr) {
            m_sound1e0.m_handle00->PlayCue(5, 0, 0, 0, 0);
        }
    } else {
        Sound::Handle* sound;
        Mob* mob = m_owner000;
        if (mob != nullptr && (sound = m_sound1e0.m_handle00) != nullptr && !sound->IsStopped()) {
            Eva::EmVector pos = mob->GetCenterPos();
            Eva::EmVector dir = mob->GetDir1cd0();
            Eva::EmCamera* camera = dat_14157f168->GetCamera();
            Eva::EmVector eye = Eva::EmMathConst::vZero;
            Eva::EmVector forward = Eva::EmMathConst::vZero;
            if (camera != nullptr) {
                eye = camera->GetPosition();
                forward = camera->GetInterest() - eye;
            }
            sound->SetSourceTransform(&pos, &dir);
            sound->SetListenerTransform(&eye, &forward);
            sound->UpdateDistanceControl(&pos, &eye, g_moveSoundRange140f6e4b8);
        } else if ((now & bit) == 0) {
            m_sound1e0.Stop();
        }
    }
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG

void MobStopStatusVfx(XG::Game::Battle::Mob* mob) {
    MobStatusVfxParam param;
    param.m_effectId00 = 0x4d;
    param.m_owner08 = mob->GetVfxOwner();
    dat_141568368->nt_effects_and_vfx_140965080(&param, 0, 0, 1, -1, -1);
}

void MobRestartStatusVfx(XG::Game::Battle::Mob* mob) {
    MobStatusVfx* vfx = dat_141568368;
    MobStatusVfxParam param;
    param.m_effectId00 = 0x4d;
    param.m_owner08 = mob->GetVfxOwner();
    vfx->nt_effects_and_vfx_140965080(&param, 0, 0, 1, -1, -1);
    vfx->nt_effects_and_vfx_140965080(&param, 0, 0, 0, -1, -1);
}

void MobPlayStatusVfx(XG::Game::Battle::Mob* mob, int stop) {
    MobStatusVfx* vfx = dat_141568368;
    {
        MobStatusVfxParam param;
        param.m_effectId00 = 0x4d;
        param.m_owner08 = mob->GetVfxOwner();
        vfx->nt_effects_and_vfx_140965080(&param, 0, 0, stop, -1, -1);
    }
    if (stop == 0) {
        MobStatusVfxParam param;
        param.m_effectId00 = 0x4e;
        param.m_owner08 = mob->GetVfxOwner();
        vfx->nt_effects_and_vfx_140965080(&param, 0, 0, 0, -1, -1);
    }
}
