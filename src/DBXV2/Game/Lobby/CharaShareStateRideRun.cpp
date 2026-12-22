#include "XG/Heap.h"
#include "Game/Common/Chara.h"
#include "Game/Lobby/CameraManager.h"
#include "Game/Lobby/CharaShareStates.h"
#include "Game/Lobby/CharaStateUtil.h"
#include "Game/Lobby/Command.h"
#include "Game/Sound/Handle.h"

namespace XG {
namespace Game {
namespace Menu {
void sub_140363bf0(void* handle);
}

namespace Lobby {

namespace {

enum RideRunAction {
    ACTION_RUN = 0x23,
    ACTION_RUN_RIDE3 = 0x2c
};

// Arguments of CharaRide::sub_14049fd60.
enum RideEffect {
    RIDE_EFFECT_RUN = 1,
    RIDE_EFFECT_RUN_FAST = 4
};

const float SOUND_RANGE = 100.0f;

}  // namespace

void CharaShareStateRideRun::vf02() {
    if (m_chara->m_unk5c0 != nullptr && m_sound60 != nullptr) {
        m_sound60->StopWithReleaseTime(500);
        Menu::sub_140363bf0(m_sound60);
        m_sound60 = nullptr;
    }
}

float CharaShareStateRideRun::vf05() {
    CharaRide* ride = m_chara->m_ride610;
    if (ride != nullptr) {
        return ride->GetParam54();
    }
    return 0.25f;
}

float CharaShareStateRideRun::vf06() {
    CharaRide* ride = m_chara->m_ride610;
    if (ride != nullptr) {
        return ride->GetParam50() * 0.0174532924f;
    }
    return 0.0872664601f;
}

void CharaShareStateRideRun::vf01() {
    CharaStateShareBase::vf01();
    m_unknown38 = 0;
    m_unknown3c = 0;
    m_unknown40 = 0;
    m_unknown44 = 0;
    m_unknown48 = 0;
    m_unknown4c = 0;
    m_unknown50 = 0;
    m_time54 = 0.0f;
    m_unknown58 = m_chara->m_action630.m_id;
    m_sound60 = nullptr;

    m_chara->PlayAction(SelectRideAction(m_chara, ACTION_RUN, ACTION_RUN_RIDE3), 0, 0);
    m_chara->sub_14048c4a0();
    m_time54 = 0.0f;

    CharaRide* ride = m_chara->m_ride610;
    if (ride != nullptr) {
        if (Length(m_chara->m_velocity810) <= ride->GetSpeed()) {
            SetVelocity(m_chara, ride->GetSpeed(), m_chara->m_forward930);
        }
        int effect = ride->GetFastSpeed() < Length(m_chara->m_velocity810) ? RIDE_EFFECT_RUN_FAST : RIDE_EFFECT_RUN;
        m_chara->GetRide()->sub_14049fd60(effect);
        m_chara->GetRide()->Start();
    }
    MarkRideMoving(m_chara);
}

void CharaShareStateRideRun::vf04(float elapsed) { MoveRide(elapsed); }

inline void CharaShareStateRideRun::UpdateSound() {
    Eva::EmVector position = m_chara->sub_140487df0();
    Eva::EmVector forward = m_chara->m_forward930;
    Eva::EmVector cameraPosition;
    Eva::EmVector cameraForward;
    Eva::EmCamera* camera = CameraManager::GetInstance()->GetCamera();
    if (camera != nullptr) {
        cameraPosition = camera->GetPosition();
        cameraForward.v = _mm_sub_ps(camera->GetInterest().v, cameraPosition.v);
    }
    m_sound60->SetSourceTransform(&position, &forward);
    m_sound60->SetListenerTransform(&cameraPosition, &cameraForward);
    m_sound60->UpdateDistanceControl(&position, &cameraPosition, SOUND_RANGE);
}

int CharaShareStateRideRun::vf03(float elapsed) {
    Command* command = m_chara->m_command628;
    MarkRideMoving(m_chara);
    if (command == nullptr) {
        return 0;
    }
    float tilt = command->GetStickTilt();
    m_chara->sub_140489100();
    m_time14 += elapsed;
    m_time54 += elapsed;
    int action = m_chara->m_action630.m_id;
    if (m_chara->m_unk5c0 != nullptr) {
        if (m_sound60 != nullptr) {
            UpdateSound();
        }
        m_unknown58 = action;
    }
    if (IsRideCrashed() != 0) {
        AlignToGround();
        return LOBBY_STATE_TELEPORT;
    }
    if (IsRideStopped() != 0) {
        m_chara->GetRide()->ClearUnk38();
        SetRideVelocity();
    }
    int next = CheckRideTransition(0, 0);
    if (next != 0) {
        return next;
    }
    m_unknown28->vf83(tilt);
    return 0;
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
