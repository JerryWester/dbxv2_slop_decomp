#include "Game/Lobby/LobbyCharaUnk5f8.h"
#include <string.h>
#include "Game/Common/AuraFile.h"
#include "Game/Common/Chara.h"
#include "Game/Lobby/CLobbySound.h"
#include "Game/Lobby/CameraManager.h"
#include "Game/Lobby/ILobbyChara.h"
#include "Game/Sound/Handle.h"
#include "Game/Sound/System.h"
#include "Game/SystemResourceManager.h"

namespace XG {
namespace Game {
namespace Sound {
Handle* CreateHandle(int cue, int keep_playing);  // 0x140362760
}
namespace Lobby {

using Common::AuraChara;
using Common::AuraEffect;
using Common::AuraEntry;
using Common::AuraFile;

extern const int dat_14109dbb0[LobbyCharaUnk5f8::SOUND_KINDS];  // the cues of the sounds
extern const float dat_14109f1ec;  // 100.0, range of the ride sounds
AuraEffect g_14158b5d0;            // no effect

namespace {

const int SOUND_RELEASE_MS = 500;
const int AURA_COUNT = 0x48;

inline const AuraFile* GetFile() {
    return static_cast<const AuraFile*>(SystemResourceManager::GetInstancePtr()->GetFile1());
}

// The body of GetAura (0x140496450). The game calls it at 0x140495c4c, 0x140495eb4,
// 0x1404960e9, 0x14049613e and 0x14049617a, and has it expanded in sub_140495d00
// (call of GetAuraIndex at 0x140495e07), sub_140495f20 (0x1404961c2) and StopEffects
// (0x140496248). __forceinline: a plain inline function stays a call in sub_140495d00.
__forceinline const AuraEntry* FindAura(ILobbyChara* chara) {
    return GetFile()->GetEntry(LobbyCharaUnk5f8::GetAuraIndex(chara));
}

inline Eva::EmVector Load(const Eva::EmVector& v) {
    Eva::EmVector r;
    _mm_store_ps(&r.x, _mm_loadu_ps(&v.x));
    return r;
}

}  // namespace

LobbyCharaUnk5f8::LobbyCharaUnk5f8(ILobbyChara* chara)
    : m_chara(chara), m_state08(STATE_NONE), m_index0c(-1), m_is_charging10(0), m_is_charge_wanted14(0),
      m_is_shown18(1) {
    for (int i = 0; i < LOBBY_RIDE_SOUND_COUNT; i++) {
        m_sounds20[i].m_kind = -1;
        m_sounds20[i].m_handle = nullptr;
    }
}

LobbyCharaUnk5f8::~LobbyCharaUnk5f8() {
    for (int i = 0; i < LOBBY_RIDE_SOUND_COUNT; i++) {
        if (m_sounds20[i].m_handle != nullptr) {
            Menu::sub_140363bf0(m_sounds20[i].m_handle);
            m_sounds20[i].m_handle = nullptr;
        }
        m_sounds20[i].m_kind = -1;
    }
}

inline void LobbyCharaUnk5f8::StopSounds(int kind) {
    for (int i = 0; i < LOBBY_RIDE_SOUND_COUNT; i++) {
        if (m_sounds20[i].m_kind == kind) {
            m_sounds20[i].m_kind = -1;
            if (m_sounds20[i].m_handle != nullptr) {
                m_sounds20[i].m_handle->StopWithReleaseTime(SOUND_RELEASE_MS);
            }
        }
    }
}

void LobbyCharaUnk5f8::sub_140495c10() {
    if (m_chara->vf48() != 0) return;
    if (m_state08 != STATE_BOOST) return;
    StopEffects();
    const AuraEntry* aura = GetAura(m_chara);
    const AuraEffect* end = FindEffect(aura, "BoostEnd");
    const AuraEffect* start = FindEffect(aura, "HenshinStart");
    PlayMotion(end->m_id04, 0);
    m_state08 = STATE_NONE;
    if (m_index0c >= 0) {
        PlayMotion(start->m_id04, 0);
        m_state08 = STATE_TRANSFORMED;
    }
    PlaySound(1);
    StopSounds(0);
}

void LobbyCharaUnk5f8::sub_140495d00() {
    if (m_chara->m_unk5a8 == nullptr) return;
    int id = m_chara->m_unk5a8->vf30();
    int costume = m_chara->m_unk5a8->vf29();
    const AuraChara* row = Common::sub_14085c550(GetFile(), id, costume);
    if (row == nullptr || (row->m_flags0c & 1) == 0) return;
    if (m_state08 != STATE_TRANSFORMED || m_index0c >= 0) {
        StopEffects();
        if (m_index0c >= 0) {
            const AuraFile* file = GetFile();
            const AuraEntry* auras = file != nullptr ? file->GetEntries() : nullptr;
            if (auras != nullptr) {
                PlayMotion(FindEffect(&auras[m_index0c], "HenshinStart")->m_id04, 1);
            }
        }
        PlayMotion(FindEffect(FindAura(m_chara), "HenshinStart")->m_id04, 0);
        m_state08 = STATE_TRANSFORMED;
    }
    m_index0c = GetAuraIndex(m_chara);
}

void LobbyCharaUnk5f8::sub_140495e80() {
    if (m_chara->vf48() != 0) return;
    if (m_state08 == STATE_BOOST) return;
    StopEffects();
    const AuraEntry* aura = GetAura(m_chara);
    const AuraEffect* start = FindEffect(aura, "BoostStart");
    const AuraEffect* loop = FindEffect(aura, "BoostLoop");
    PlayMotion(start->m_id04, 0);
    PlayMotion(loop->m_id04, 0);
    m_state08 = STATE_BOOST;
    PlaySound(0);
}

inline void LobbyCharaUnk5f8::UpdateMute(LobbyRideSound* sound) {
    if (m_chara->IsMuted() != sound->m_muted) {
        float volume = m_chara->IsMuted() != 0 ? 0.0f : 1.0f;
        if (sound->m_handle != nullptr) {
            sound->m_handle->ApplyVolume(volume);
        }
        sound->m_muted = m_chara->IsMuted();
    }
}

void LobbyCharaUnk5f8::sub_140495f20() {
    for (int i = 0; i < static_cast<int>(LOBBY_RIDE_SOUND_COUNT); i++) {
        LobbyRideSound& sound = m_sounds20[i];
        if (sound.m_handle != nullptr) {
            if (sound.m_handle->IsStopped() != 0) {
                Menu::sub_140363bf0(sound.m_handle);
                sound.m_handle = nullptr;
                sound.m_kind = -1;
            } else {
                Eva::EmVector position = m_chara->sub_140487df0();
                Eva::EmVector forward;
                forward = Load(m_chara->m_forward930);
                Eva::EmCamera* camera = CameraManager::GetInstance()->GetCamera();
                Eva::EmVector listener;
                Eva::EmVector direction;
                if (camera != nullptr) {
                    listener = Load(camera->GetPosition());
                    direction.v = _mm_sub_ps(camera->GetInterest().v, listener.v);
                }
                sound.m_handle->SetSourceTransform(&position, &forward);
                sound.m_handle->SetListenerTransform(&listener, &direction);
                sound.m_handle->UpdateDistanceControl(&position, &listener, dat_14109f1ec);
            }
        }
        UpdateMute(&sound);
    }

    int is_shown = m_chara->vf34(1);
    if (is_shown == 0) {
        if (m_is_shown18 != 0) StopEffects();
    } else if (m_is_shown18 == 0) {
        if (m_state08 == STATE_BOOST) {
            const AuraEntry* aura = GetAura(m_chara);
            const AuraEffect* start = FindEffect(aura, "BoostStart");
            const AuraEffect* loop = FindEffect(aura, "BoostLoop");
            PlayMotion(start->m_id04, 0);
            PlayMotion(loop->m_id04, 0);
        } else if (m_state08 == STATE_TRANSFORMED && m_index0c >= 0) {
            StopEffects();
            const AuraEntry* aura = GetAura(m_chara);
            PlayMotion(FindEffect(aura, "HenshinStart")->m_id04, 0);
        }
    }
    m_is_shown18 = is_shown;
    if (m_is_charging10 != 0 && m_chara->m_state_id720 == 1) {
        m_is_charging10 = 0;
        m_is_charge_wanted14 = 0;
        const AuraEntry* aura = GetAura(m_chara);
        PlayMotion(FindEffect(aura, "KiaiCharge")->m_id04, 1);
    }
    if (m_is_charge_wanted14 != 0) {
        m_is_charging10 = 1;
        m_is_charge_wanted14 = 0;
        PlayMotion(FindEffect(FindAura(m_chara), "KiaiCharge")->m_id04, 0);
    }
}

void LobbyCharaUnk5f8::StopEffects() {
    const AuraEntry* aura = FindAura(m_chara);
    if (m_state08 == STATE_BOOST) {
        const AuraEffect* start = FindEffect(aura, "BoostStart");
        const AuraEffect* loop = FindEffect(aura, "BoostLoop");
        PlayMotion(start->m_id04, 1);
        PlayMotion(loop->m_id04, 1);
    } else if (m_state08 == STATE_TRANSFORMED) {
        const AuraEffect* start = FindEffect(aura, "HenshinStart");
        const AuraEffect* charge = FindEffect(aura, "KiaiCharge");
        PlayMotion(start->m_id04, 1);
        PlayMotion(charge->m_id04, 1);
        if (m_is_charging10 != 0) m_is_charge_wanted14 = 1;
    }
}

const AuraEffect* LobbyCharaUnk5f8::FindEffect(const AuraEntry* aura, const char* type) {
    const AuraFile* file = GetFile();
    for (int i = 0; i < file->m_num_types10; i++) {
        unsigned int offset = GetFile()->GetTypeNames()[i];
        const char* name = offset != 0 ? reinterpret_cast<const char*>(file) + offset : "";
        if (name != nullptr && strcmp(name, type) == 0) {
            const AuraEffect* effects = aura->GetEffects(file);
            if (effects != nullptr) return &effects[i];
            break;
        }
    }
    const AuraEffect* effects = aura->GetEffects(file);
    if (effects != nullptr) return effects;
    g_14158b5d0.m_type00 = 0;
    g_14158b5d0.m_id04 = 0;
    return &g_14158b5d0;
}

const AuraEntry* LobbyCharaUnk5f8::GetAura(ILobbyChara* chara) {
    return FindAura(chara);
}

int LobbyCharaUnk5f8::GetAuraIndex(ILobbyChara* chara) {
    Common::IChara* model = chara->m_unk5a8;
    if (model == nullptr) return -1;
    const AuraFile* file = GetFile();
    const AuraChara* row = Common::sub_14085c550(file, model->vf30(), model->vf29());
    int index = -1;
    if (row != nullptr) {
        int aura = row->m_aura08;
        if (aura >= AURA_COUNT) aura = -1;
        index = aura;
    }
    return index;
}

// The first sound that is free, -1: none.
inline int LobbyCharaUnk5f8::FindFreeSound() const {
    for (int i = 0; i < LOBBY_RIDE_SOUND_COUNT; i++) {
        if (m_sounds20[i].m_handle == nullptr) return i;
    }
    return -1;
}

void LobbyCharaUnk5f8::PlaySound(int kind) {
    if (static_cast<unsigned int>(kind) > SOUND_KINDS - 1) return;
    int slot = FindFreeSound();
    if (slot < 0) return;
    int bank = CLobbySound::GetInstance()->GetBankE4();
    m_sounds20[slot].m_handle = Sound::CreateHandle(bank, 0);
    if (m_sounds20[slot].m_handle != nullptr) {
        m_sounds20[slot].m_handle->PlayCue(dat_14109dbb0[kind], 0, 0, 0, 0);
        m_sounds20[slot].m_kind = kind;
        m_sounds20[slot].m_muted = 0;
        UpdateMute(&m_sounds20[slot]);
    }
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
