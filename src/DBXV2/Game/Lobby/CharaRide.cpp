#include <math.h>
#include "Game/Lobby/CharaRide.h"
#include "Game/Lobby/CharaPet.h"
#include "Game/Lobby/CharaStateShareBase.h"
#include "Game/Lobby/ILobbyChara.h"

// Not identified; named by address.
int sub_140856af0();
int sub_140725da0(void* object);

namespace XG {
namespace Game {
namespace Lobby {

CLobbyNetControl* sub_14040d9f0();

namespace {

inline float Length(const Eva::EmVector& v) {
    float x = v.x;
    float y = v.y;
    float z = v.z;
    return sqrtf(x * x + y * y + z * z);
}

}  // namespace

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

void CharaRide::EndPet() {
    if (m_ride_id != -1) {
        m_pet->End();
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
        if (sub_140725da0(m_chara->sub_1404ac880()) != 0) {
            return;
        }
        if (m_chara->m_unk5a8 == nullptr && m_pet->IsReady() != 0) {
            return;
        }
    }
    if (m_ride_id != -1 && m_active_id == -1) {
        m_active_id = m_ride_id;
        m_pet->Start();
        m_step = 6;
        m_update = std::bind(&CharaRide::UpdateNone, this, std::placeholders::_1);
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
        signed char index;
        if (m_ride_id >= LOBBY_RIDE_PET_BASE) {
            index = static_cast<signed char>(m_ride_id - LOBBY_RIDE_PET_BASE);
        } else {
            index = -1;
        }
        CLobbyNetControl* control = sub_14040d9f0();
        control->FuncE4F0(&index);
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

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
