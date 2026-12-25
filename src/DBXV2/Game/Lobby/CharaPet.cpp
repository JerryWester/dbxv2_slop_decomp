#include "Game/Lobby/CharaPet.h"
#include <math.h>
#include "Eva/EmCamera.h"
#include "Game/Battle/BattleUtil.h"
#include "Game/Battle/MobVfxParam.h"
#include "Game/Common/Chara.h"
#include "Game/Lobby/CRandom.h"
#include "Game/Lobby/CameraManager.h"
#include "Game/Lobby/CLobbySound.h"
#include "Game/Lobby/ILobbyChara.h"
#include "Game/Sound/Handle.h"
#include "Game/Vfx/Effect.h"

namespace XG {
namespace Game {
namespace Menu {
void sub_140363bf0(void* handle);
}
namespace Sound {
Handle* CreateHandle(int cue, int keep_playing);  // 0x140362760
}

namespace Lobby {

void sub_140077b90(Eva::EmMatrix* out, const Eva::EmMatrix* matrix, float s, float c);  // 0x140077b90 turns about y
extern const char* const dat_1414b9268[];  // b_C_Pelvis, b_C_Base, b_C_Chest

namespace {

enum PetPose {
    POSE_IDLE = 0x100,
    POSE_MOVE_IDLE = 0x105,
    POSE_AFTER_DASH = 0x10a,
    POSE_MAX = 0xff
};

const float PI2 = 6.2831855f;
const float EPSILON = 1.1920929e-07f;

inline float Abs(float value) {
    *reinterpret_cast<unsigned int*>(&value) &= 0x7fffffff;
    return value;
}

inline float LengthSquared(const Eva::EmVector& v) {
    const float x = v.x;
    const float y = v.y;
    const float z = v.z;
    return y * y + x * x + z * z;
}

inline Eva::EmVector Sub(const Eva::EmVector& a, const Eva::EmVector& b) {
    Eva::EmVector r;
    r.v = _mm_sub_ps(_mm_loadu_ps(&a.x), b.v);
    return r;
}

inline void SetIdentity(Eva::EmMatrix* m) {
    const Eva::EmMatrix& identity = Eva::EmMathConst::mIdentity;
    m->Row(0) = identity.Row(0);
    m->Row(1) = identity.Row(1);
    m->Row(2) = identity.Row(2);
    m->Row(3) = identity.Row(3);
}

inline float Min(float a, float b) { return a < b ? a : b; }
inline void LimitBelow(float& value, float min) {
    if (value < min) {
        value = min;
    }
}
inline float Max(float a, float b) { return a > b ? a : b; }

// The angle as the 16-bit binary angle it is stored as.
inline float QuantizeAngle(float angle) {
    float scaled = angle * 10430.378f;
    float rounded = static_cast<float>(static_cast<int>(scaled >= 0.0f ? scaled + 0.5f : scaled - 0.49999994f));
    return static_cast<float>(static_cast<unsigned short>(static_cast<int>(rounded))) * 9.58738019e-05f;
}

// The angle within a full turn.
inline float WrapAngle(float angle) {
    const float turns = angle * 0.15915494f;
    return angle - static_cast<float>(static_cast<int>(turns >= 0.0f ? turns : turns - 0.9999999f)) * PI2;
}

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

void CharaPet::sub_14049ad70(Eva::EmVector& out) const {
    if (m_action_type38 != 7) {
        out = Eva::EmMathConst::vZero;
        return;
    }
    const PetSlot* action = m_action2f8;
    Eva::EmVector place = m_owner10->m_position7f0;
    place.y -= m_owner10->m_unk890.y;
    Eva::EmVector way;
    way.v = _mm_sub_ps(place.v, CameraManager::GetInstance()->GetCamera()->GetPosition().v);
    Eva::EmVector level;
    level.x = way.x;
    level.z = way.z;
    level.w = way.w;
    level.y = 0.0f;
    const float length = sqrtf(LengthSquared(level));
    if (length != 0.0f) {
        level.v = _mm_mul_ps(level.v, _mm_set1_ps(1.0f / length));
    }
    _mm_storeu_ps(&out.x, _mm_mul_ps(_mm_set1_ps(action->values[0]), level.v));
}

void CharaPet::SetVisible(int visible, int refresh) {
    m_unk3c = visible;
    m_refresh4c = refresh;
}

void CharaPet::HideNear(const Eva::EmVector& position, float radius) {
    if (!IsActive() || m_owner10->m_unk5a8 == nullptr) {
        return;
    }
    Vfx::Effect* effect = g_mob_vfx_system->FindEffect(&m_vfx330, -1);
    if (effect != nullptr) {
        const Eva::EmMatrix* matrix = effect->vf22();
        Eva::EmVector place;
        place.x = matrix->m[3][0];
        place.y = matrix->m[3][1];
        place.z = matrix->m[3][2];
        Eva::EmVector way = position;
        way.v = _mm_sub_ps(way.v, place.v);
        radius += 0.55f;
        m_unk40 = !(radius * radius >= LengthSquared(way));
        UpdateVisible();
    }
}

int CharaPet::IsRiding() { return IsActive(); }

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
    m_timer264 = 0.0f;
    m_delay268 = -1.0f;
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
    m_at_end250 = 0;
    m_finished258 = 0;
    m_has_end25c = 0;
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
    const PetSlot* setting = m_setting2e8;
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

void CharaPet::PlayModelEffect(int pose) {
    const PetSlot* row = GetPoseOrFirst(pose);
    if (row->m_model_effect30 >= 0 && (row->m_keep_model_effect38 == 0 || m_effect260 != row->m_model_effect30)) {
        ReleasePart1(0);
        if (m_vfx3c0.FindModel()) {
            PlayPart1(row->m_model_effect30, 0);
            m_effect260 = row->m_model_effect30;
        }
    }
}

void CharaPet::StartModelEffect(int pose) {
    const PetSlot* row = GetPoseOrFirst(pose);
    m_timer264 = 0.0f;
    m_delay268 = row->m_delay34;
    m_delayed318 = 0;
    if (row->m_model_effect30 >= 0) {
        if (m_delay268 > 0.0f) {
            m_delayed318 = 1;
        } else {
            PlayModelEffect(pose);
            m_unk48 = 1;
            UpdateModelEffectVisible();
        }
    }
}

void CharaPet::MoveOffset(float dt, const Eva::EmVector& target, float speed) {
    Eva::EmVector way;
    way.v = _mm_sub_ps(_mm_loadu_ps(&target.x), _mm_loadu_ps(&m_offset200.x));
    const float length = sqrtf(LengthSquared(way));
    if (length < EPSILON) {
        m_offset200 = target;
        return;
    }
    if (length != 0.0f) {
        way.v = _mm_mul_ps(way.v, _mm_set1_ps(1.0f / length));
    }
    const float step = Min((speed + m_params320->m_max_speed10) * dt, length);
    _mm_storeu_ps(&m_offset200.x, _mm_add_ps(_mm_loadu_ps(&m_offset200.x), _mm_mul_ps(_mm_set1_ps(step), way.v)));
}

void CharaPet::TurnTo(float dt, float angle, float speed) {
    m_angles210.y = QuantizeAngle(m_angles210.y);
    angle = QuantizeAngle(angle);
    if (Abs(angle - m_angles210.y) >= EPSILON) {
        float way = Battle::BattleUtil::NearestAngle(m_angles210.y, angle);
        way -= m_angles210.y;
        float step = Min(dt * m_params320->m_turn_rate20, 1.0f) * way;
        if (step >= 0.0f) {
            step = Min(step + speed, way);
        } else {
            step = Max(step - speed, way);
        }
        m_angles210.y += step;
        if (Abs(angle - m_angles210.y) < 0.01f) {
            m_angles210.y = angle;
        }
    }
}

void CharaPet::SetAction(int index) {
    Vfx::Effect* effect = g_mob_vfx_system->FindEffect(&m_vfx330, -1);
    if (effect != nullptr) {
        effect->m_flags &= ~0x400000;
    }
    const PetSlot* action = GetAction(index);
    if (action->type < 0) {
        return;
    }
    m_action2f8 = action;
    m_action_type38 = action->type;
    switch (m_action_type38) {
    case 1:
        m_fn160 = std::bind(&CharaPet::MoveSpin, this, std::placeholders::_1);
        m_angles1c0.Set(0.0f, m_angles210.y, 0.0f, 0.0f);
        m_timer1a4 = 0.0f;
        m_turn_speed1a8 = 0.0f;
        m_phase1b4 = 0;
        m_finished258 = 0;
        m_has_end25c = 0;
        if (m_action2f8->values[4] < 0.0f) {
            m_has_end25c = 1;
        }
        break;
    case 2:
        m_fn160 = std::bind(&CharaPet::sub_14049ea20, this, std::placeholders::_1);
        m_angles1c0.Set(0.0f, m_angles210.y, 0.0f, 0.0f);
        m_timer1a4 = 0.0f;
        m_turn_speed1a8 = 0.0f;
        m_phase1b4 = 0;
        m_finished258 = 0;
        m_has_end25c = 0;
        if (effect != nullptr) {
            effect->m_flags |= 0x400000;
        }
        if (m_action2f8->values[4] < 0.0f) {
            m_has_end25c = 1;
        }
        break;
    case 3: {
        m_fn160 = std::bind(&CharaPet::MoveCircle, this, std::placeholders::_1);
        m_angles1c0.Set(0.0f, m_angles210.y, 0.0f, 0.0f);
        m_timer1a4 = 0.0f;
        m_turn_speed1a8 = 0.0f;
        m_phase1b4 = 0;
        m_finished258 = 0;
        m_has_end25c = 1;
        const Eva::EmVector offset = m_offset1f0 + m_offset200;
        m_radius1b0 = sqrtf(offset.x * offset.x + offset.z * offset.z);
        m_angles1c0.y = atan2f(-offset.x, -offset.z);
        break;
    }
    case 5: {
        m_fn160 = std::bind(&CharaPet::MoveCircleInTime, this, std::placeholders::_1);
        m_angles1c0.Set(0.0f, m_angles210.y, 0.0f, 0.0f);
        m_timer1a4 = 0.0f;
        m_turn_speed1a8 = 0.0f;
        m_max_turn_speed1ac = 0.0f;
        m_phase1b4 = 0;
        m_finished258 = 0;
        m_has_end25c = 1;
        const Eva::EmVector offset = m_offset1f0 + m_offset200;
        m_radius1b0 = sqrtf(offset.x * offset.x + offset.z * offset.z);
        m_angles1c0.y = atan2f(-offset.x, -offset.z);
        const float* values = m_action2f8->values;
        m_max_turn_speed1ac = values[2] * PI2 * 2.0f / (values[3] * 2.0f - values[0] - values[1]);
        break;
    }
    case 6:
        m_fn160 = std::bind(&CharaPet::MoveNone, this, std::placeholders::_1);
        m_timer1a4 = 0.0f;
        m_turn_speed1a8 = 0.0f;
        m_max_turn_speed1ac = 0.0f;
        m_radius1b0 = 0.0f;
        m_phase1b4 = 0;
        m_finished258 = 0;
        m_has_end25c = 0;
        m_angles1c0 = Eva::EmMathConst::vZero;
        break;
    case 7:
        m_fn160 = std::bind(&CharaPet::MoveNone, this, std::placeholders::_1);
        m_timer1a4 = 0.0f;
        m_turn_speed1a8 = 0.0f;
        m_max_turn_speed1ac = 0.0f;
        m_radius1b0 = 0.0f;
        m_phase1b4 = 0;
        m_finished258 = 0;
        m_has_end25c = 0;
        m_angles1c0 = Eva::EmMathConst::vZero;
        m_offset200 = Eva::EmMathConst::vZero;
        break;
    default:  // 4, 8 and 9
        m_timer1a4 = 0.0f;
        m_finished258 = 0;
        m_has_end25c = 0;
        m_fn160 = std::bind(&CharaPet::MoveFloat, this, std::placeholders::_1);
        break;
    }
}

void CharaPet::PlayLeaveEffect() {
    if (m_owner10 == nullptr || m_owner10->m_unk5a8 == nullptr) {
        return;
    }
    float height = 0.0f;
    int effect = GetLeaveEffect();
    if (effect == m_skipped_effect0c) {
        return;
    }
    const char* name = dat_1414b9268[GetLeaveNode()];
    int node = m_vfx330.vf00(const_cast<char*>(name));
    int type;
    if (effect >= 0) {
        type = m_effectType2c;
    } else {
        height = 0.2f;
        type = 7;
        effect = 0;
    }
    Eva::EmMatrix matrix;
    m_vfx330.vf02(&matrix, node);
    ReleasePart4(0);
    MobVfxParam param;
    param.m_effectId00 = effect;
    param.m_owner08 = HasPart4Owner() ? &m_vfx470 : nullptr;
    param.m_pos10.x = matrix.m[3][0];
    param.m_pos10.y = matrix.m[3][1] + height;
    param.m_pos10.z = matrix.m[3][2];
    g_mob_vfx_system->Play(&param, 0, type, 0, -1, -1);
    m_effectType280 = type;
    m_effect278 = effect;
}

void CharaPet::UpdateBodyScale() {
    if (m_owner10 == nullptr) {
        return;
    }
    Common::IChara* model = m_owner10->m_unk5a8;
    if (model == nullptr) {
        return;
    }
    const int pelvis = model->vf64("b_C_Pelvis");
    const int chest = model->vf64("b_C_Chest");
    const int head = model->vf64("b_C_Head");
    const int right = model->vf64("b_R_Shoulder");
    const int left = model->vf64("b_L_Shoulder");
    Eva::EmVector pelvis_pos;
    model->vf67(pelvis_pos, pelvis);
    Eva::EmVector chest_pos;
    model->vf67(chest_pos, chest);
    Eva::EmVector head_pos;
    model->vf67(head_pos, head);
    Eva::EmVector right_pos;
    model->vf67(right_pos, right);
    Eva::EmVector left_pos;
    model->vf67(left_pos, left);
    right_pos.y = 0.0f;
    left_pos.y = 0.0f;
    Eva::EmVector way;
    way.x = right_pos.x;
    way.y = right_pos.y;
    way.z = right_pos.z;
    way.w = right_pos.w;
    way.v = _mm_sub_ps(way.v, left_pos.v);
    m_body_scale500.x = sqrtf(LengthSquared(way)) * 80.175972f;
    LimitBelow(m_body_scale500.x, 1.0f);
    int kind = 0;
    if (m_params320 != nullptr) {
        kind = static_cast<int>(m_params320->m_scale_kind3c);
    }
    float scale;
    switch (kind) {
    case 1:
        scale = 1.0f;
        break;
    case 2:
        scale = Abs(chest_pos.y) * 0.6779661f;
        break;
    default:
        scale = Abs(head_pos.y - pelvis_pos.y) * 1.6232263f;
        break;
    }
    m_body_scale500.y = scale;
    m_body_scale500.z = m_body_scale500.x;
    m_scale520 = m_table_scale510 * m_body_scale500;
}

void CharaPet::UpdateScale() {
    Eva::EmVector scale = Eva::EmMathConst::vOne;
    // GUESS: the values of the body, 16 bits each.
    const short* body = reinterpret_cast<const short*>(reinterpret_cast<const char*>(m_owner10->GetData()) + 0x28);
    for (int i = 0; i < m_vec2b8.size(); ++i) {
        const PetSlot* row = m_vec2b8[i];
        if (body[static_cast<int>(row->values[0])] == static_cast<int>(row->values[1])) {
            if (scale.x <= row->values[2]) {
                scale.x = row->values[2];
            }
            if (scale.y <= row->values[3]) {
                scale.y = row->values[3];
            }
            if (scale.z <= row->values[4]) {
                scale.z = row->values[4];
            }
        }
    }
    m_table_scale510 = scale;
    scale.v = _mm_mul_ps(scale.v, m_body_scale500.v);
    m_scale520 = scale;
}

void CharaPet::AddOffset(Eva::EmVector& position) const {
    Eva::EmMatrix matrix;
    SetIdentity(&matrix);
    matrix.m[3][0] = m_scale520.x * m_params320->m_offset00[0];
    matrix.m[3][1] = m_scale520.y * m_params320->m_offset00[1];
    matrix.m[3][2] = m_scale520.z * m_params320->m_offset00[2];
    const float angle = m_owner10->m_yaw910;
    sub_140077b90(&matrix, &matrix, sinf(angle), cosf(angle));
    position.x += matrix.m[3][0];
    position.y += matrix.m[3][1];
    position.z += matrix.m[3][2];
}

void CharaPet::PlayPose(int pose) {
    const PetSlot* row = GetPoseOrFirst(pose);
    if (row == nullptr) {
        return;
    }
    if (row->m_keep_effect24 != 0 && row->type == m_effect244) {
        if (row->m_keep_model_effect38 == 0 || m_effect260 != row->m_model_effect30 || row->m_model_effect30 < 0) {
            ReleasePart1(0);
        }
    } else {
        ReleasePart1(0);
        ReleasePart2(0);
        PlayPart2(row->type, 0);
        m_effect244 = row->type;
        m_unk44 = 1;
        UpdateVisible();
        m_unk248 = 0;
        m_unk24c = g_mob_vfx_system
                       ->GetFrame12(reinterpret_cast<const std::vector<Vfx::CreatedEffectRef>&>(m_vfx330.m_links), &m_vfx330)
                       .value;
        m_at_end250 = 0;
        m_loops254 = 0;
        m_finished258 = 0;
        m_has_end25c = 0;
    }
    m_ending314 = 0;
    m_setting2e8 = row;
    m_played_pose2f0 = pose;
    if (m_effect260 >= 0) {
        m_vfx3c0.FindModel();
    }
}

void CharaPet::PlayEndEffect() {
    if (m_setting2e8 != nullptr && m_setting2e8->m_end_effect0c >= 0) {
        ReleasePart1(0);
        ReleasePart2(0);
        PlayPart2(m_setting2e8->m_end_effect0c, 0);
        m_effect244 = m_setting2e8->m_end_effect0c;
        m_unk44 = 1;
        UpdateVisible();
        m_unk248 = 0;
        m_unk24c = g_mob_vfx_system
                       ->GetFrame12(reinterpret_cast<const std::vector<Vfx::CreatedEffectRef>&>(m_vfx330.m_links), &m_vfx330)
                       .value;
        m_at_end250 = 0;
        m_loops254 = 0;
        m_finished258 = 0;
        m_has_end25c = 0;
        m_ending314 = 1;
    }
}

inline int CharaPet::IsShown() const { return m_owner10->vf34(1) && m_unk3c && m_unk40; }

void CharaPet::UpdateVisible() {
    const int shown = IsShown();
    Vfx::Manager* vfx = g_mob_vfx_system;
    if (shown != m_unk44 && IsActive()) {
        if (shown) {
            vfx->ClearFlag4(&m_vfx330);
            if (m_refresh4c != 0) {
                PlayAppearEffect();
                m_refresh4c = 0;
            }
        } else {
            vfx->SetFlag4(&m_vfx330);
            if (m_refresh4c != 0) {
                PlayLeaveEffect();
                m_refresh4c = 0;
            }
        }
    }
    m_unk44 = shown;
}

void CharaPet::UpdateModelEffectVisible() {
    const int shown = IsShown();
    Vfx::Manager* vfx = g_mob_vfx_system;
    if (shown != m_unk48 && IsActive()) {
        if (shown) {
            vfx->ClearFlag4(&m_vfx3c0);
        } else {
            vfx->SetFlag4(&m_vfx3c0);
        }
    }
    m_unk48 = shown;
}

void CharaPet::RequestEnd(int arg) {
    m_end_arg34 = arg;
    if (m_state30 == 3) {
        return;
    }
    m_idx28 = m_idx24;
    m_idx24 = m_index1c;
    m_state30 = 3;
    if (m_idx24 != -1) {
        g_mob_vfx_system->Request(0, m_vec2d0[m_idx24]->id, 0, 1, 1);
        m_fn120 = std::bind(&CharaPet::sub_14049e690, this, std::placeholders::_1);
    }
}

void CharaPet::PlayAppearEffect() {
    if (m_owner10 == nullptr || m_owner10->m_unk5a8 == nullptr) {
        return;
    }
    sub_14049d210(m_index1c);
    UpdateBodyScale();
    UpdateScale();
    float height = 0.0f;
    int effect = GetAppearEffect();
    if (effect == m_skipped_effect0c) {
        return;
    }
    const char* name = dat_1414b9268[GetAppearNode()];
    int node = m_vfx330.vf00(const_cast<char*>(name));
    int type;
    if (effect >= 0) {
        type = m_effectType2c;
    } else {
        height = 0.2f;
        type = 7;
        effect = 0;
    }
    Eva::EmVector place;
    m_owner10->m_unk5a8->vf67(place, node);
    ReleasePart3(0);
    MobVfxSystem* vfx = g_mob_vfx_system;
    MobVfxParam param;
    param.m_effectId00 = effect;
    if (HasPart3Owner()) {
        param.m_owner08 = &m_vfx3e0;
        m_offset1f0 = Eva::EmMathConst::vZero;
        m_offset200 = Eva::EmMathConst::vZero;
    } else {
        param.m_owner08 = nullptr;
    }
    AddOffset(param.m_pos10);
    param.m_pos10.v = _mm_add_ps(param.m_pos10.v, place.v);
    param.m_pos10.y += height;
    vfx->Play(&param, 0, type, 0, -1, -1);
    m_effectType27c = type;
    m_effect274 = effect;
}

void CharaPet::Finalize() {
    for (int i = 0; i < sizeof(m_sounds) / sizeof(m_sounds[0]); ++i) {
        PetSound& sound = m_sounds[i];
        if (sound.m_handle != nullptr) {
            Menu::sub_140363bf0(sound.m_handle);
            sound.m_handle = nullptr;
        }
        sound.m_cue = -1;
    }
    m_sound118 = -1;
    m_sound11c = -1;
}

void CharaPet::UpdatePose(float dt) {
    if (m_unk24c >= 0) {
        const int was_at_end = m_at_end250;
        m_at_end250 = 0;
        const Vfx::EffectSfix32 frame = g_mob_vfx_system->GetFrame11(
            reinterpret_cast<const std::vector<Vfx::CreatedEffectRef>&>(m_vfx330.m_links), &m_vfx330);
        if (frame.value >= m_unk248) {
            if (frame.value >= m_unk24c - 0x10000) {
                m_at_end250 = 1;
                if (was_at_end == 0) {
                    ++m_loops254;
                }
            }
        } else if (was_at_end == 0) {
            m_at_end250 = 1;
            ++m_loops254;
        }
        m_unk248 = frame.value;
    }
    if (m_delayed318 != 0) {
        m_timer264 += dt;
        if (m_timer264 >= m_delay268) {
            m_delayed318 = 0;
            PlayModelEffect(m_pose300);
            m_unk48 = 1;
            UpdateModelEffectVisible();
        }
    }
    if (m_change30c != 0) {
        if (m_at_end250 != 0) {
            const int pose = m_next_pose304;
            m_pose300 = pose;
            m_unk308 = GetPoseKind(pose);
            m_next_pose304 = -1;
            m_change30c = 0;
            PlayPose(pose);
            StartModelEffect(m_pose300);
            PlayFirstSound(m_setting2e8->m_cue2c);
        }
        return;
    }
    if (m_end310 != 0) {
        if (m_at_end250 != 0) {
            PlayEndEffect();
            m_end310 = 0;
        }
        return;
    }
    int pose;
    if (m_owner10 == nullptr) {
        pose = -1;
    } else {
        const int id = m_owner10->m_action630.m_id;
        pose = 0;
        if (id <= POSE_MAX) {
            pose = id;
        }
    }
    if (m_ending314 != 0) {
        if (m_at_end250 != 0) {
            const int action = m_setting2e8->m_action28;
            PlayPose(pose);
            StartModelEffect(pose);
            PlayFirstSound(m_setting2e8->m_cue2c);
            if (m_setting2e8->m_action28 != action) {
                SetAction(m_setting2e8->m_action28);
            }
        }
        return;
    }
    const int kind = GetPoseKind(pose);
    const PetFollowParams* params = m_params320;
    if (params->m_dash_pose34 > 0.0f && m_unk308 == 2 && kind == 1 && m_dashed1d0 != 0 && m_played_pose2f0 != POSE_AFTER_DASH) {
        m_pose300 = pose;
        const int next = POSE_AFTER_DASH;
        const int action = m_setting2e8->m_action28;
        PlayPose(next);
        StartModelEffect(next);
        PlayFirstSound(m_setting2e8->m_cue2c);
        if (m_setting2e8->m_action28 != action) {
            SetAction(m_setting2e8->m_action28);
        }
        m_dashed1d0 = 0;
        m_after_dash1d4 = 0.0f;
        return;
    }
    if (m_played_pose2f0 == POSE_AFTER_DASH) {
        if (IsSettingSet(kind) || IsMoveFinished()) {
            const int action = m_setting2e8->m_action28;
            m_pose300 = pose;
            m_unk308 = kind;
            PlayPose(pose);
            StartModelEffect(pose);
            PlayFirstSound(m_setting2e8->m_cue2c);
            if (m_setting2e8->m_action28 != action) {
                SetAction(m_setting2e8->m_action28);
            }
        }
        return;
    }
    if (params->m_dash_pose34 > 0.0f && kind == 2) {
        if (m_pose300 == 6 || m_pose300 == 12) {
            m_dashed1d0 = 1;
            m_after_dash1d4 = 0.0f;
        } else if (m_pose300 == 2) {
            if (m_after_dash1d4 > 0.13333334f) {
                m_dashed1d0 = 0;
            }
            m_after_dash1d4 += dt;
        }
    } else if (kind != 2) {
        m_dashed1d0 = 0;
        m_after_dash1d4 = 0.0f;
    }
    const float change = params->m_pose_change38;
    if (change == 1.0f || change == 2.0f) {
        if (m_pose300 != pose) {
            const PetSlot* row = GetPose(pose);
            if (row == nullptr || (change == 1.0f && row->type < 0)) {
                if (m_index284 != -1 && 0 < m_vec288.size()) {
                    row = m_vec288[0];
                } else {
                    row = nullptr;
                }
            }
            if (row->m_keep_effect24 != 0 && m_effect244 == row->type) {
                const int action = m_setting2e8->m_action28;
                m_setting2e8 = row;
                m_pose300 = pose;
                m_unk308 = kind;
                PlayFirstSound(m_setting2e8->m_cue2c);
                if (m_setting2e8->m_action28 != action) {
                    SetAction(m_setting2e8->m_action28);
                }
            } else if (change == 2.0f && row->type < 0) {
                const int action = m_setting2e8->m_action28;
                m_setting2e8 = row;
                m_pose300 = pose;
                m_unk308 = kind;
                PlayFirstSound(m_setting2e8->m_cue2c);
                if (m_setting2e8->m_action28 != action) {
                    SetAction(m_setting2e8->m_action28);
                }
                ReleasePart2(0);
            } else if (m_setting2e8->m_end_effect0c >= 0) {
                if (m_setting2e8->m_end_at_once20 != 0 || m_at_end250 != 0) {
                    PlayEndEffect();
                }
            } else if (IsSettingSet(kind) || m_at_end250 != 0) {
                const int action = m_setting2e8->m_action28;
                m_pose300 = pose;
                m_unk308 = kind;
                PlayPose(pose);
                StartModelEffect(pose);
                PlayFirstSound(m_setting2e8->m_cue2c);
                if (m_setting2e8->m_action28 != action) {
                    SetAction(m_setting2e8->m_action28);
                }
            }
        }
    } else if (m_pose300 != pose && !(kind == 1 && m_unk308 == kind)) {
        const PetSlot* row = GetPose(pose);
        if (row == nullptr || row->type < 0) {
            if (m_index284 != -1 && 0 < m_vec288.size()) {
                row = m_vec288[0];
            } else {
                row = nullptr;
            }
        }
        if (row->m_keep_effect24 != 0 && m_effect244 == row->type) {
            const int action = m_setting2e8->m_action28;
            m_setting2e8 = row;
            m_pose300 = pose;
            m_unk308 = kind;
            PlayFirstSound(m_setting2e8->m_cue2c);
            if (m_setting2e8->m_action28 != action) {
                SetAction(m_setting2e8->m_action28);
            }
        } else if (m_setting2e8->m_end_effect0c >= 0) {
            if (m_setting2e8->m_end_at_once20 != 0 || m_at_end250 != 0) {
                PlayEndEffect();
            }
        } else if (IsSettingSet(kind) || m_at_end250 != 0) {
            const int action = m_setting2e8->m_action28;
            m_pose300 = pose;
            m_unk308 = kind;
            PlayPose(pose);
            StartModelEffect(pose);
            PlayFirstSound(m_setting2e8->m_cue2c);
            if (m_setting2e8->m_action28 != action) {
                SetAction(m_setting2e8->m_action28);
            }
        }
        return;
    }
    if (kind == 1) {
        m_pose300 = pose;
        if (m_played_pose2f0 < POSE_IDLE) {
            if (m_at_end250 != 0 && m_idle_count1d8 > 0 && m_loops254 >= m_idle_loops1e0) {
                const int action = m_setting2e8->m_action28;
                const int next = CRandom::GetInstance()->GetInt() % static_cast<unsigned int>(m_idle_count1d8) + POSE_IDLE;
                PlayPose(next);
                StartModelEffect(next);
                PlayFirstSound(m_setting2e8->m_cue2c);
                if (m_setting2e8->m_action28 != action) {
                    SetAction(m_setting2e8->m_action28);
                }
            }
        } else if (IsMoveFinished()) {
            const int action = m_setting2e8->m_action28;
            PlayPose(pose);
            StartModelEffect(pose);
            PlayFirstSound(m_setting2e8->m_cue2c);
            if (m_setting2e8->m_action28 != action) {
                SetAction(m_setting2e8->m_action28);
            }
        }
    } else if (kind == 2) {
        m_pose300 = pose;
        if (m_played_pose2f0 < POSE_IDLE) {
            if (m_at_end250 != 0 && m_move_idle_count1dc > 0 && m_loops254 >= m_move_idle_loops1e4) {
                const int action = m_setting2e8->m_action28;
                const int next = CRandom::GetInstance()->GetInt() % static_cast<unsigned int>(m_move_idle_count1dc) + POSE_MOVE_IDLE;
                PlayPose(next);
                StartModelEffect(next);
                PlayFirstSound(m_setting2e8->m_cue2c);
                if (m_setting2e8->m_action28 != action) {
                    SetAction(m_setting2e8->m_action28);
                }
            }
        } else if (IsMoveFinished()) {
            const int action = m_setting2e8->m_action28;
            PlayPose(pose);
            StartModelEffect(pose);
            PlayFirstSound(m_setting2e8->m_cue2c);
            if (m_setting2e8->m_action28 != action) {
                SetAction(m_setting2e8->m_action28);
            }
        }
    }
}

// Turns on the spot: speeds up to values[2], stops after values[3] at a full
// turn and starts again after values[4].
void CharaPet::MoveSpin(float dt) {
    const PetSlot* action = m_action2f8;
    switch (m_phase1b4) {
    case 0: {
        const float step = Abs(action->values[0]) * dt;
        if (action->values[2] > 0.0f) {
            m_turn_speed1a8 += step;
            if (m_turn_speed1a8 > dt * action->values[2]) {
                m_turn_speed1a8 = dt * action->values[2];
            }
        } else {
            m_turn_speed1a8 -= step;
            if (m_turn_speed1a8 < dt * action->values[2]) {
                m_turn_speed1a8 = dt * action->values[2];
            }
        }
        m_timer1a4 += dt;
        if (action->values[3] > 0.0f && m_timer1a4 >= action->values[3]) {
            float speed = m_turn_speed1a8;
            *reinterpret_cast<unsigned int*>(&speed) &= 0x7fffffff;
            float brake = action->values[1];
            if (brake == 0.0f) {
                brake = 0.01f;
            }
            const float way = WrapAngle(Abs(speed / (brake * dt)) * speed * 0.5f);
            const float angle = m_turn_speed1a8 > 0.0f ? PI2 - m_angles1c0.y : m_angles1c0.y;
            if (way <= angle && angle <= way + speed) {
                m_phase1b4 = 1;
                m_timer1a4 = 0.0f;
            }
        }
        break;
    }
    case 1: {
        const float step = Abs(action->values[1]) * dt;
        if (m_turn_speed1a8 > 0.0f) {
            m_turn_speed1a8 -= step;
            if (m_turn_speed1a8 > 0.0f) {
                break;
            }
        } else {
            m_turn_speed1a8 += step;
            if (m_turn_speed1a8 < 0.0f) {
                break;
            }
        }
        m_phase1b4 = 2;
        m_angles1c0.y = 0.0f;
        m_turn_speed1a8 = 0.0f;
        if (m_has_end25c != 0) {
            m_finished258 = 1;
        }
        break;
    }
    case 2:
        m_timer1a4 += dt;
        if (action->values[4] >= 0.0f && m_timer1a4 >= action->values[4]) {
            m_timer1a4 = 0.0f;
            m_turn_speed1a8 = 0.0f;
            m_phase1b4 = 0;
        }
        break;
    }
    m_angles1c0.y = QuantizeAngle(m_turn_speed1a8 + m_angles1c0.y);
    m_angles210.y = m_angles1c0.y;
    Eva::EmVector target = Eva::EmMathConst::vZero;
    MoveOffset(dt, target, 0.0f);
}

// Flies around the owner: values[4] is the radius and values[5] the height.
void CharaPet::MoveCircle(float dt) {
    const PetSlot* action = m_action2f8;
    const float radius = m_scale520.x * action->values[4];
    if (m_radius1b0 > radius) {
        m_radius1b0 -= 0.05f;
        if (m_radius1b0 < radius) {
            m_radius1b0 = radius;
        }
    } else if (m_radius1b0 < radius) {
        m_radius1b0 += 0.05f;
        if (m_radius1b0 > radius) {
            m_radius1b0 = radius;
        }
    }
    switch (m_phase1b4) {
    case 0: {
        const float step = Abs(action->values[0]) * dt;
        if (action->values[2] > 0.0f) {
            m_turn_speed1a8 += step;
            if (m_turn_speed1a8 > dt * action->values[2]) {
                m_turn_speed1a8 = dt * action->values[2];
            }
        } else {
            m_turn_speed1a8 -= step;
            if (m_turn_speed1a8 < dt * action->values[2]) {
                m_turn_speed1a8 = dt * action->values[2];
            }
        }
        m_timer1a4 += dt;
        if (action->values[3] > 0.0f && m_timer1a4 >= action->values[3]) {
            m_phase1b4 = 1;
            m_timer1a4 = 0.0f;
        }
        break;
    }
    case 1: {
        const float step = Abs(action->values[1]) * dt;
        if (m_turn_speed1a8 > 0.0f) {
            m_turn_speed1a8 -= step;
            if (m_turn_speed1a8 <= 0.0f) {
                m_turn_speed1a8 = 0.0f;
                m_phase1b4 = 2;
                m_finished258 = 1;
            }
        } else {
            m_turn_speed1a8 += step;
            if (m_turn_speed1a8 >= 0.0f) {
                m_turn_speed1a8 = 0.0f;
                m_phase1b4 = 2;
                m_finished258 = 1;
            }
        }
        break;
    }
    }

    // Goes on on the circle and looks along it.
    const float turn = m_turn_speed1a8;
    const float distance = m_radius1b0;
    m_angles1c0.y = QuantizeAngle(turn + m_angles1c0.y);
    Eva::EmMatrix matrix;
    SetIdentity(&matrix);
    const float height = action->values[5];
    matrix.m[3][0] = 0.0f;
    matrix.m[3][1] = 0.0f;
    matrix.m[3][2] = -distance;
    sub_140077b90(&matrix, &matrix, sinf(m_angles1c0.y), cosf(m_angles1c0.y));
    Eva::EmVector target;
    target.y = height;
    target.x = matrix.m[3][0];
    target.z = matrix.m[3][2];
    target.v = _mm_sub_ps(target.v, m_offset1f0.v);
    MoveOffset(dt, target, Abs(turn * distance));
    const float x = -(m_offset200.x + m_offset1f0.x);
    const float z = -(m_offset200.z + m_offset1f0.z);
    const Eva::EmVector forward = m_owner10->GetForward();
    TurnTo(dt, atan2f(x, z) - atan2f(forward.x, forward.z), Abs(m_turn_speed1a8));
}

// The same circle, but values[2] full turns within values[3]; values[0] and
// values[1] are the times to start and to stop.
void CharaPet::MoveCircleInTime(float dt) {
    const PetSlot* action = m_action2f8;
    const float radius = m_scale520.x * action->values[4];
    if (m_radius1b0 > radius) {
        m_radius1b0 -= 0.05f;
        if (m_radius1b0 < radius) {
            m_radius1b0 = radius;
        }
    } else if (m_radius1b0 < radius) {
        m_radius1b0 += 0.05f;
        if (m_radius1b0 > radius) {
            m_radius1b0 = radius;
        }
    }
    switch (m_phase1b4) {
    case 0: {
        const float step = Abs(m_max_turn_speed1ac / action->values[0]) * dt;
        const float limit = m_max_turn_speed1ac * dt;
        if (m_max_turn_speed1ac > 0.0f) {
            m_turn_speed1a8 += step;
            if (m_turn_speed1a8 > limit) {
                m_turn_speed1a8 = limit;
            }
        } else {
            m_turn_speed1a8 -= step;
            if (m_turn_speed1a8 < limit) {
                m_turn_speed1a8 = limit;
            }
        }
        m_timer1a4 += dt;
        if (m_timer1a4 >= action->values[3] - action->values[1]) {
            m_phase1b4 = 1;
            m_timer1a4 = 0.0f;
        }
        break;
    }
    case 1: {
        const float step = Abs(m_max_turn_speed1ac / action->values[1]) * dt;
        if (m_turn_speed1a8 > 0.0f) {
            m_turn_speed1a8 -= step;
            if (m_turn_speed1a8 <= 0.0f) {
                m_turn_speed1a8 = 0.0f;
                m_phase1b4 = 2;
                m_finished258 = 1;
            }
        } else {
            m_turn_speed1a8 += step;
            if (m_turn_speed1a8 >= 0.0f) {
                m_turn_speed1a8 = 0.0f;
                m_phase1b4 = 2;
                m_finished258 = 1;
            }
        }
        break;
    }
    }

    // Goes on on the circle and looks along it.
    const float turn = m_turn_speed1a8;
    const float distance = m_radius1b0;
    m_angles1c0.y = QuantizeAngle(turn + m_angles1c0.y);
    Eva::EmMatrix matrix;
    SetIdentity(&matrix);
    const float height = action->values[5];
    matrix.m[3][0] = 0.0f;
    matrix.m[3][1] = 0.0f;
    matrix.m[3][2] = -distance;
    sub_140077b90(&matrix, &matrix, sinf(m_angles1c0.y), cosf(m_angles1c0.y));
    Eva::EmVector target;
    target.y = height;
    target.x = matrix.m[3][0];
    target.z = matrix.m[3][2];
    target.v = _mm_sub_ps(target.v, m_offset1f0.v);
    MoveOffset(dt, target, Abs(turn * distance));
    const float x = -(m_offset200.x + m_offset1f0.x);
    const float z = -(m_offset200.z + m_offset1f0.z);
    const Eva::EmVector forward = m_owner10->GetForward();
    TurnTo(dt, atan2f(x, z) - atan2f(forward.x, forward.z), Abs(m_turn_speed1a8));
}

// Floats up and down.
void CharaPet::MoveFloat(float dt) {
    const PetSlot* action = m_action2f8;
    m_timer1a4 += dt * action->values[0];
    Eva::EmVector target;
    target.z = 0.0f;
    target.x = 0.0f;
    target.y = sinf(m_timer1a4) * action->values[1];
    MoveOffset(dt, target, 0.0f);
    TurnTo(dt, 0.0f, 0.0f);
}

void CharaPet::Follow(float dt) {
    const Eva::EmVector old = m_target220;
    Eva::EmVector place = m_owner10->m_position7f0;
    place.y -= m_owner10->m_unk890.y;
    m_target220 = place;
    const Eva::EmVector moved = m_target220 - old;
    const float moved_length = sqrtf(LengthSquared(moved));
    AddOffset(m_target220);
    const Eva::EmVector way = Sub(m_position230, m_target220);
    const float square = LengthSquared(way);
    if (m_following240 == 0 && square >= m_params320->m_start_distance0c * m_params320->m_start_distance0c) {
        m_following240 = 1;
    }
    if (m_following240 != 0) {
        const float distance = sqrtf(square);
        const float deceleration = dt * m_params320->m_deceleration18;
        const float max_speed = dt * m_params320->m_max_speed10;
        const float acceleration = dt * m_params320->m_acceleration14;
        if (distance < m_speed1a0 / deceleration * max_speed * 0.5f) {
            m_speed1a0 -= deceleration;
            if (distance > 0.0f && m_speed1a0 < deceleration) {
                m_speed1a0 = deceleration;
            }
        } else {
            m_speed1a0 = acceleration + m_speed1a0;
            if (m_speed1a0 > max_speed) {
                m_speed1a0 = max_speed;
            }
        }
        float step;
        if (distance > m_params320->m_max_distance1c) {
            step = Max(distance - m_params320->m_max_distance1c, m_speed1a0);
        } else {
            step = Min(m_speed1a0, distance);
        }
        Eva::EmVector position = m_position230;
        Eva::EmVector direction = m_target220 - position;
        const float length = sqrtf(LengthSquared(direction));
        if (length != 0.0f) {
            direction.v = _mm_mul_ps(direction.v, _mm_set1_ps(1.0f / length));
        }
        direction.v = _mm_mul_ps(direction.v, _mm_set1_ps(step));
        position.v = _mm_add_ps(position.v, direction.v);
        _mm_storeu_ps(&m_position230.x, position.v);
        if (distance <= m_params320->m_start_distance0c && moved_length < 1.17549435e-38f) {
            m_following240 = 0;
        }
    } else {
        const float height = m_position230.y - place.y;
        if (height > m_params320->m_offset00[1] + 0.01f) {
            m_position230.y -= 0.01f;
        } else if (height < m_params320->m_offset00[1] - 0.01f) {
            m_position230.y += 0.01f;
        }
    }
    m_offset1f0 = m_position230 - place;
    if (m_fn160) {
        m_fn160(dt);
    }
    UpdatePose(dt);
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
