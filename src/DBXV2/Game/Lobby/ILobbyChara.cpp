#include "XG/Heap.h"
#include <math.h>
#include "Game/Common/Chara.h"
#include "Game/Lobby/CMapAdaptor.h"
#include "Game/Lobby/CameraManager.h"
#include "Game/Lobby/CharaRide.h"
#include "Game/Lobby/Command.h"
#include "Game/Lobby/ILobbyChara.h"

// Accessors and small tests of the lobby character. Most names are GUESSES. The
// numbers in the map tests are map ids (ILobbyObject +0x1c), those of the
// action tests are the ids of PlayAction.

namespace XG {
namespace Game {
namespace Battle {
void SetRotationFromAngles(Eva::EmMatrix* out, float pitch, float yaw, float roll);  // 0x1400d9ba0
}

namespace Lobby {

// Only the calls below are known. The instance getter and the first two
// accessors are folded with other classes.
class CLobbyCharaManager {
public:
    static CLobbyCharaManager* GetInstance();     // 0x1403bc240
    int sub_1401088e0();                          // 0x1401088e0 an id
    int sub_140498be0();                          // 0x140498be0 an id
    int sub_1404993e0(const ILobbyCharaData* data);  // 0x1404993e0
};

int sub_1404a58e0(int id);  // 0x1404a58e0

extern void* dat_1415880a0;        // with it all maps allow the same
extern const float dat_14109f2b0;  // 1.0, default height for IsNearGround

namespace {

const long long GROUND_NO_LANDING = 0x10;  // in GetGroundKind
const float NO_WATER_HEIGHT = -9999.0f;
const int RIDE_ID_OWN_ACTIONS = 3;

enum LobbyCharaBone {
    BONE_UPPER = 4,
    BONE_UPPER_OTHER = 1,
    BONE_LOWER = 0x18
};

const Eva::EmVector FORWARD_AXIS(0.0f, 0.0f, -1.0f, 1.0f);
const Eva::EmVector UP_AXIS(0.0f, 1.0f, 0.0f, 1.0f);

}  // namespace

ILobbyCharaData* ILobbyChara::GetData() const {
    return m_data510;
}

const std::vector<Eva::EmVector>& ILobbyChara::sub_140488030() const {
    return m_unk8e0;
}

const Eva::EmVector* ILobbyChara::vf52() {
    return CameraManager::GetInstance()->sub_140251ed0();
}

// Turns an axis and normalizes the result.
static __forceinline Eva::EmVector RotateAxis(const Eva::EmMatrix& m, const __m128 axis) {
    Eva::EmVector r;
    r.v = _mm_add_ps(_mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_shuffle_ps(axis, axis, 0x00), m.r[0]),
                                           _mm_mul_ps(_mm_shuffle_ps(axis, axis, 0x55), m.r[1])),
                                _mm_mul_ps(_mm_shuffle_ps(axis, axis, 0xaa), m.r[2])),
                     m.r[3]);
    float x = r.x;
    float y = r.y;
    float z = r.z;
    float length = sqrtf(y * y + x * x + z * z);
    if (length != 0.0f) {
        r.v = _mm_mul_ps(_mm_set1_ps(1.0f / length), r.v);
    }
    return r;
}

Eva::EmVector ILobbyChara::GetForward() const {
    Eva::EmMatrix m;
    Battle::SetRotationFromAngles(&m, m_angle918, m_yaw910, m_roll920);
    return RotateAxis(m, FORWARD_AXIS.v);
}

Eva::EmVector ILobbyChara::GetUp() const {
    Eva::EmMatrix m;
    Battle::SetRotationFromAngles(&m, m_angle918, m_yaw910, m_roll920);
    return RotateAxis(m, UP_AXIS.v);
}

int ILobbyChara::sub_140488220() const { return m_unkb18; }

long long ILobbyChara::GetGroundKind() {
    return m_ground5b0 != nullptr ? m_ground5b0->m_kind : 0;
}

float ILobbyChara::GetHeightAboveGround() {
    return GetPosition().y - GetGroundHeight();
}

float ILobbyChara::GetGroundHeight() {
    return m_ground5b0 != nullptr ? m_ground5b0->m_height : 0.0f;
}

void* ILobbyChara::sub_1404882f0() const { return m_unk620; }

const Eva::EmVector& ILobbyChara::GetVelocity() { return m_unk850; }

float ILobbyChara::sub_140488310() {
    if (m_unkbd8 < 0.0f && m_unk5a8 != nullptr) {
        Eva::EmVector upper;
        Eva::EmVector lower;
        switch (m_data510->m_id) {
        case 0x65:
        case 0x67:
        case 0x6b:
            m_unk5a8->vf66(upper, BONE_UPPER);
            break;
        default:
            m_unk5a8->vf66(upper, BONE_UPPER_OTHER);
            break;
        }
        m_unk5a8->vf66(lower, BONE_LOWER);
        m_unkbd8 = upper.y - lower.y;
    }
    return m_unkbd8;
}

