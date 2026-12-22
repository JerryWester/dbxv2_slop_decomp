#include "Game/Battle/MobSound.h"
#include "Eva/EmCamera.h"
#include "Game/Battle/CameraManager.h"
#include "Game/Battle/Mob.h"
#include "Game/Battle/MobAction.h"
#include "Game/Battle/MobStateUtil.h"
#include "Game/Sound/Handle.h"
#include "Game/Sound/System.h"
#include "GE/Heap.h"
#include <cstring>
#include <vector>
#include <xmmintrin.h>

namespace {

typedef XG::Game::Battle::MobStatsB0::SkillData SkillData;

// The banks of the battle and of the skills (GUESS: names).
struct SoundSkillBanks {
    SoundSkillBanks();
    int m_unk00;
    short m_unk04;
    short m_bank06;
    short m_voiceBank08;
    short m_unk0a;
};
struct SoundFiles {
    SoundSkillBanks sub_140172d70(const SkillData* skill, int chara, int costume, int variant);
    void sub_140173af0(const SkillData* skill, int chara, int costume, int variant);

    unsigned char m_pad00[0x08];
    int m_battleBank08;
    int m_groundBank0c;
    int m_unk10;
    int m_systemBank14;
};

// Which characters a skill has a sound for (GUESS: names).
struct SoundSkillUser {
    char m_code00[0xa0];
    short m_charasa0[8];
    unsigned char m_padb0[0x04];
};
struct SoundSkillUsers {
    unsigned char m_pad00[0x08];
    short m_count08;
    unsigned char m_pad0a[0x06];
    unsigned int m_offset10;
};
struct SoundFileTable {
    virtual void vf00();
    virtual void vf01();
    virtual void vf02();
    virtual void vf03();
    SoundSkillUsers* sub_140113d60(int index);
};

struct SoundStage {
    unsigned char m_pad000[0x928];
    int m_stage928;
};
struct SoundBattle {
    XG::Game::Battle::Mob* GetMob(int index) {
        return static_cast<unsigned int>(index) < 14 ? m_mobs3a58[index] : nullptr;
    }

    unsigned char m_pad0000[0xe0];
    XG::Game::Battle::MobPlayerSetup m_setups00e0[14];
    unsigned char m_pad1c00[0x1e58];
    XG::Game::Battle::Mob* m_mobs3a58[14];
    unsigned char m_pad3ac8[0xfa0];
    SoundStage* m_stage4a68;
};
static_assert(offsetof(SoundBattle, m_mobs3a58) == 0x3a58, "SoundBattle fighters");
static_assert(offsetof(SoundBattle, m_stage4a68) == 0x4a68, "SoundBattle stage");

struct SoundQuest {
    int sub_14080f640();
};

// What a ray hit (MobRayHit of the fighter).
struct SoundRayBody {
    SoundRayBody() : m_body00(0xffffff), m_key04(0xffff), m_unk08(-1), m_surface0c(0), m_unk10(-1), m_unk18(nullptr) {}
    unsigned int m_body00;
    unsigned short m_key04;
    int m_unk08;
    int m_surface0c;
    int m_unk10;
    void* m_unk18;
};
struct SoundRayHit {
    SoundRayHit() : m_unk68(nullptr) {
        m_pos00.v = _mm_setzero_ps();
        m_normal10.v = _mm_setzero_ps();
        m_fraction20 = 3.40282e+38f;
    }
    XG::Eva::EmVector m_pos00;
    XG::Eva::EmVector m_normal10;
    float m_fraction20;
    SoundRayBody m_bodies28[2];
    void* m_unk68;
};
struct SoundStageMaterials {
    __int64 sub_14030a180(const SoundRayHit* hit);  // what the ground is made of
};
struct SoundStageWorld {
    unsigned char m_pad00[0x70];
    SoundStageMaterials* m_materials70;
};

}  // namespace

extern SoundFiles* g_14157fa70;
extern SoundFileTable* g_141568238;
extern SoundBattle* dat_1415681c0;
extern SoundQuest* g_1415681b8;
extern XG::Game::Sound::System* g_1415681f0;
extern XG::Game::Battle::CameraManager* dat_14157f168;
extern std::vector<SoundStageWorld*> g_141587a58;

int xv2p_ProtectIsGbbMode();
int sub_140290000(const char* code);  // character code to id
int sub_1402900c0(int chara);         // whether it is a created character
const SkillData* sub_140262880(int slot, int id);
int sub_1401441f0(const XG::Eva::EmVector* from, const XG::Eva::EmVector* to, int layers, XG::Eva::EmVector* pos,
                  XG::Eva::EmVector* normal, SoundRayHit* hit);

