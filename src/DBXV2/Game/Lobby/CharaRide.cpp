#include <math.h>
#include "XG/Heap.h"
#include "Game/Battle/MobVfxParam.h"
#include "Game/Lobby/CameraManager.h"
#include "Game/Lobby/CLobbySound.h"
#include "Game/Lobby/CMapAdaptor.h"
#include "Game/Lobby/CharaRide.h"
#include "Game/Lobby/CharaPet.h"
#include "Game/Lobby/CharaStateShareBase.h"
#include "Game/Lobby/ILobbyChara.h"
#include "Game/Sound/Handle.h"
#include "Game/Sound/System.h"

namespace XG {
namespace Game {
namespace Sound {
Handle* CreateHandle(int cue, int keep_playing);  // 0x140362760
}
}  // namespace Game
}  // namespace XG

// Not identified; named by address.
int sub_140856af0();
int sub_140725da0(void* object);

namespace XG {
namespace Game {
namespace Lobby {

extern const float dat_14109f1ec;  // 100.0, range of the ride sounds

CLobbyNetControl* sub_14040d9f0();
int sub_1404a5920(const Eva::EmVector* forward, const Eva::EmVector* offset, float range);  // 0x1404a5920

namespace {

inline float Length(const Eva::EmVector& v) {
    float x = v.x;
    float y = v.y;
    float z = v.z;
    return sqrtf(x * x + y * y + z * z);
}

inline Eva::EmVector Load(const Eva::EmVector& v) {
    Eva::EmVector r;
    _mm_store_ps(&r.x, _mm_loadu_ps(&v.x));
    return r;
}

inline Eva::EmVector Sub(const Eva::EmVector& a, const Eva::EmVector& b) {
    Eva::EmVector r;
    _mm_store_ps(&r.x, _mm_sub_ps(a.v, b.v));
    return r;
}

inline Eva::EmVector Add(const Eva::EmVector& a, const Eva::EmVector& b) {
    Eva::EmVector r;
    _mm_store_ps(&r.x, _mm_add_ps(a.v, b.v));
    return r;
}

inline Eva::EmVector Scale(float s, const Eva::EmVector& v) {
    Eva::EmVector r;
    _mm_store_ps(&r.x, _mm_mul_ps(_mm_set1_ps(s), v.v));
    return r;
}

const int SOUND_RELEASE_MS = 500;
const float MAX_VERTICAL_SPEED = 0.407f;

}  // namespace

CharaRide::CharaRide(ILobbyChara* chara)
    : m_chara(chara), m_ride_id(-1), m_active_id(-1), m_speed10(0.0f), m_vertical14(0.0f), m_unk18(1), m_fast(0) {
    for (int i = 0; i < LOBBY_RIDE_SOUND_COUNT; i++) {
        m_sounds60[i].m_kind = -1;
        m_sounds60[i].m_handle = nullptr;
        m_sounds60[i].m_muted = 0;
    }
    m_unk20 = Eva::EmMathConst::vZero;
    m_step = RIDE_STEP_STOP;
    m_unk40 = -1;
    m_unk44 = 0;
    m_unk38 = 0;
    m_groundEffectWait3c = 0.0f;
    m_unk50 = Eva::EmMathConst::vW;
    m_change_wait = 0.0f;
    m_pet = XG_NEW CharaPet(chara);
}

CharaRide::~CharaRide() {
    for (int i = 0; i < LOBBY_RIDE_SOUND_COUNT; i++) {
        if (m_sounds60[i].m_handle != nullptr) {
            Menu::sub_140363bf0(m_sounds60[i].m_handle);
            m_sounds60[i].m_handle = nullptr;
        }
        m_sounds60[i].m_kind = -1;
    }
    if (m_pet != nullptr) {
        delete m_pet;
        m_pet = nullptr;
    }
}

inline float GetSurfaceHeight(const PhysChar* ground) {
    float height = ground->m_height;
    if (ground->m_has_water != 0) {
        height = ground->m_water_height > height ? ground->m_water_height : height;
    }
    return height;
}

__forceinline void CharaRide::StopSounds(int kind) {
    for (int i = 0; i < LOBBY_RIDE_SOUND_COUNT; i++) {
        if (m_sounds60[i].m_kind == kind) {
            m_sounds60[i].m_kind = -1;
            if (m_sounds60[i].m_handle != nullptr) {
                m_sounds60[i].m_handle->StopWithReleaseTime(SOUND_RELEASE_MS);
            }
        }
    }
}

void CharaRide::sub_14049fd60(int step) {
    m_step = step;
    switch (step) {
    case RIDE_STEP_RUN:
        if (m_speed10 < GetParams().m_speed) {
            m_speed10 = GetParams().m_speed;
        }
        m_fast = 0;
        StopSounds(RIDE_SOUND_BRAKE);
        m_update = std::bind(&CharaRide::UpdateRun, this, std::placeholders::_1);
        break;
    case RIDE_STEP_BOOST:
        if (m_speed10 < GetParams().m_speed) {
            m_speed10 = GetParams().m_speed;
        }
        m_fast = 1;
        StopSounds(RIDE_SOUND_BRAKE);
        m_update = std::bind(&CharaRide::UpdateBoost, this, std::placeholders::_1);
        break;
    case RIDE_STEP_SLOW:
        m_speed10 -= GetParams().m_accel20 * m_chara->m_unk3cc;
        if (m_speed10 < 0.0f) {
            m_speed10 = 0.0f;
        }
        StopSounds(RIDE_SOUND_BRAKE);
        m_update = std::bind(&CharaRide::UpdateSlow, this, std::placeholders::_1);
        break;
    case RIDE_STEP_REBOOST:
        m_speed10 -= GetParams().m_accel20 * m_chara->m_unk3cc;
        if (m_speed10 < 0.0f) {
            m_speed10 = 0.0f;
        }
        m_fast = 1;
        StopSounds(RIDE_SOUND_BRAKE);
        m_update = std::bind(&CharaRide::UpdateReboost, this, std::placeholders::_1);
        break;
    case RIDE_STEP_BRAKE:
        m_speed10 -= GetParams().m_accel24 * m_chara->m_unk3cc;
        if (m_speed10 < 0.0f) {
            m_speed10 = 0.0f;
        }
        PlayEffect(RIDE_SOUND_BRAKE);
        m_update = std::bind(&CharaRide::UpdateBrake, this, std::placeholders::_1);
        break;
    case RIDE_STEP_NONE:
        m_update = std::bind(&CharaRide::UpdateNone, this, std::placeholders::_1);
        break;
    default:
        m_speed10 = 0.0f;
        StopSounds(RIDE_SOUND_BRAKE);
        m_update = std::bind(&CharaRide::UpdateStop, this, std::placeholders::_1);
        break;
    }
}

void CharaRide::sub_1404a0080(int arg) {
    if (m_ride_id >= LOBBY_RIDE_PET_BASE) {
        if (m_chara->sub_1404890f0() != 0) {
            ILobbyChara* chara = m_chara;
            if (arg == 0 && sub_140725da0(chara->sub_1404ac880()) != 0 && chara->GetState() != 2) {
                return;
            }
            if (chara->GetState() == 2) {
                arg = 1;
            }
        }
        m_pet->sub_14049ab60(arg);
        m_active_id = -1;
    } else {
        PlayMotion(static_cast<unsigned int>(m_active_id) <= LOBBY_RIDE_LAST ? g_lobbyRideMotions[m_active_id] : -1, 1);
        m_chara->m_flags3b4 &= ~LOBBY_CHARA_ON_RIDE;
        m_active_id = -1;
        StopSounds(RIDE_SOUND_ENGINE);
        StopSounds(RIDE_SOUND_BRAKE);
    }
}

float CharaRide::GetUnk18() { return GetParams().m_unk18; }

float CharaRide::GetUnk10() { return GetParams().m_unk10; }

CharaPet* CharaRide::GetPet() { return m_pet; }

Eva::EmVector CharaRide::GetUnk50() { return m_unk50; }

float CharaRide::GetParam58() { return GetParams().m_unk58; }

float CharaRide::GetParam5c() { return GetParams().m_unk5c; }

float CharaRide::GetParam4c() { return GetParams().m_unk4c; }

float CharaRide::GetParam50() { return GetParams().m_unk50; }

float CharaRide::GetParam54() { return GetParams().m_unk54; }

float CharaRide::GetHeight() { return GetParams().m_height; }

float CharaRide::GetCharaSpeed() {
    if (m_chara == nullptr) {
        return 0.0f;
    }
    return Length(m_chara->m_velocity810);
}

float CharaRide::GetParam20() { return GetParams().m_accel20; }

float CharaRide::GetSpeedRate() { return GetParams().m_speed_rate; }

float CharaRide::GetAccel() {
    switch (m_chara->m_state_id720) {
    case 0xc:
        return GetParams().m_accel04;
    case 0xd:
        if ((m_chara->GetActionId() == 0x24 || m_chara->GetActionId() == 0x2d) &&
            (m_chara->GetActionId() == 0x2d || m_chara->m_action630.IsFinished() == 0)) {
            return 0.0f;
        }
        return GetParams().m_accel14;
    case 0xe:
        return GetParams().m_accel20;
    case 0xf:
        return GetParams().m_accel24;
    }
    return 0.0f;
}

float CharaRide::GetTurnRate() {
    float rate = 0.0f;
    switch (m_chara->m_state_id720) {
    case 0xc:
        rate = m_fast != 0 ? GetParams().m_turn1c : GetParams().m_fast_speed;
        break;
    case 0xd:
        rate = GetParams().m_turn1c;
        break;
    }
    return rate;
}

int CharaRide::GetMoveKind() {
    switch (m_chara->m_state_id720) {
    case 0xc:
        return 1;
    case 0xd:
        return 2;
    case 0xe:
        return 1;
    case 0xf:
        return 1;
    }
    return 0;
}

float CharaRide::GetFastSpeed() { return GetParams().m_fast_speed; }

float CharaRide::GetParam08() { return GetParams().m_unk08; }

float CharaRide::GetSpeed() { return GetParams().m_speed; }

int CharaRide::IsBoostStarting() {
    if (m_chara->m_state_id720 == 0xd &&
        (m_chara->GetActionId() == 0x24 || m_chara->GetActionId() == 0x2d) &&
        (m_chara->GetActionId() == 0x2d || m_chara->m_action630.IsFinished() == 0)) {
        return 1;
    }
    return 0;
}

int CharaRide::IsBoostEnding() {
    if (m_chara->m_state_id720 == 0xd &&
        (m_chara->GetActionId() == 0x25 || m_chara->GetActionId() == 0x2e)) {
        return 1;
    }
    return 0;
}

int CharaRide::IsCrashed() {
    float height = GetParams().m_height;
    float limit = m_chara->GetGroundHeight() + height + 0.1f;
    if (m_chara->GetGroundKind() != 0x10) {
        return 0;
    }
    Eva::EmVector position = m_chara->m_position7f0;
    if (position.y > limit) {
        return 0;
    }
    return 1;
}

int CharaRide::CanChange() { return m_change_wait <= 0.0f; }

int CharaRide::IsStarting() { return m_ride_id >= LOBBY_RIDE_PET_BASE; }

int CharaRide::IsRiding() { return m_pet->IsRiding(); }

int CharaRide::IsEnding() { return m_pet->IsEnding(); }

int CharaRide::IsPetReady() { return m_pet->IsReady(); }

inline int CharaRide::IsFast() {
    return Length(m_chara->m_velocity810) > GetParams().m_fast_speed;
}

int CharaRide::IsMovingFast() {
    int fast = 0;
    switch (m_chara->m_state_id720) {
    case 0xc:
        if (IsFast()) {
            fast = 1;
        }
        break;
    case 0xe:
    case 0xf:
        fast = 1;
        break;
    }
    return fast;
}

void CharaRide::EndPet(int arg) {
    if (m_ride_id != -1) {
        m_pet->End(arg);
    }
}

int CharaRide::ToRideId(int petIndex) {
    if (petIndex == -1 || petIndex >= m_pet->GetCount()) {
        return -1;
    }
    return petIndex + LOBBY_RIDE_PET_BASE;
}

void CharaRide::StopEffects() {
    PlayEffect(1);
    PlayEffect(2);
}

void CharaRide::PlayCrashEffect() { PlayEffect(5); }

void CharaRide::SetRideId(int id) {
    if (id >= 0 && id < m_pet->GetCount() + LOBBY_RIDE_PET_BASE) {
        m_ride_id = id;
        if (m_pet->Select(id >= LOBBY_RIDE_PET_BASE ? id - LOBBY_RIDE_PET_BASE : -1) != 0) {
            m_active_id = -1;
        }
    }
}

void CharaRide::StartPet() {
    if (m_chara->sub_1404890f0() != 0) {
        if (sub_140725da0(m_chara->sub_1404ac880()) == 0) {
            return;
        }
        if (m_chara->m_unk5a8 == nullptr && m_pet->IsReady() != 0) {
            return;
        }
    }
    if (m_ride_id != -1 && m_active_id == -1) {
        m_active_id = m_ride_id;
        m_pet->Start();
        sub_14049fd60(RIDE_STEP_NONE);
    }
}

void CharaRide::Start() {
    int id = m_ride_id;
    if (id != -1 && m_active_id == -1) {
        m_active_id = id;
        PlayMotion(static_cast<unsigned int>(id) <= LOBBY_RIDE_LAST ? g_lobbyRideMotions[id] : -1, 0);
        m_chara->m_flags3b4 |= 0x8000;
        PlayEffect(0);
        if (m_chara->m_unk39c == 0) {
            m_change_wait = 1.0f;
        }
        UpdateTransform();
    }
}

void CharaRide::Update(float dt) {
    if (m_chara->m_unk39c == 0) {
        SetRideId(sub_140856af0() - 1);
        if (m_ride_id >= LOBBY_RIDE_PET_BASE) {
            signed char index = static_cast<signed char>(m_ride_id - LOBBY_RIDE_PET_BASE);
            sub_14040d9f0()->FuncE4F0(&index);
        } else {
            signed char index = -1;
            sub_14040d9f0()->FuncE4F0(&index);
        }
    }
    if (static_cast<unsigned int>(m_active_id) <= LOBBY_RIDE_LAST) {
        m_fast = IsFast();
    } else {
        m_fast = 0;
    }
    if (m_change_wait > 0.0f) {
        m_change_wait -= dt;
        if (m_change_wait < 0.0f) {
            m_change_wait = 0.0f;
        }
    }
    if (m_update) {
        m_update(dt);
    }
    UpdateTransform();
    if (m_pet->IsRiding() != 0) {
        m_pet->Update(dt);
    }
}

void CharaRide::PlayMotion(int motion, int arg) {
    if (motion >= 0) {
        MobVfxParam param;
        param.m_effectId00 = motion;
        param.m_owner08 = reinterpret_cast<Vfx::IVfxOwner*>(m_chara->m_vfxOwner5e0);
        g_mob_vfx_system->Play(&param, 0, 3, arg, -1, -1);
    }
}

void CharaRide::UpdateGroundEffect(float dt) {
    CMapAdaptor* map = CMapAdaptor::GetInstance();
    m_unk38 = 0;
    m_groundEffectWait3c -= dt;
    if (m_groundEffectWait3c <= 0.0f) {
        m_groundEffectWait3c = 0.0f;
    }
    if ((m_chara->m_flags3c8 & 0x400) == 0) {
        return;
    }
    m_chara->m_flags3c8 &= ~0x400;
    if (m_active_id == -1 || m_active_id >= LOBBY_RIDE_PET_BASE || m_step == RIDE_STEP_STOP) {
        return;
    }
    if (!(Length(m_chara->m_velocity810) > GetParams().m_unk2c) || m_active_id == 3 || m_groundEffectWait3c > 0.0f) {
        return;
    }
    Eva::EmVector position = m_chara->sub_140487df0();
    Eva::EmVector start = position;
    int hit = 0;
    int ahead = 0;
    float range = GetParams().m_unk30;
    Eva::EmVector offset;
    offset = Load(Eva::EmMathConst::vW);
    for (const Eva::EmVector& it : m_chara->sub_140488030()) {
        Eva::EmVector place = Load(it);
        offset = Sub(place, position);
        if (position.y - place.y > GetParams().m_unk34) {
            continue;
        }
        Eva::EmVector normal;
        normal = Load(Eva::EmMathConst::vZero);
        Eva::EmVector end;
        end = place;
        const unsigned int id = m_ride_id;
        end = Add(end, Scale(g_lobbyRideParams[id <= LOBBY_RIDE_LAST ? id : 0].m_unk3c, offset));
        if (map->CastRay(&start, &end, 0x1d, &normal, nullptr, nullptr) != 0) {
            hit = 1;
        }
        Eva::EmVector forward;
        forward = Load(m_chara->m_forward930);
        if (hit != 0 && sub_1404a5920(&forward, &offset, range) != 0) {
            ahead = 1;
            m_unk50 = place;
        }
    }
    if (hit != 0) {
        if (ahead != 0) {
            m_chara->sub_140487330(0x10);
            m_unk38 = 0;
        } else {
            m_unk38 = 1;
            PlayEffect(RIDE_SOUND_GROUND);
        }
        m_groundEffectWait3c = GetParams().m_unk40;
    }
}

void CharaRide::PlayEffect(int kind) {
    if (static_cast<unsigned int>(kind) > LOBBY_RIDE_SOUND_KINDS - 1) {
        return;
    }
    int slot = FindFreeSound();
    if (slot < 0) {
        return;
    }
    unsigned int ride = m_ride_id;
    if (ride > LOBBY_RIDE_LAST) {
        return;
    }
    int bank = CLobbySound::GetInstance()->GetBankE4();
    m_sounds60[slot].m_handle = Sound::CreateHandle(bank, 0);
    if (m_sounds60[slot].m_handle != nullptr) {
        m_sounds60[slot].m_handle->PlayCue(g_lobbyRideCues[ride][kind], 0, 0, 0, 0);
        m_sounds60[slot].m_kind = kind;
        m_sounds60[slot].m_muted = 0;
        UpdateMute(&m_sounds60[slot]);
    }
}

void CharaRide::UpdateMute(LobbyRideSound* sound) {
    if (m_chara->IsMuted() != sound->m_muted) {
        float volume = m_chara->IsMuted() != 0 ? 0.0f : 1.0f;
        if (sound->m_handle != nullptr) {
            sound->m_handle->ApplyVolume(volume);
        }
        sound->m_muted = m_chara->IsMuted();
    }
}

void CharaRide::UpdateBoost(float dt) {
    m_speed10 += GetParams().m_accel14 * dt;
    if (m_speed10 > GetParams().m_turn1c) {
        m_speed10 = GetParams().m_turn1c;
    }
    UpdateVertical(dt);
}

void CharaRide::UpdateReboost(float dt) {
    m_speed10 -= GetParams().m_accel20 * dt;
    if (m_speed10 > GetParams().m_turn1c) {
        m_speed10 = GetParams().m_turn1c;
    }
    if (m_speed10 < GetParams().m_fast_speed) {
        m_speed10 = GetParams().m_fast_speed;
        m_update = std::bind(&CharaRide::UpdateRun, this, std::placeholders::_1);
    }
    UpdateVertical(dt);
}

void CharaRide::UpdateBrake(float dt) {
    m_speed10 -= GetParams().m_accel24 * dt;
    if (m_speed10 < 0.0f) {
        m_speed10 = 0.0f;
        StopSounds(RIDE_SOUND_BRAKE);
        m_update = std::bind(&CharaRide::UpdateStop, this, std::placeholders::_1);
    }
    UpdateVertical(dt);
}

// Moves the ride to its height above the ground or the water.
void CharaRide::UpdateVertical(float dt) {
    Eva::EmVector position = m_chara->GetPosition();
    CharaRide* ride = m_chara->GetRide();
    if (ride == nullptr || (m_chara->m_flags3b4 & LOBBY_CHARA_ON_RIDE) == 0) {
        return;
    }
    if (m_chara->GetGround() == nullptr) {
        m_vertical14 = 0.0f;
    }
    float height = GetSurfaceHeight(m_chara->GetGround()) + ride->GetParams().m_height;
    if (height < position.y - m_vertical14) {
        float distance = position.y - height;
        m_vertical14 -= ride->GetParams().m_verticalAccel28 * dt;
        if (distance < -m_vertical14) {
            m_vertical14 = -distance;
        } else if (m_vertical14 < -MAX_VERTICAL_SPEED || m_vertical14 > MAX_VERTICAL_SPEED) {
            m_vertical14 = -MAX_VERTICAL_SPEED;
        }
    } else if (height > m_vertical14 + position.y) {
        float distance = height - position.y;
        m_vertical14 += ride->GetParams().m_verticalAccel28 * dt;
        if (distance < m_vertical14) {
            m_vertical14 = distance;
        } else if (m_vertical14 > MAX_VERTICAL_SPEED || m_vertical14 < -MAX_VERTICAL_SPEED) {
            m_vertical14 = MAX_VERTICAL_SPEED;
        }
    } else {
        m_vertical14 = 0.0f;
    }
}

void CharaRide::UpdateSlow(float dt) {
    m_speed10 -= GetParams().m_accel20 * dt;
    if (m_speed10 < 0.0f) {
        m_speed10 = 0.0f;
        m_update = std::bind(&CharaRide::UpdateStop, this, std::placeholders::_1);
    }
    UpdateVertical(dt);
}

void CharaRide::UpdateRun(float dt) {
    m_speed10 += GetParams().m_accel04 * dt;
    if (m_speed10 > GetParams().m_fast_speed) {
        m_speed10 = GetParams().m_fast_speed;
    }
    UpdateVertical(dt);
}

void CharaRide::UpdateStop(float dt) {
    m_speed10 = 0.0f;
    UpdateVertical(dt);
}

// Places the sounds and removes the ones that have ended.
void CharaRide::UpdateTransform() {
    for (int i = 0; i < static_cast<int>(LOBBY_RIDE_SOUND_COUNT); i++) {
        LobbyRideSound& sound = m_sounds60[i];
        if (sound.m_handle != nullptr) {
            if (sound.m_handle->IsStopped() != 0) {
                Menu::sub_140363bf0(sound.m_handle);
                sound.m_handle = nullptr;
                sound.m_kind = -1;
            } else {
                if (sound.m_kind == RIDE_SOUND_ENGINE) {
                    float speed = m_chara == nullptr ? 0.0f : Length(m_chara->m_velocity810);
                    sound.m_handle->SetAisacControl(0, speed / GetParams().m_turn1c);
                }
                Eva::EmVector position = m_chara->sub_140487df0();
                Eva::EmVector forward;
                forward = Load(m_chara->m_forward930);
                Eva::EmCamera* camera = CameraManager::GetInstance()->GetCamera();
                Eva::EmVector listener = position;
                Eva::EmVector direction = forward;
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
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