Eva::EmVector ILobbyChara::GetPosition() {
    if (m_ground5b0 != nullptr && !IsFlag1()) {
        Eva::EmVector position = m_ground5b0->sub_1404b3940();
        position.y -= m_unk894;
        return position;
    }
    return m_position7f0;
}

Eva::EmVector ILobbyChara::sub_140488430() { return m_unk960; }

Eva::EmVector ILobbyChara::sub_140488440() { return m_unk950; }

float ILobbyChara::GetWaterHeight() {
    if (m_water974.sub_1404a6170(1) != 0) {
        return m_water974.sub_1404a6160();
    }
    return m_ground5b0 != nullptr ? m_ground5b0->m_water_height : NO_WATER_HEIGHT;
}

void ILobbyChara::vf46() {
    if ((m_flags3c8 & LOBBY_CHARA_NO_CAMERA_STICK) == 0) {
        m_flags3c8 |= 0x30;
        if (m_command628 != nullptr) {
            m_command628->SetEnabled(0);
            m_command628->ClearInput();
        }
    }
    if (m_ground5b0 != nullptr) {
        m_flags3c8 |= 1;
    }
    m_flags3b4 |= 0x2000;
    m_flags3c4 |= 0x80;
}

int ILobbyChara::vf29() {
    CLobbyCharaManager* manager = CLobbyCharaManager::GetInstance();
    if (m_data510 != nullptr && m_data510->m_id == manager->sub_1401088e0()) {
        return 1;
    }
    return 0;
}

int ILobbyChara::sub_140488bc0() {
    CLobbyCharaManager* manager = CLobbyCharaManager::GetInstance();
    if (m_unk5a8 != nullptr && m_data510 != nullptr && m_data510->m_id == manager->sub_140498be0() &&
        (m_unk5a8->vf29() == 3 || m_unk5a8->vf29() == 4)) {
        return 1;
    }
    return 0;
}

int ILobbyChara::sub_140488c40() const { return m_unk3a0 == 4; }

int ILobbyChara::sub_140488d80() const { return m_unkb14; }

int ILobbyChara::sub_140488d90() {
    int result = 0;
    if (m_ride610->GetRideId() == RIDE_ID_OWN_ACTIONS) {
        if ((m_flags3b4 & LOBBY_CHARA_ON_RIDE) != 0 && m_ride610->GetRideId() == RIDE_ID_OWN_ACTIONS) {
            result = 1;
        }
        switch (m_action630.m_id) {
        case 0x20:
        case 0x1f:
            return 1;
        }
    }
    return result;
}

int ILobbyChara::IsTalking() { return m_action630.m_id >= 0xb4 && m_action630.m_id <= 0xb5; }

int ILobbyChara::CanFly() const { return ~(m_flags3c8 >> 12) & 1; }

int ILobbyChara::sub_140488e30() const {
    if (m_unk3a0 == 3 || m_unk3a0 == 4) {
        return m_unk5b8;
    } else {
        return 1;
    }
}

int ILobbyChara::IsOnCurrentMap() {
    if (sub_140489100() != 0) {
        return 1;
    }
    CMapAdaptor* map = CMapAdaptor::GetInstance();
    return *GetUnk1c() == map->sub_1403b2b70();
}

int ILobbyChara::sub_140488f00() {
    if (m_data510 != nullptr && sub_1404a58e0(m_data510->m_id) != 0) {
        return 1;
    }
    return 0;
}

int ILobbyChara::IsLandAction(int action) const {
    switch (action) {
    case 0x11:
    case 0x12:
    case 0x19:
        return 1;
    }
    return 0;
}

int ILobbyChara::IsLanding() const { return IsLandAction(m_action630.m_id); }

int ILobbyChara::sub_140488f70() { return static_cast<unsigned int>(m_action630.m_id) <= 1; }

int ILobbyChara::sub_140488f80(float height) {
    switch (m_unk39c) {
    case 1:
    case 3:
        if (m_follow608 == nullptr) {
            break;
        }
    default:
        if (m_ground5b0 != nullptr && m_ground5b0->m_unke0 != 0) {
            return 0;
        }
        break;
    }
    if (GetHeightAboveGround() >= height) {
        return 1;
    }
    return 0;
}

int ILobbyChara::IsNearGround(float height) {
    if (!IsAirborne() || (GetGroundKind() & GROUND_NO_LANDING) != 0) {
        return 0;
    }
    if (height < 0.0f) {
        height = dat_14109f2b0;
    }
    return sub_140488f80(height) == 0;
}

int ILobbyChara::sub_140489040() const { return m_unk3a0 == 1; }

int ILobbyChara::IsJumpAction(int action) const { return action >= 0xf && action <= 0x12; }

int ILobbyChara::IsJumping() const { return IsJumpAction(m_action630.m_id); }

int ILobbyChara::sub_140489080() { return static_cast<unsigned int>(m_unk39c) <= 1; }