namespace XG {
namespace Game {
namespace Sound {
Handle* CreateHandle(int cue, int keep_playing);
int CreateAndPlayCue(int bank, int cue, int tag, void* source, void* velocity, void* listener, void* forward, float maximum,
                     int arg9, int arg10, int arg11);
}  // namespace Sound
namespace Battle {

namespace {

__forceinline Eva::EmVector Scale(const Eva::EmVector& a, float by) {
    Eva::EmVector out;
    out.v = _mm_mul_ps(a.v, _mm_set1_ps(by));
    return out;
}

const int kReleaseTime = 500;
const float kRange = 100.0f;

__forceinline int GetVariant(Mob* mob) {
    MobBody* body = mob->GetBody();
    return body != nullptr ? body->vf31() : 0;
}

__forceinline void GetSkillBanks(Mob* mob, const SkillData* skill, int* bank, int* voiceBank) {
    if (skill != nullptr) {
        int chara = mob->GetStats().m_model0c;
        int costume = mob->GetStats().m_partSet08;
        SoundSkillBanks banks = g_14157fa70->sub_140172d70(skill, chara, costume, GetVariant(mob));
        *voiceBank = banks.m_voiceBank08;
        *bank = banks.m_bank06;
    } else {
        *voiceBank = -1;
        *bank = -1;
    }
}

__forceinline void Release(Sound::Handle*& handle) {
    if (handle != nullptr) {
        Menu::sub_140363bf0(handle);
        handle = nullptr;
    }
}


__forceinline void SetPlace(Sound::Handle* handle, const Eva::EmVector* pos, const Eva::EmVector* dir, const Eva::EmVector* eye,
                            const Eva::EmVector* forward) {
    handle->SetSourceTransform(pos, dir);
    handle->SetListenerTransform(eye, forward);
    handle->UpdateDistanceControl(pos, eye, kRange);
}

__forceinline void GetHitCueInline(const MobHitEntry* entry, const MobHitAction* action, int* kind, int* cue) {
    *kind = -1;
    *cue = -1;
    if (entry->m_value0c < 0) {
        return;
    }
    if (entry->m_value0e >= 0) {
        *kind = entry->m_value0c;
        *cue = entry->m_value0e;
        return;
    }
    int strong = 0;
    if (action != nullptr && action->m_kind4c == 2) {
        strong = 1;
    }
    int value;
    switch (entry->m_code00) {
    case 1:
        if (action != nullptr && ((action->m_kind4c >= 2 && action->m_kind4c <= 4) || action->m_kind4c == 11)) {
            value = 0x3d;
        } else {
            value = 0x39;
        }
        break;
    case 2:
    case 0x14:
    case 0x15:
        value = 0x44;
        break;
    case 3:
    case 5:
    case 6:
    case 8:
        value = strong != 0 ? 0x35 : 0x32;
        break;
    case 7:
    case 0x19:
    case 0x1a:
    case 0x1b:
    case 0x1c:
        value = strong + 0x34;
        break;
    case 4:
    case 9:
        value = strong * 2 + 0x33;
        break;
    default:
        return;
    }
    *cue = value;
    *kind = 0;
}

// Changes the cue for the ground under the fighter, -1 for none.
__forceinline void SetGroundCue(const Eva::EmVector& pos, int& cue) {
    if (dat_1415681c0 == nullptr || dat_1415681c0->m_stage4a68 == nullptr) {
        cue = -1;
        return;
    }
    if (static_cast<int>(g_141587a58.size()) <= 0) {
        cue = -1;
        return;
    }
    SoundStageWorld* world = g_141587a58[0];
    if (world == nullptr) {
        cue = -1;
        return;
    }
    SoundStageMaterials* materials = world->m_materials70;
    if (materials == nullptr) {
        cue = -1;
        return;
    }
    Eva::EmVector from = pos;
    Eva::EmVector to = pos;
    from.y += 1.0f;
    to.y -= 1.0f;
    Eva::EmVector stop;
    SoundRayHit hit;
    if (sub_1401441f0(&from, &to, 0x1d, &stop, nullptr, &hit) == 0) {
        cue = -1;
        return;
    }
    int surface;
    if (dat_1415681c0 != nullptr && dat_1415681c0->m_stage4a68 != nullptr && dat_1415681c0->m_stage4a68->m_stage928 == 60 &&
        hit.m_bodies28[1].m_surface0c == 1) {
        if (materials->sub_14030a180(&hit) == 16) {
            cue = -1;
            return;
        }
        cue += 2;
    } else {
        surface = hit.m_bodies28[1].m_surface0c;
        if (surface != 1 && surface != 2 && surface != 4 && surface != 5 && surface != 9) {
            cue = -1;
            return;
        }
        switch (materials->sub_14030a180(&hit)) {
        case 1:
            break;
        case 3:
            cue += 1;
            break;
        case 4:
            cue += 3;
            break;
        case 7:
            cue += 4;
            break;
        case 16:
            cue = -1;
            return;
        default:
            cue += 2;
            break;
        }
    }
}

// Plays a cue with a slot that has its handle.
template <class Slot, Slot (MobSound::*Slots)[MobSound::kSlots]>
__forceinline void StartSlot(MobSound* sounds, int i, int kind, int cue, Eva::EmCamera* camera, const Eva::EmVector* pos, const Eva::EmVector* dir,
                             const Eva::EmVector* eye, const Eva::EmVector* forward) {
    Sound::Handle* handle = (sounds->*Slots)[i].m_handle00;
    if (handle == nullptr) {
        return;
    }
    handle->PlayCue(cue, 0, 0, 0, 0);
    (sounds->*Slots)[i].m_cue0c = cue;
    (sounds->*Slots)[i].m_kind08 = kind;
    handle = (sounds->*Slots)[i].m_handle00;
    if (handle != nullptr && camera != nullptr) {
        SetPlace(handle, pos, dir, eye, forward);
    }
}
// Plays a cue unless it is playing already.
template <class Slot, Slot (MobSound::*Slots)[MobSound::kSlots]>
__forceinline void StartOnce(MobSound* sounds, int kind, int cue, Eva::EmCamera* camera, const Eva::EmVector* pos,
                             const Eva::EmVector* dir, const Eva::EmVector* eye, const Eva::EmVector* forward) {
    for (int i = 0; i < MobSound::kSlots; ++i) {
        if ((sounds->*Slots)[i].m_kind08 == kind && (sounds->*Slots)[i].m_cue0c == cue) {
            return;
        }
    }
    int i = 0;
    for (;; ++i) {
        if (i >= MobSound::kSlots) {
            return;
        }
        if ((sounds->*Slots)[i].m_handle00 == nullptr) {
            break;
        }
    }
    if ((sounds->*Slots)[i].m_cue0c == -1) {
        if (g_1415681f0 == nullptr) {
            return;
        }
        int bank = sounds->GetBank(kind);
        if (bank >= 0) {
            (sounds->*Slots)[i].m_handle00 = Sound::CreateHandle(bank, 0);
        }
    }
    StartSlot<Slot, Slots>(sounds, i, kind, cue, camera, pos, dir, eye, forward);
}

__forceinline bool IsHoldCue(int cue) { return cue == 0x36 || cue == 0x3d; }
__forceinline bool IsHoldEndCue(int cue) { return cue == 0x37 || cue == 0x3e; }

}  // namespace

__forceinline void MobSoundSlot::Clear() {
    Release(m_handle00);
    m_kind08 = 0;
    m_cue0c = -1;
}

__forceinline void MobHoldSoundSlot::Clear() {
    Release(m_handle00);
    m_kind08 = 0;
    m_cue0c = -1;
    m_stopped10 = 0;
}

__forceinline void MobSkillSoundSlot::Clear() {
    Release(m_handle00);
    m_kind08 = 0;
    m_cue0c = -1;
    m_skillSlot10 = -1;
}

__forceinline void MobSoundSlot::Stop() {
    if (m_handle00 != nullptr) {
        m_handle00->StopWithReleaseTime(kReleaseTime);
    }
}

__forceinline void MobSoundSlot::StopAndForget() {
    if (m_handle00 != nullptr) {
        m_handle00->StopWithReleaseTime(kReleaseTime);
        m_cue0c = -1;
    }
}

__forceinline void MobHoldSoundSlot::Stop() {
    if (m_handle00 != nullptr) {
        if (m_handle00->GetPlayer() != nullptr) {
            m_stopped10 = 1;
        }
        m_handle00->StopWithReleaseTime(kReleaseTime);
    }
}

__forceinline void MobSkillSoundSlot::StopAndForget() {
    if (m_handle00 != nullptr) {
        m_handle00->StopWithReleaseTime(kReleaseTime);
        m_cue0c = -1;
        m_skillSlot10 = -1;
    }
}

__forceinline void MobSound::PlayInline(int kind, int cue, int flags) {
    Eva::EmVector pos = m_mob000->GetCenterPos();
    PlayAt(kind, cue, pos, m_mob000->GetDir1cd0(), flags);
}

// 0x140115250
MobSound::MobSound(Mob* mob) : m_mob000(mob), m_bank008(-1), m_voiceBank00c(-1), m_skillSlot178(-1), m_noPlace260(0) {
    for (int i = 0; i < kSkills; ++i) {
        m_skillBanks010[i] = -1;
        m_skillVoiceBanks034[i] = -1;
    }
    for (int i = 0; i < kPlayers; ++i) {
        for (int j = 0; j < kSkills; ++j) {
            m_playerSkills268[i][j] = nullptr;
            m_playerBanks658[i][j] = -1;
            m_playerVoiceBanks850[i][j] = -1;
        }
    }
}

// 0x140115660
MobSound::~MobSound() {
    Clear();
}

void MobSound::operator delete(void* p) {
    HeapFree(p);
}

// 0x140115680: the sound of a hit, either its own or one for its kind.
void MobSound::GetHitCue(const MobHitEntry* entry, const MobHitAction* action, int* kind, int* cue) {
    GetHitCueInline(entry, action, kind, cue);
}

// 0x1401157b0: returns 0 while banks are still loading.
int MobSound::ForgetUnloadedBanks() {
    if (g_1415681f0->ArePendingBanksEmpty()) {
        for (int i = 0; i < sizeof(m_skillBanks010) / sizeof(m_skillBanks010[0]); ++i) {
            if (m_skillBanks010[i] >= 0 && !g_1415681f0->IsBankLoaded(m_skillBanks010[i])) {
                m_skillBanks010[i] = -1;
            }
        }
        for (int i = 0; i < sizeof(m_skillVoiceBanks034) / sizeof(m_skillVoiceBanks034[0]); ++i) {
            if (m_skillVoiceBanks034[i] >= 0 && !g_1415681f0->IsBankLoaded(m_skillVoiceBanks034[i])) {
                m_skillVoiceBanks034[i] = -1;
            }
        }
        for (int i = 0; i < kPlayers; ++i) {
            for (int j = 0; j < kSkills; ++j) {
                if (m_playerBanks658[i][j] >= 0 && !g_1415681f0->IsBankLoaded(m_playerBanks658[i][j])) {
                    m_playerBanks658[i][j] = -1;
                }
                if (m_playerVoiceBanks850[i][j] >= 0 && !g_1415681f0->IsBankLoaded(m_playerVoiceBanks850[i][j])) {
                    m_playerVoiceBanks850[i][j] = -1;
                }
            }
        }
        return 1;
    }
    return 0;
}

// 0x1401158d0: loads what this fighter says and plays when it uses the skills of a player.
void MobSound::LoadSkillSet(int player, const MobPlayerSetup* setup) {
    SoundBattle* battle = dat_1415681c0;
    if (static_cast<unsigned int>(player) > kPlayers - 1) {
        return;
    }
    const SoundSkillUsers* users = g_141568238->sub_140113d60(2);
    if (users == nullptr) {
        return;
    }
    for (int i = 0; i < kSkills; ++i) {
        m_playerSkills268[player][i] = nullptr;
        m_playerBanks658[player][i] = -1;
        m_playerVoiceBanks850[player][i] = -1;
    }
    const short* ids = setup->m_skills34;
    Mob* mob = battle->GetMob(player);
    if (mob != nullptr) {
        MobStatsB0& stats = mob->GetStats();
        if (stats.HasPartner()) {
            Mob* partner = stats.GetPartner();
            if (partner != nullptr) {
                ids = battle->m_setups00e0[static_cast<unsigned int>(partner->m_index44)].m_skills34;
            }
        }
    }
    for (int i = 0; i < kSkills; ++i) {
        const SkillData* skill = sub_140262880(i, ids[i]);
        const SoundSkillUser* list = reinterpret_cast<const SoundSkillUser*>(reinterpret_cast<const unsigned char*>(users) + users->m_offset10);
        if (skill == nullptr) {
            continue;
        }
        const SoundSkillUser* user = nullptr;
        for (int j = 0; j < users->m_count08; ++j) {
            if (std::strcmp(list[j].m_code00, skill->m_code00) == 0) {
                user = &list[j];
                break;
            }
        }
        if (user == nullptr) {
            continue;
        }
        int uses = 0;
        if (sub_1402900c0(m_mob000->GetStats().m_model0c) == 0) {
            for (int j = 0; j < 8; ++j) {
                int chara = user->m_charasa0[j];
                if (chara >= 0 && chara == m_mob000->GetStats().m_model0c) {
                    uses = 1;
                }
            }
            if (uses == 0) {
                continue;
            }
        }
        int chara = m_mob000->GetStats().m_model0c;
        int costume = m_mob000->GetStats().m_partSet08;
        SoundSkillBanks banks = g_14157fa70->sub_140172d70(skill, chara, costume, GetVariant(m_mob000));
        m_playerSkills268[player][i] = skill;
        m_playerBanks658[player][i] = banks.m_bank06;
        m_playerVoiceBanks850[player][i] = banks.m_voiceBank08;
    }
}

// 0x140115cc0
void MobSound::LoadSkill(int slot, const MobStatsB0::SkillData* skill) {
    int bank;
    int voiceBank;
    GetSkillBanks(m_mob000, skill, &bank, &voiceBank);
    m_skillBanks010[slot] = bank;
    m_skillVoiceBanks034[slot] = voiceBank;
}

// 0x140115d70
void MobSound::LoadSkills() {
    for (int i = 0; i < kSkills; ++i) {
        int bank;
        int voiceBank;
        GetSkillBanks(m_mob000, m_mob000->GetStats().GetSkills()[i].m_data00, &bank, &voiceBank);
        m_skillBanks010[i] = bank;
        m_skillVoiceBanks034[i] = voiceBank;
    }
}

__forceinline void MobSound::PlayHitAtInline(const MobHitEntry* entry, const MobHitAction* action, Eva::EmVector pos, Eva::EmVector dir) {
    int flags = 0;
    int kind;
    int cue;
    GetHitCueInline(entry, action, &kind, &cue);
    if (kind < 0) {
        return;
    }
    if (IsHoldCue(cue)) {
        flags |= FLAG_HOLD;
    }
    if (IsHoldEndCue(cue)) {
        for (int i = 0; i < kSlots; ++i) {
            m_holds118[i].Stop();
        }
    }
    PlayAt(kind, cue, pos, dir, flags);
}

// 0x140115e30
void MobSound::PlayHit(const MobHitEntry* entry, const MobHitAction* action) {
    Eva::EmVector pos = m_mob000->GetCenterPos();
    PlayHitAtInline(entry, action, pos, m_mob000->GetDir1cd0());
}

// 0x140116030
void MobSound::PlayHitAt(const MobHitEntry* entry, const MobHitAction* action, Eva::EmVector pos, Eva::EmVector dir) {
    PlayHitAtInline(entry, action, pos, dir);
}

// 0x140116210: the end of the sound that is held, the cue after it.
void MobSound::PlayHoldEnd() {
    int next = -1;
    for (int i = 0; i < kSlots; ++i) {
        if (m_holds118[i].m_handle00 == nullptr) {
            continue;
        }
        if (m_holds118[i].m_kind08 == 0 && IsHoldCue(m_holds118[i].m_cue0c)) {
            next = m_holds118[i].m_cue0c + 1;
        }
        if (next >= 0) {
            PlayInline(0, next, 0);
            return;
        }
    }
}

// 0x1401162c0
void MobSound::Play(int kind, int cue, int flags) {
    PlayInline(kind, cue, flags);
}

// 0x140116350
void MobSound::PlayAt(int kind, int cue, Eva::EmVector pos, Eva::EmVector dir, int flags) {
    if (cue < 0) {
        return;
    }
    if (g_1415681f0 == nullptr) {
        return;
    }
    if (xv2p_ProtectIsGbbMode() && g_1415681b8 != nullptr && g_1415681b8->sub_14080f640()) {
        return;
    }
    if ((kind == KIND_VOICE || kind == KIND_SKILL_VOICE) && static_cast<unsigned int>(m_mob000->m_mode40 - 1) <= 1) {
        m_mob000->GetBody()->vf66(&pos, 2);
    }
    Eva::EmVector eye;
    Eva::EmVector forward;
    Eva::EmCamera* camera = dat_14157f168->GetCamera();
    if (m_noPlace260 != 0) {
        camera = nullptr;
    } else if (camera != nullptr) {
        eye = camera->GetPosition();
        forward = camera->GetInterest() - eye;
    }
    if (MobStateUtil::IsCombiOwner(m_mob000) || MobStateUtil::IsCombiPartner(m_mob000)) {
        eye = pos;
        eye = eye + Scale(dir, 0.2f);
        forward = -dir;
    }
    if ((flags & FLAG_COMBI_VOICE) != 0 && m_mob000->GetValue6628() >= 0) {
        MobSubB10& combi = m_mob000->GetCombiHudComponent();
        Mob* first = combi.Func107470();
        Mob* second = combi.Func1074A0();
        Mob* speaker = combi.Func1074E0();
        if (first != nullptr && second != nullptr && speaker != nullptr && speaker->m_index44 != m_mob000->m_index44) {
            int created = sub_1402900c0(first->GetStats().m_model0c);
            created |= sub_1402900c0(second->GetStats().m_model0c) * 2;
            if (first->m_index44 == m_mob000->m_index44) {
                if (created == 1) {
                    return;
                }
            } else if (second->m_index44 == m_mob000->m_index44) {
                switch (created) {
                case 0:
                    return;
                case 1:
                    break;
                case 2:
                    return;
                case 3:
                    return;
                }
            }
        }
    }
    if (kind == KIND_GROUND) {
        SetGroundCue(m_mob000->m_pos1a70, cue);
        if (cue < 0) {
            return;
        }
    }
    if ((flags & FLAG_FOLLOW) != 0) {
        int i = 0;
        for (;; ++i) {
            if (i >= kSlots) {
                return;
            }
            if (m_following058[i].m_kind08 == kind && m_following058[i].m_cue0c == cue) {
                break;
            }
            if (m_following058[i].m_handle00 == nullptr) {
                if (g_1415681f0 != nullptr) {
                    int bank = GetBank(kind);
                    if (bank >= 0) {
                        m_following058[i].m_handle00 = Sound::CreateHandle(bank, 0);
                    }
                }
                break;
            }
        }
        StartSlot<MobSoundSlot, &MobSound::m_following058>(this, i, kind, cue, camera, &pos, &dir, &eye, &forward);
    } else if ((flags & FLAG_ONCE_08) != 0) {
        StartOnce<MobSoundSlot, &MobSound::m_slots098>(this, kind, cue, camera, &pos, &dir, &eye, &forward);
    } else if ((flags & FLAG_ONCE_100) != 0) {
        if (g_1415681f0 == nullptr) {
            return;
        }
        for (int j = 0; j < kSlots; ++j) {
            if (m_slots180[j].m_kind08 == kind && m_slots180[j].m_cue0c == cue) {
                return;
            }
        }
        for (int j = 0; j < kSlots; ++j) {
            MobSoundSlot& slot = m_slots180[j];
            if (slot.m_handle00 != nullptr) {
                continue;
            }
            if (slot.m_cue0c == -1) {
                int bank = GetBank(kind);
                if (bank >= 0) {
                    slot.m_handle00 = Sound::CreateHandle(bank, 0);
                }
            }
            if (slot.m_handle00 == nullptr) {
                return;
            }
            if (camera != nullptr) {
                slot.m_handle00->SetSourceTransform(&pos, &dir);
                slot.m_handle00->SetListenerTransform(&eye, &forward);
                slot.m_handle00->UpdateDistanceControl(&pos, &eye, kRange);
            }
            slot.m_handle00->SetTag(m_mob000->m_index44 + 1);
            slot.m_handle00->PlayCue(cue, 0, 0, 0, 0);
            slot.m_kind08 = kind;
            slot.m_cue0c = cue;
            return;
        }
    } else if ((flags & FLAG_SKILL) != 0) {
        int skillSlot = m_skillSlot178;
        if (g_1415681f0 == nullptr) {
            return;
        }
        for (int j = 0; j < kSlots; ++j) {
            if (m_skills200[j].m_kind08 == kind && m_skills200[j].m_cue0c == cue && m_skills200[j].m_skillSlot10 == skillSlot) {
                return;
            }
        }
        for (int j = 0; j < kSlots; ++j) {
            MobSkillSoundSlot& slot = m_skills200[j];
            if (slot.m_handle00 != nullptr) {
                continue;
            }
            if (slot.m_cue0c == -1) {
                int bank = GetBank(kind);
                if (bank >= 0) {
                    slot.m_handle00 = Sound::CreateHandle(bank, 0);
                }
            }
            if (slot.m_handle00 == nullptr) {
                return;
            }
            if (camera != nullptr) {
                slot.m_handle00->SetSourceTransform(&pos, &dir);
                slot.m_handle00->SetListenerTransform(&eye, &forward);
                slot.m_handle00->UpdateDistanceControl(&pos, &eye, kRange);
            }
            slot.m_handle00->SetTag(m_mob000->m_index44 + 1);
            slot.m_handle00->PlayCue(cue, 0, 0, 0, 0);
            slot.m_kind08 = kind;
            slot.m_cue0c = cue;
            slot.m_skillSlot10 = skillSlot;
            return;
        }
    } else if ((flags & FLAG_HOLD) != 0) {
        StartOnce<MobHoldSoundSlot, &MobSound::m_holds118>(this, kind, cue, camera, &pos, &dir, &eye, &forward);
    } else if ((flags & FLAG_ONCE_40) != 0) {
        StartOnce<MobSoundSlot, &MobSound::m_slots0d8>(this, kind, cue, camera, &pos, &dir, &eye, &forward);
    } else if ((flags & FLAG_ONCE_800) != 0) {
        StartOnce<MobSoundSlot, &MobSound::m_slots1c0>(this, kind, cue, camera, &pos, &dir, &eye, &forward);
    } else {
        if ((kind == KIND_VOICE || kind == KIND_SKILL_VOICE || kind == KIND_ULTIMATE) && (flags & FLAG_MOTION) != 0) {
            m_mob000->PlayBodyMotion(cue);
        }
        int bank = GetBank(kind);
        if (bank < 0) {
            return;
        }
        if (camera != nullptr) {
            Sound::CreateAndPlayCue(bank, cue, m_mob000->m_index44 + 1, &pos, &dir, &eye, &forward, kRange, 0, 0, 0);
        } else {
            Sound::CreateAndPlayCue(bank, cue, m_mob000->m_index44 + 1, nullptr, nullptr, nullptr, nullptr, -1.0f, 0, 0, 0);
        }
    }
}

// 0x140117050
void MobSound::UnloadSkill(int slot, const MobStatsB0::SkillData* skill) {
    if (skill == nullptr) {
        return;
    }
    if (m_skillBanks010[slot] >= 0 || m_skillVoiceBanks034[slot] >= 0) {
        int chara = m_mob000->GetStats().m_model0c;
        int costume = m_mob000->GetStats().m_partSet08;
        g_14157fa70->sub_140173af0(skill, chara, costume, GetVariant(m_mob000));
    }
}

// 0x1401170d0
void MobSound::Clear() {
    for (int i = 0; i < kSlots; ++i) {
        m_following058[i].Clear();
    }
    for (int i = 0; i < kSlots; ++i) {
        m_slots098[i].Clear();
    }
    for (int i = 0; i < kSlots; ++i) {
        m_slots0d8[i].Clear();
    }
    for (int i = 0; i < kSlots; ++i) {
        m_holds118[i].Clear();
    }
    for (int i = 0; i < kSlots; ++i) {
        m_slots180[i].Clear();
    }
    for (int i = 0; i < kSlots; ++i) {
        m_slots1c0[i].Clear();
    }
    for (int i = 0; i < kSlots; ++i) {
        m_skills200[i].Clear();
    }
}

// 0x140117270: stops a sound that is held and plays its end.
void MobSound::EndHold(int kind, int cue) {
    int next = -1;
    for (int i = 0; i < kSlots; ++i) {
        if (m_holds118[i].m_handle00 == nullptr) {
            continue;
        }
        if (m_holds118[i].m_kind08 == kind && m_holds118[i].m_cue0c == cue && IsHoldCue(m_holds118[i].m_cue0c)) {
            next = m_holds118[i].m_cue0c + 1;
        }
        if (next >= 0) {
            PlayInline(0, next, 0);
            m_holds118[i].Stop();
        }
    }
}

// 0x140117380
void MobSound::StopHolds() {
    for (int i = 0; i < kSlots; ++i) {
        m_holds118[i].Stop();
    }
}

// 0x1401173e0
void MobSound::StopFollowing(int kind, int cue) {
    for (int i = 0; i < kSlots; ++i) {
        if (m_following058[i].m_handle00 != nullptr && m_following058[i].m_kind08 == kind && m_following058[i].m_cue0c == cue) {
            m_following058[i].m_handle00->StopWithReleaseTime(kReleaseTime);
        }
    }
}

// 0x140117440
void MobSound::StopAllFollowing() {
    for (int i = 0; i < kSlots; ++i) {
        m_following058[i].Stop();
    }
}

// 0x140117480
void MobSound::StopAll08() {
    for (int i = 0; i < kSlots; ++i) {
        m_slots098[i].StopAndForget();
    }
}

// 0x1401174d0
void MobSound::Stop100(int kind, int cue) {
    for (int i = 0; i < kSlots; ++i) {
        if (m_slots180[i].m_kind08 == kind && m_slots180[i].m_cue0c == cue) {
            m_slots180[i].StopAndForget();
        }
    }
}

// 0x140117540
void MobSound::StopAll100() {
    for (int i = 0; i < kSlots; ++i) {
        m_slots180[i].StopAndForget();
    }
}

// 0x140117590
void MobSound::StopSkill(int kind, int cue, int slot) {
    for (int i = 0; i < kSlots; ++i) {
        if (m_skills200[i].m_kind08 == kind && m_skills200[i].m_cue0c == cue && m_skills200[i].m_skillSlot10 == slot) {
            m_skills200[i].StopAndForget();
        }
    }
}

// 0x140117610
void MobSound::StopAllSkills() {
    for (int i = 0; i < kSlots; ++i) {
        m_skills200[i].StopAndForget();
    }
}

// 0x140117660
void MobSound::StopSkillSlot(int slot) {
    for (int i = 0; i < kSlots; ++i) {
        if (m_skills200[i].m_skillSlot10 == slot) {
            m_skills200[i].StopAndForget();
        }
    }
}

// 0x1401176c0
void MobSound::StopAll800() {
    for (int i = 0; i < kSlots; ++i) {
        m_slots1c0[i].StopAndForget();
    }
}

// 0x140117710
void MobSound::StopAll40() {
    for (int i = 0; i < kSlots; ++i) {
        m_slots0d8[i].StopAndForget();
    }
}

// 0x140117760: moves the sounds that follow the fighter and lets go of those that ended.
void MobSound::Update() {
    for (int i = 0; i < kSlots; ++i) {
        MobSoundSlot& slot = m_following058[i];
        if (slot.m_handle00 == nullptr) {
            continue;
        }
        Mob* mob = m_mob000;
        if (mob != nullptr) {
            Eva::EmVector pos = mob->GetCenterPos();
            Eva::EmVector dir = mob->GetDir1cd0();
            Eva::EmCamera* camera = dat_14157f168->GetCamera();
            Eva::EmVector eye = Eva::EmMathConst::vZero;
            Eva::EmVector forward = Eva::EmMathConst::vZero;
            if (camera != nullptr) {
                eye = camera->GetPosition();
                forward = camera->GetInterest() - eye;
            }
            slot.m_handle00->SetSourceTransform(&pos, &dir);
            slot.m_handle00->SetListenerTransform(&eye, &forward);
            slot.m_handle00->UpdateDistanceControl(&pos, &eye, kRange);
        }
        if (slot.m_handle00->IsStopped()) {
            slot.Clear();
        }
    }
    for (int i = 0; i < kSlots; ++i) {
        if (m_slots098[i].m_handle00 != nullptr && m_slots098[i].m_cue0c < 0 && m_slots098[i].m_handle00->IsStopped()) {
            m_slots098[i].Clear();
        }
    }
    for (int i = 0; i < kSlots; ++i) {
        if (m_slots0d8[i].m_handle00 != nullptr && m_slots0d8[i].m_cue0c < 0 && m_slots0d8[i].m_handle00->IsStopped()) {
            m_slots0d8[i].Clear();
        }
    }
    for (int i = 0; i < kSlots; ++i) {
        if (m_holds118[i].m_handle00 != nullptr && (m_holds118[i].m_handle00->IsStopped() || m_holds118[i].m_stopped10 != 0)) {
            m_holds118[i].Clear();
        }
    }
    for (int i = 0; i < kSlots; ++i) {
        if (m_slots180[i].m_handle00 != nullptr && m_slots180[i].m_handle00->IsStopped()) {
            m_slots180[i].Clear();
        }
    }
    for (int i = 0; i < kSlots; ++i) {
        if (m_slots1c0[i].m_handle00 != nullptr && m_slots1c0[i].m_cue0c < 0 && m_slots1c0[i].m_handle00->IsStopped()) {
            m_slots1c0[i].Clear();
        }
    }
    for (int i = 0; i < kSlots; ++i) {
        if (m_skills200[i].m_handle00 != nullptr && m_skills200[i].m_handle00->IsStopped()) {
            m_skills200[i].Clear();
        }
    }
}

__forceinline int MobSound::GetSkillSlot() {
    int slot = m_skillSlot178;
    if (slot < 0) {
        slot = reinterpret_cast<MobAction*>(&m_mob000->GetSub11d0())->GetActiveSkillSlot();
    }
    return slot;
}

__forceinline bool MobSound::IsMute() {
    return m_mob000->GetStats().m_model0c == sub_140290000("TE1") && (m_mob000->GetStats().m_flags00 & 0x10) != 0 && m_mob000->GetFormKind() == 15;
}

// 0x140117a60: the bank of a kind of sound, -1 for none.
int MobSound::GetBank(int kind) {
    int bank = -1;
    switch (kind) {
    case KIND_BATTLE:
        bank = g_14157fa70->m_battleBank08;
        break;
    case KIND_FIGHTER:
        bank = m_bank008;
        break;
    case KIND_VOICE:
        if (m_mob000->GetStats().HasPartner()) {
            Mob* partner = m_mob000->GetStats().GetPartner();
            if (partner != nullptr) {
                bank = partner->m_sound9d8->m_voiceBank00c;
            }
        } else if (!(IsMute())) {
            bank = m_voiceBank00c;
        }
        break;
    case KIND_GROUND:
        bank = g_14157fa70->m_groundBank0c;
        break;
    case KIND_SYSTEM:
        bank = g_14157fa70->m_systemBank14;
        break;
    case KIND_BANK_140:
        bank = 0x140;
        break;
    case KIND_BANK_13F:
        bank = 0x13f;
        break;
    case KIND_BANK_1A2:
        bank = 0x1a2;
        break;
    case KIND_SKILL: {
        int player = m_mob000->GetValue6628();
        if (player >= 0) {
            int skill = m_mob000->GetValue662c();
            if (skill != -1 && m_mob000->m_index44 != player) {
                bank = m_playerBanks658[player][skill];
                break;
            }
        }
        int slot = GetSkillSlot();
        if (slot != -1 && static_cast<unsigned int>(slot) <= kSkills - 1) {
            bank = m_skillBanks010[slot];
        }
        break;
    }
    case KIND_SKILL_VOICE: {
        if (m_mob000->GetStats().HasPartner()) {
            break;
        }
        if (IsMute()) {
            break;
        }
        int player = m_mob000->GetValue6628();
        if (player >= 0) {
            int skill = m_mob000->GetValue662c();
            if (skill != -1 && m_mob000->m_index44 != player) {
                bank = m_playerVoiceBanks850[player][skill];
                break;
            }
        }
        int slot = GetSkillSlot();
        if (slot != -1 && static_cast<unsigned int>(slot) <= kSkills - 1) {
            bank = m_skillVoiceBanks034[slot];
        }
        break;
    }
    case KIND_ULTIMATE: {
        int slot = GetSkillSlot();
        if (slot == 4) {
            bank = 0x13c;
        } else if (slot == 5) {
            bank = 0x13d;
        }
        break;
    }
    }
    return bank;
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
