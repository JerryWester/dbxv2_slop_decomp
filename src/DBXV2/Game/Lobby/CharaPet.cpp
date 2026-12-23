#include "Game/Lobby/CharaPet.h"
#include "Game/Battle/MobVfxParam.h"
#include "Game/Lobby/CLobbySound.h"
#include "Game/Lobby/ILobbyChara.h"
#include "Game/Sound/Handle.h"

namespace XG {
namespace Game {
namespace Sound {
Handle* CreateHandle(int cue, int keep_playing);  // 0x140362760
}

namespace Lobby {

namespace {

// The last member of an effect request holds two pointers here.
inline void SetPointers(MobVfxParam& param, const void* first, const void* second) {
    const void** pointers = reinterpret_cast<const void**>(&param.m_value70);
    pointers[0] = first;
    pointers[1] = second;
}

}  // namespace

CharaPet::~CharaPet() {
    ReleasePart1(1);
    ReleasePart2(1);
    ReleasePart3(1);
    ReleasePart4(1);

    PetSoundMgr* mgr = g_pet_sound_mgr;
    if (m_idx28 != -1) {
        mgr->Stop(0, m_vec2d0[m_idx28]->id, true);
        m_idx28 = -1;
    }
    if (m_idx24 != -1) {
        mgr->Stop(0, m_vec2d0[m_idx24]->id, true);
    }
    m_idx24 = -1;

    if (m_owner10->m_unk39c == 0) {
        int arg = 0;
        CLobbyNetControl::GetInstance()->FuncE4E0(&arg);
    }

    m_vec288.clear();
    m_vec2a0.clear();
    m_vec2b8.clear();
    m_vec2d0.clear();

    Finalize();
}

void CharaPet::sub_14049ad40(Eva::EmVector& out) const { out = m_offset200; }

void CharaPet::sub_14049ad50(Eva::EmVector& out) const { out = m_angles210; }

void CharaPet::sub_14049ad60(Eva::EmVector& out) const { out = m_offset1f0; }

int CharaPet::IsRiding() {
    if (m_state30 == 0) {
        if (m_unk26c <= 0.0f) {
            return 0;
        }
    }
    return 1;
}

int CharaPet::IsEnding() { return m_state30 == 3; }

int CharaPet::IsReady() {
    const PetSlot* action = FindAction(10);
    if (action != nullptr && static_cast<int>(action->values[0]) > 0) {
        return 1;
    }
    return 0;
}

int CharaPet::sub_14049af40() {
    const PetSlot* action = FindAction(8);
    if (action != nullptr && action->values[1] >= 0.0f) {
        return 1;
    }
    return 0;
}

int CharaPet::sub_14049afb0() {
    const PetSlot* action = FindAction(8);
    if (action != nullptr && action->values[0] >= 0.0f) {
        return 1;
    }
    return 0;
}

void CharaPet::ReleasePart1(int arg) {
    if (m_effect260 < 0) {
        return;
    }
    m_vfx3c0.m_object = nullptr;
    if (arg) {
        MobVfxParam param;
        reinterpret_cast<const void**>(&param.m_value70)[0] = nullptr;
        param.m_effectId00 = m_effect260;
        param.m_owner08 = &m_vfx3c0;
        reinterpret_cast<const void**>(&param.m_value70)[1] = nullptr;
        g_mob_vfx_system->Stop(&param, 0, 7);
    } else {
        PlayPart1(m_effect260, 1);
    }
    m_effect260 = -1;
    m_unk264 = 0;
    m_unk268 = -1.0f;
    m_unk48 = m_owner10->vf34(1) && m_unk3c && m_unk40;
}

void CharaPet::ReleasePart4(int arg) {
    if (m_effect278 < 0) {
        return;
    }
    MobVfxParam param;
    param.m_effectId00 = m_effect278;
    if (HasPart4Owner()) {
        param.m_owner08 = &m_vfx470;
    } else {
        param.m_owner08 = nullptr;
    }
    if (arg) {
        g_mob_vfx_system->Stop(&param, 0, m_effectType280);
    } else {
        g_mob_vfx_system->Play(&param, 0, m_effectType280, 1, -1, -1);
    }
    m_effect278 = -1;
    m_effectType280 = 7;
}

void CharaPet::ReleasePart2(int arg) {
    if (m_effect244 < 0) {
        return;
    }
    if (arg) {
        MobVfxParam param;
        param.m_effectId00 = m_effect244;
        param.m_owner08 = &m_vfx330;
        Eva::EmVector zero;
        zero.x = 0.0f;
        zero.y = 0.0f;
        zero.z = 0.0f;
        zero.w = 0.0f;
        param.m_value70 = zero;
        g_mob_vfx_system->Stop(&param, 0, m_effectType2c);
    } else {
        PlayPart2(m_effect244, 1);
    }
    m_effect244 = -1;
    m_unk248 = -1;
    m_unk24c = -1;
    m_unk250 = 0;
    m_unk258 = nullptr;
    m_unk44 = m_owner10->vf34(1) && m_unk3c && m_unk40;
}

void CharaPet::ReleasePart3(int arg) {
    if (m_effect274 < 0) {
        return;
    }
    MobVfxParam param;
    param.m_effectId00 = m_effect274;
    param.m_owner08 = HasPart3Owner() ? &m_vfx3e0 : nullptr;
    if (arg) {
        g_mob_vfx_system->Stop(&param, 0, m_effectType27c);
    } else {
        g_mob_vfx_system->Play(&param, 0, m_effectType27c, 1, -1, -1);
    }
    m_effect274 = -1;
    m_effectType27c = 7;
}

int CharaPet::IsSettingSet(int kind) const {
    const PetSettingValues* setting = m_setting2e8;
    if (m_unk308 == 3) {
        if (kind == 3) {
            if (setting->m_unk18 > 0) {
                return 1;
            }
        } else if (setting->m_unk1c > 0) {
            return 1;
        }
    } else if (kind == 3) {
        if (setting->m_unk14 > 0) {
            return 1;
        }
    } else if (setting->m_unk10 > 0) {
        return 1;
    }
    return 0;
}

int CharaPet::GetPoseKind(int pose) const {
    const PetSlot* entry;
    if (m_index284 != -1 && pose < m_vec288.size()) {
        entry = m_vec288[pose];
    } else {
        entry = nullptr;
    }
    if (!(pose == 0 || pose == 1 || pose == 60 || pose == 61 || pose == 62 || pose == 63 || pose == 64 || pose == 65 || pose == 66 || pose == 67 || pose == 68 || pose == 69 || pose == 70 || pose == 71 || pose == 80 || pose == 81 || pose == 82 || pose == 83)) {
        if (entry != nullptr && entry->type >= 0) {
            if (pose >= 2 && pose <= 12) {
                return 2;
            }
            if (pose >= 100 && pose <= 255) {
                return 3;
            }
            return 0;
        }
    }
    return 1;
}

const PetSlot* CharaPet::GetPose(int pose) const {
    if (m_index284 != -1 && pose < m_vec288.size()) {
        return m_vec288[pose];
    }
    return nullptr;
}

int CharaPet::StopOldModel() {
    if (m_index1c != m_idx24) {
        if (m_index1c != -1) {
            return 0;
        }
        if (m_idx24 != -1) {
            g_pet_sound_mgr->Stop(0, m_vec2d0[m_idx24]->id, true);
            m_idx24 = -1;
        }
    }
    return 1;
}

int CharaPet::HasPart4Owner() const {
    const PetSlot* action = FindAction(9);
    if (action != nullptr && static_cast<int>(action->values[5]) != 0) {
        return 1;
    }
    return 0;
}

int CharaPet::HasPart3Owner() const {
    const PetSlot* action = FindAction(9);
    if (action != nullptr && static_cast<int>(action->values[4]) != 0) {
        return 1;
    }
    return 0;
}

inline void CharaPet::StopSound(int place) {
    if (place >= 0 && m_sounds[place].m_cue >= 0) {
        m_sounds[place].m_cue = -1;
        if (m_sounds[place].m_handle != nullptr) {
            m_sounds[place].m_handle->StopWithReleaseTime(500);
        }
    }
}

void CharaPet::PlaySecondSound(int cue) {
    if (m_owner10->m_unk39c != 0) {
        return;
    }
    if (m_sound11c >= 0) {
        StopSound(m_sound118);  // the first one, as in the game
        m_sound11c = -1;
    }
    m_sound11c = PlaySound(cue);
}

void CharaPet::PlayFirstSound(int cue) {
    if (m_owner10->m_unk39c != 0) {
        return;
    }
    if (m_sound118 >= 0) {
        StopSound(m_sound118);
        m_sound118 = -1;
    }
    m_sound118 = PlaySound(cue);
}

int CharaPet::PlaySound(int cue) {
    int place;
    if (cue < 0 || (place = FindFreeSound()) < 0) {
        return -1;
    }
    int bank = CLobbySound::GetInstance()->sub_1403d0e70();
    Sound::Handle* handle = Sound::CreateHandle(bank, 0);
    m_sounds[place].m_handle = handle;
    if (handle == nullptr) {
        return -1;
    }
    handle->PlayCue(cue, 0, 0, 0, 0);
    m_sounds[place].m_cue = cue;
    m_sounds[place].m_muted = 0;
    UpdateMute(&m_sounds[place]);
    return place;
}

void CharaPet::UpdateMute(PetSound* sound) {
    if (m_owner10->IsMuted() != sound->m_muted) {
        float volume = m_owner10->IsMuted() != 0 ? 0.0f : 1.0f;
        if (sound->m_handle != nullptr) {
            sound->m_handle->ApplyVolume(volume);
        }
        sound->m_muted = m_owner10->IsMuted();
    }
}

void CharaPet::PlayPart1(int effect, int flags) {
    if (effect < 0) {
        return;
    }
    MobVfxParam param;
    param.m_effectId00 = effect;
    reinterpret_cast<const void**>(&param.m_value70)[0] = nullptr;
    param.m_owner08 = &m_vfx3c0;
    reinterpret_cast<const void**>(&param.m_value70)[1] = nullptr;
    g_mob_vfx_system->Play(&param, 0, 7, flags, -1, -1);
}

void CharaPet::PlayPart2(int effect, int flags) {
    if (effect < 0) {
        return;
    }
    MobVfxSystem* vfx = g_mob_vfx_system;
    MobVfxParam param;
    param.m_effectId00 = effect;
    param.m_owner08 = &m_vfx330;
    SetPointers(param, this, &m_vfx330.m_links);
    const PetSlot* action = FindAction(10);
    m_vfx330.m_unk6c = action != nullptr && static_cast<int>(action->values[1]) > 0;
    vfx->Play(&param, 0, m_effectType2c, flags, -1, -1);
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