int ILobbyChara::IsWalkOnlyAction(int action) const { return action >= 0x16 && action <= 0x1c; }

int ILobbyChara::sub_1404890a0() {
    CLobbyCharaManager* manager = CLobbyCharaManager::GetInstance();
    if (m_data510 != nullptr && manager->sub_1404993e0(m_data510) != 0) {
        return 1;
    }
    return 0;
}

int ILobbyChara::HasFollowTarget() { return m_unk3a0 == 2; }

int ILobbyChara::sub_1404890f0() { return m_unk3a0 == 3; }

int ILobbyChara::sub_140489100() {
    int kind = m_unk39c;
    return kind == 2 || kind == 3;
}

int ILobbyChara::IsRideAction() const { return m_action630.m_id >= 0x20 && m_action630.m_id <= 0x32; }

int ILobbyChara::vf26() {
    CLobbyCharaManager* manager = CLobbyCharaManager::GetInstance();
    if (m_data510 != nullptr && m_data510->m_id == manager->sub_140498be0()) {
        return 1;
    }
    return 0;
}

int ILobbyChara::vf28() {
    CLobbyCharaManager* manager = CLobbyCharaManager::GetInstance();
    if (m_unk5a8 != nullptr && m_data510 != nullptr && m_data510->m_id == manager->sub_140498be0() && m_unk5a8->vf29() == 1) {
        return 1;
    }
    return 0;
}

int ILobbyChara::IsMuted() { return m_muted; }

int ILobbyChara::CanRise() {
    int map = *GetUnk1c();
    if (!(map >= 2 && map <= 12) && map != 16 && dat_1415880a0 == nullptr) {
        return 0;
    }
    return 1;
}

int ILobbyChara::sub_140489330() {
    switch (*GetUnk1c()) {
    case 2: case 3: case 4: case 6: case 7: case 8: case 9: case 10: case 11: case 12:
    case 16:
        return 1;
    }
    if (dat_1415880a0 != nullptr) {
        return 1;
    }
    return 0;
}

int ILobbyChara::sub_140489370() {
    switch (*GetUnk1c()) {
    case 5: case 10: case 11: case 12:
    case 16:
        return 1;
    }
    return 0;
}

int ILobbyChara::sub_1404893a0() {
    switch (*GetUnk1c()) {
    case 5: case 7: case 8: case 9: case 10: case 11: case 12:
    case 16:
        break;
    default:
        if (dat_1415880a0 == nullptr) {
            return 0;
        }
        break;
    }
    return 1;
}

int ILobbyChara::sub_1404893e0() const {
    if (m_unk3b0 == 3 || m_unk9c4 != 0 || IsAirborne()) {
        return 0;
    }
    int action = m_action630.m_id;
    if (action >= 0x102 && action <= 0x103) {
        return 0;
    }
    switch (action) {
    case 0x13: case 0x14: case 0x1a: case 0x1b: case 0x28: case 0x29: case 0x31: case 0x32: case 0x3a: case 0x3b:
        return 0;
    }
    if (m_state_id720 == 0x14) {
        return 0;
    }
    if ((m_flags3c8 & LOBBY_CHARA_WALK_ONLY) != 0 && action != 0x16) {
        return 0;
    }
    return 1;
}

int ILobbyChara::sub_1404894a0() const { return m_unk3b0 == 3; }

int ILobbyChara::HasMoved() const {
    if (m_unk3a0 != 2 || m_follow608 != nullptr) {
        return 1;
    }
    if (m_position7f0.x != m_position800.x || m_position7f0.y != m_position800.y || m_position7f0.z != m_position800.z ||
        m_position7f0.w != m_position800.w) {
        return 1;
    }
    return 0;
}

int ILobbyChara::IsInWater() {
    if (m_water974.sub_1404a6170(1) != 0) {
        return 1;
    }
    return m_ground5b0 != nullptr ? m_ground5b0->m_has_water : 0;
}

int ILobbyChara::sub_140489560() {
    if (CanRise() != 0 && sub_140489370() != 0 && sub_140489330() == 0) {
        return 0;
    }
    if (CheckGroundContact() == 0 || (GetGroundKind() & GROUND_NO_LANDING) == 0) {
        return 0;
    }
    if ((m_flags3c8 & LOBBY_CHARA_NO_AIR) == 0 && GetGroundKind() != GROUND_NO_LANDING) {
        return 0;
    }
    if (GetHeightAboveGround() < 0.2f) {
        return 1;
    }
    return 0;
}

void ILobbyChara::sub_1404899e0() {
    if (IsAirborne()) {
        m_flags3b4 &= ~LOBBY_CHARA_AIRBORNE;
        if ((m_flags3c8 & 1) != 0) {
            m_position7f0.y = GetGroundHeight();
        }
    }
}

void ILobbyChara::sub_14048c4a0() {
    if (!IsAirborne()) {
        m_flags3b4 |= 4;
    }
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
