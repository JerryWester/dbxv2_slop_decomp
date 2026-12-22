#include "XG/Heap.h"
#include <math.h>
#include "Game/Common/Chara.h"
#include "Game/Lobby/CMapAdaptor.h"
#include "Game/Lobby/CameraManager.h"
#include "Game/Lobby/CharaRide.h"
#include "Game/Battle/FpfMath.h"
#include "Game/Common/CharaAnimation.h"
#include "Game/Lobby/CharaStateShareBase.h"
#include "Game/Lobby/CharaStateUtil.h"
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

float sub_140278b90(float base, float angle);  // 0x140278b90 the turn of the angle nearest to base

namespace Lobby {

// XG::Game::Lobby::CResourceAdaptor, vtable 0x141082800. Only that it is created here is known.
class CResourceAdaptor : public CSingleton<CResourceAdaptor> {
public:
    CResourceAdaptor();  // 0x1403b3d80
};

// The effect system; Game/Lobby/VfxManager.h has the whole class but cannot be
// included next to CameraManager.h (both bring a CSingleton).
class VfxSystem1 {
public:
    void sub_1409640e0(const void* place, int arg2, int arg3);  // 0x1409640e0
    void sub_140964ea0(const void* place, int arg2, int arg3);  // 0x140964ea0
};

// Only the calls below are known. The instance getter and the first two
// accessors are folded with other classes.
class CLobbyCharaManager {
public:
    virtual void vf00();
    virtual void vf01();
    virtual int vf02();                           // GUESS: whether models may be created

    static CLobbyCharaManager* GetInstance();     // 0x1403bc240
    int sub_1401088e0();                          // 0x1401088e0 an id
    int sub_140498be0();                          // 0x140498be0 an id
    int sub_1404993e0(const ILobbyCharaData* data);  // 0x1404993e0
};

int sub_1404a58e0(int id);  // 0x1404a58e0

extern void* dat_1415880a0;        // with it all maps allow the same
extern VfxSystem1* g_vfx_sys1;      // dat_141568368
extern const float dat_14109f2b0;  // 1.0, default height for IsNearGround
extern const int dat_14109dbb8;    // -1
extern float dat_1414b8f78;        // limit of the pitch upward
extern float dat_1414b8f7c;        // and downward

namespace {

const long long GROUND_NO_LANDING = 0x10;  // in GetGroundKind
const float NO_WATER_HEIGHT = -9999.0f;
const float NO_LIMIT_HEIGHT = 99999.0f;
const int NO_RESOURCE = 0x3ff;

enum LobbyCharaBone {
    BONE_UPPER = 4,
    BONE_UPPER_OTHER = 1,
    BONE_LOWER = 0x18
};

const Eva::EmVector FORWARD_AXIS(0.0f, 0.0f, -1.0f, 1.0f);
const Eva::EmVector UP_AXIS(0.0f, 1.0f, 0.0f, 1.0f);

enum RootMotionFlag {  // CharaAnimation +0x48
    ROOT_MOTION_X = 1,
    ROOT_MOTION_Y = 2,
    ROOT_MOTION_Z = 4
};

}  // namespace

// The angle as the 16-bit binary angle it is stored as.
static inline float QuantizeAngle(float angle) {
    float scaled = angle * 10430.378f;
    float rounded = static_cast<float>(static_cast<int>(scaled >= 0.0f ? scaled + 0.5f : scaled - 0.49999994f));
    return static_cast<float>(static_cast<unsigned short>(static_cast<int>(rounded))) * 9.58738019e-05f;
}

// The map tests as 0x14048b900 expands them; the functions of the class below
// have the same maps. GUESS: names.
static inline int IsNoAirMap(int map) {
    switch (map) {
    case 2: case 3: case 4: case 6: case 7: case 8: case 9: case 10: case 11: case 12:
    case 16:
        return 1;
    }
    return dat_1415880a0 != nullptr;
}

static inline int IsNoDashMap(int map) {
    if ((map >= 2 && map <= 12) || map == 16) {
        return 1;
    }
    return dat_1415880a0 != nullptr;
}

static inline int IsNoJumpMap(int map) {
    switch (map) {
    case 5: case 10: case 11: case 12:
    case 16:
        return 1;
    }
    return 0;
}

static inline int IsNoRideMap(int map) {
    switch (map) {
    case 5: case 7: case 8: case 9: case 10: case 11: case 12:
    case 16:
        return 1;
    }
    return dat_1415880a0 != nullptr;
}

static inline float Smaller(float a, float b) { return a < b ? a : b; }
static inline float Larger(float a, float b) { return a > b ? a : b; }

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
        position.y -= m_unk890.y;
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

void ILobbyChara::sub_140489a30(int enabled) {
    m_unkbc0 = enabled;
    if (m_unkb24 != 0) {
        if (enabled != 0) {
            g_vfx_sys1->sub_1409640e0(&m_unkb30, m_unkbb0, m_unkbb4);
        } else {
            g_vfx_sys1->sub_140964ea0(&m_unkb30, m_unkbb0, m_unkbb4);
        }
    }
}

void ILobbyChara::sub_140489a70(int arg1, int arg2, int arg3, int arg4, int arg5) {
    m_unkadc = 1;
    m_unkae0 = arg1;
    m_unkae4 = arg2;
    m_unkae8 = arg3;
    m_unkaf4 = static_cast<float>(arg4);
    m_unkaf8 = static_cast<float>(arg4);
    m_unkafc = static_cast<float>(arg5);
    m_unkb00 = 0;
}

void ILobbyChara::sub_14048a490(const LobbyMoveStep* step, float elapsed) {
    if (step == nullptr) {
        return;
    }
    Eva::EmVector move(step->m_move[0], step->m_move[1], step->m_move[2], 0.0f);
    Eva::EmVector turn(step->m_unk18[0], step->m_unk18[1], step->m_unk18[2], 0.0f);
    float speed = 1.0f;
    if (m_state_id720 == LOBBY_STATE_RUN) {
        speed = IsAirborne() ? m_airSpeed410 : m_groundSpeed40c;
    } else if (m_state_id720 == LOBBY_STATE_JUMP) {
        speed = m_airSpeed410;
    } else if (m_state_id720 == LOBBY_STATE_FALL) {
        speed = m_airSpeed410;
    } else if (m_state_id720 == LOBBY_STATE_RISE) {
        speed = m_airSpeed410;
    } else if (m_state_id720 == LOBBY_STATE_BOOST_DASH) {
        speed = m_jumpSpeed420;
    }
    __m128 scaled = _mm_mul_ps(_mm_set1_ps(speed), move.v);
    Eva::EmVector velocity;
    _mm_store_ps(&velocity.x, scaled);
    if (m_follow608 != nullptr) {
        __m128 factor = _mm_set1_ps(m_follow608->sub_140494860());
        _mm_store_ps(&velocity.x, _mm_mul_ps(factor, scaled));
        scaled = velocity.v;
    }
    if ((m_flags3c8 & 0x100000) != 0) {
        _mm_store_ps(&velocity.x, _mm_mul_ps(_mm_set1_ps(3.0f), scaled));
    }
    sub_140489ad0(step->m_unk08, &velocity, &turn, elapsed);
}

void ILobbyChara::vf32() {
    if (m_ground5b0 != nullptr) {
        int update = 1;
        m_ground5b0->vf07();
        if ((m_unk39c == 0 || m_unk3a0 == 3 || m_follow608 != nullptr) && (m_flags3c8 & 5) != 0) {
            update = 0;
        }
        if (update != 0) {
            m_unk840 = m_position7f0;
            SetPosition(m_ground5b0->sub_1404b3940());
            m_unk840 = m_position7f0 - m_unk840 - sub_14048f360();
            sub_14048d710();
            Eva::EmVector turn = m_ground5b0->m_unkd0 - m_unk880;
            turn.v = _mm_mul_ps(turn.v, _mm_set1_ps(0.25f));
            m_unk880 = turn + m_unk880;
        } else {
            m_unk840 = Eva::EmMathConst::vZero;
            if (m_unk5a8 != nullptr) {
                Common::CharaAnimation* animation = m_unk5a8->vf104(-1);
                if (animation != nullptr && (animation->m_play.flags & (ROOT_MOTION_X | ROOT_MOTION_Y | ROOT_MOTION_Z)) != 0) {
                    _mm_store_ps(&m_position7f0.x, (sub_14048f360() + m_position7f0).v);
                    float height = GetGroundHeight();
                    if (height > m_position7f0.y) {
                        m_position7f0.y = height;
                    }
                }
            }
            m_ground5b0->sub_1404b4a50(m_position7f0);
        }
    } else if (m_unk5a8 != nullptr) {
        Common::CharaAnimation* animation = m_unk5a8->vf104(-1);
        if (animation != nullptr && (animation->m_play.flags & (ROOT_MOTION_X | ROOT_MOTION_Y | ROOT_MOTION_Z)) != 0) {
            m_position7f0 = sub_14048f360() + m_position7f0;
        }
    }
    sub_140486170();
    sub_14048ed60();
    sub_1404ab0b0(&m_position7f0);
}

void ILobbyChara::sub_14048b1d0(const LobbyCharaUnkb30& place, int arg2, int arg3, int arg4) {
    m_unkb20 = 1;
    m_unkb30 = place;
    m_unkbb0 = arg2;
    m_unkbb4 = arg3;
    m_unkbb8 = arg4;
}

void ILobbyChara::sub_14048b250() { m_unka94 = 1; }

void ILobbyChara::sub_14048b260() { m_unk9b8 = dat_14109dbb8; }

void ILobbyChara::sub_14048b270() {
    if (m_ground5b0 != nullptr) {
        m_ground5b0->sub_1404b4a00(m_unkb04);
    }
}

void ILobbyChara::vf21() {
    sub_14048c2c0(0);
    if (m_unk5c0 != nullptr) {
        m_unk5c0->sub_1404a1df0();
        m_unk5c0->sub_1404a1e30();
    }
    sub_1404899e0();
    if (m_states728[m_state_id720] != nullptr) {
        m_unkab4 = 0;
        if (sub_140489080() != 0) {
            m_stateChangesab0++;
        }
        m_states728[m_state_id720]->vf02();
        m_unk724 = m_state_id720;
        m_state_id720 = LOBBY_STATE_NONE;
        m_states728[LOBBY_STATE_NONE]->vf01();
    }
    sub_1404871e0(0);
    if (m_unk5f8 != nullptr) {
        m_unk5f8->sub_140102800();
    }
    if (m_ground5b0 != nullptr) {
        m_flags3c8 |= 1;
        m_ground5b0->sub_1404b4960();
        m_ground5b0->vf05();
    }
    sub_14048f6b0();
    m_yaw910 = 0.0f;
    m_targetYaw914 = 0.0f;
    m_angle918 = 0.0f;
    m_angle91c = 0.0f;
    m_roll920 = 0.0f;
    m_unk924 = 0.0f;
    m_unk928 = 0.0f;
    m_forward930.Set(0.0f, 0.0f, -1.0f, 0.0f);
    m_unk940 = 0.5f;
    m_unk944 = 0.0f;
    m_unk960.Set(0.0f, 0.0f, -1.0f, 0.0f);
    if (m_unk5a8 != nullptr) {
        m_unk5a8->vf95(Eva::EmMathConst::qIdentity);
    }
    m_unk970 = 0;
    m_water974.sub_14037b250();
    m_unk9bc = 0;
}

void ILobbyChara::vf22() {
    m_velocity810 = Eva::EmMathConst::vZero;
    m_accel820 = Eva::EmMathConst::vZero;
    m_unk830 = Eva::EmMathConst::vZero;
    m_unk840 = Eva::EmMathConst::vZero;
    m_unk850 = Eva::EmMathConst::vZero;
    m_unk860 = Eva::EmMathConst::vZero;
    m_unk870 = Eva::EmMathConst::vZero;
    m_unk880 = Eva::EmMathConst::vUp;
    m_unk890 = Eva::EmMathConst::vZero;
    m_unk8a0 = Eva::EmMathConst::vZero;
    m_unk8b0 = 0;
    m_unk8b4 = 0;
    m_unk8c0 = Eva::EmMathConst::vZero;
    m_unk8d0 = 0;
    m_unk8d4 = 0;
    m_unk8d8 = 0;
    m_unk8dc = -1;
    m_unk950 = Eva::EmMathConst::vW;
}

void ILobbyChara::vf09(int muted) {
    m_unk5c0->sub_1404a1cd0(muted);
    m_muted = muted;
}

void ILobbyChara::sub_14048b8f0(float value) { m_unk6c0 = value; }

void ILobbyChara::sub_14048b900() {
    sub_140385160();
    if (m_unk39c != 0) {
        SetFlag3c8(LOBBY_CHARA_NO_AIR, IsNoAirMap(*GetUnk1c()));
        SetFlag3c8(LOBBY_CHARA_NO_DASH, IsNoDashMap(*GetUnk1c()));
        SetFlag3c8(LOBBY_CHARA_NO_JUMP, IsNoJumpMap(*GetUnk1c()));
        SetFlag3c8(LOBBY_CHARA_NO_RIDE_MAP, IsNoRideMap(*GetUnk1c()));
    }
}

void ILobbyChara::sub_14048ba40(int arg1, const int& arg2, const int& arg3, float arg4, const Eva::EmVector& arg5, int copy) {
    m_unk9d0.m_unk00 = 0;
    m_unk9d0.m_unk0c = arg1;
    m_unk9d0.m_unk10 = arg2;
    m_unk9d0.m_unk14 = arg3;
    m_unk9d0.m_unk08 = arg4;
    m_unk9d0.m_unk20 = arg5;
    if (copy != 0) {
        m_unka10 = m_unk9d0;
    }
}

void ILobbyChara::sub_14048bf00(int arg) { SetFlag3c8(0x200000, arg); }

void ILobbyChara::sub_14048bf30(int value) { m_unkb14 = value; }

void ILobbyChara::sub_14048bf40(int value) { m_unk5b8 = value; }

void ILobbyChara::sub_14048bf50(int value) { m_unk9b8 = value; }

void ILobbyChara::sub_14048bf60(int value) { m_unkb18 = value; }

void ILobbyChara::sub_14048bf70(const Eva::EmVector& direction, int arg) {
    Eva::EmVector flat = direction;
    flat.y = 0.0f;
    if (flat.x * flat.x + flat.z * flat.z != 0.0f) {
        float yaw = QuantizeAngle(atan2f(-flat.x, -flat.z));
        m_yaw910 = QuantizeAngle(m_yaw910);
        m_targetYaw914 = sub_140278b90(m_yaw910, yaw);
        Eva::EmVector& forward = m_forward930;
        forward = flat;
        float x = forward.x;
        float y = forward.y;
        float z = forward.z;
        float length = sqrtf(y * y + x * x + z * z);
        if (length != 0.0f) {
            forward.v = _mm_mul_ps(_mm_set1_ps(1.0f / length), forward.v);
        }
        if (arg != 0) {
            m_yaw910 = m_targetYaw914;
        }
    }
}

void ILobbyChara::sub_14048c0f0(float yaw, int arg) {
    float s = sinf(yaw);
    float c = cosf(yaw);
    const Eva::EmMatrix& identity = Eva::EmMathConst::mIdentity;
    Eva::EmMatrix m;
    m.Row(0) = identity.Row(0);
    m.Row(1) = identity.Row(1);
    m.Row(2) = identity.Row(2);
    m.Row(3) = identity.Row(3);
    m.m[0][0] = c;
    m.m[0][2] = -s;
    m.m[2][0] = s;
    m.m[2][2] = c;
    Eva::EmVector direction;
    direction.v = _mm_add_ps(_mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(FORWARD_AXIS.y), m.r[1]),
                                                   _mm_mul_ps(_mm_set1_ps(FORWARD_AXIS.x), m.r[0])),
                                        _mm_mul_ps(_mm_set1_ps(FORWARD_AXIS.z), m.r[2])),
                             m.r[3]);
    sub_14048bf70(direction, arg);
}

void ILobbyChara::sub_14048c1c0(const Eva::EmVector& position) {
    SetPosition(position);
    if (m_ground5b0 != nullptr) {
        m_ground5b0->sub_1404b4a50(m_position7f0);
    }
    m_position800 = m_position7f0;
    m_unk830 = Eva::EmMathConst::vZero;
    if (m_unk5a8 != nullptr) {
        m_unk5a8->vf137();
    }
    MarkRideMoving(this);
    sub_1404ab0b0(&position);
}

void ILobbyChara::sub_14048c280(int id) { m_unkb0c = m_unk3a0 == 3 ? id + 10000 : id; }

void ILobbyChara::sub_14048c2a0() {
    if (m_ground5b0 != nullptr) {
        m_ground5b0->sub_1404b4a00(NO_LIMIT_HEIGHT);
    }
}

void ILobbyChara::sub_14048c2c0(int enabled) {
    if (enabled != 0) {
        if ((m_flags3c8 & LOBBY_CHARA_NO_CAMERA_STICK) != 0) {
            m_flags3c8 = (m_flags3c8 & ~LOBBY_CHARA_NO_CAMERA_STICK) | 0x20;
            if (m_command628 != nullptr) {
                m_command628->SetEnabled(1);
            }
        }
    } else if ((m_flags3c8 & LOBBY_CHARA_NO_CAMERA_STICK) == 0) {
        m_flags3c8 |= 0x30;
        if (m_command628 != nullptr) {
            m_command628->SetEnabled(0);
            m_command628->ClearInput();
        }
    }
}

void ILobbyChara::sub_14048c340(int enabled) {
    if (enabled != 0) {
        if ((m_flags3c8 & LOBBY_CHARA_NO_CAMERA_STICK) != 0) {
            m_flags3c8 &= ~LOBBY_CHARA_NO_CAMERA_STICK;
            if (m_command628 != nullptr) {
                m_command628->SetEnabled(1);
            }
            m_unk7e0 = 1;
            m_unk7e4 = 0;
        }
    } else if ((m_flags3c8 & LOBBY_CHARA_NO_CAMERA_STICK) == 0) {
        m_flags3c8 |= LOBBY_CHARA_NO_CAMERA_STICK;
        if (m_command628 != nullptr) {
            m_command628->SetEnabled(0);
            m_command628->ClearInput();
        }
    }
}

void ILobbyChara::sub_14048c3d0(int enabled) {
    if (m_ground5b0 != nullptr) {
        if (enabled != 0) {
            if (m_unk5a8 != nullptr) {
                m_unk5a8->vf59(Eva::EmVector(m_position7f0));
            }
            m_ground5b0->sub_1404b4a50(m_position7f0);
            m_ground5b0->sub_1404b36f0();
        } else {
            m_ground5b0->sub_1404b4960();
        }
    }
    sub_1404ab0c0(enabled);
}

void ILobbyChara::sub_14048c460(int value) { m_unka90 = value; }

void ILobbyChara::SetDirection(const Eva::EmVector* forward, const Eva::EmVector* up) {
    m_unk950 = *forward;
    m_unk960 = *up;
}

void ILobbyChara::sub_14048c490(int arg1, int arg2, int arg3) { m_unk988.sub_14010b3a0(arg1, arg2, arg3); }

void ILobbyChara::sub_14048c4a0() {
    if (!IsAirborne()) {
        m_flags3b4 |= 4;
    }
}


void ILobbyChara::vf45() {
    m_unk450 = m_unk440;
    m_unk440 = m_position7f0;
    m_unk460 = GetPosition();
    Eva::EmVector position = GetPosition();
    position.y += m_unk424;
    m_unk470 = position;
    m_unk480 = m_forward930;
    Battle::SetRotationFromAngles(&m_unk490, m_angle918, m_yaw910, m_roll920);
    m_unk4d0 = m_flags3b4;
    m_unk4d4 = m_action630.m_id;
    m_unk4d8 = m_state_id720;
    m_unk4dc = static_cast<float>(m_action630.m_frame64 >> 16) + static_cast<float>(m_action630.m_frame64 & 0xffff) * (1.0f / 65536.0f);
    if ((m_unk4d0 & LOBBY_CHARA_AIRBORNE) == 0) {
        m_unk4f0 = m_unk440;
        m_unk500 = m_forward930;
    }
}

void ILobbyChara::vf33() {
    Common::IChara* model = m_unk5a8;
    if (model != nullptr && model->vf138() != 0) {
        model->vf06();
    }
}

void ILobbyChara::sub_14048f1f0() {
    for (int i = 0; i < 23; i++) {
        if (m_states728[i] != nullptr) {
            delete m_states728[i];
            m_states728[i] = nullptr;
        }
        m_states728[i] = vf49(i);
    }
}

Eva::EmVector ILobbyChara::sub_14048f360() {
    if (m_unk5a8 == nullptr) {
        return Eva::EmMathConst::vZero;
    }
    switch (m_unkab8) {
    case 1:
    case 2:
        return Eva::EmMathConst::vZero;
    }
    Eva::EmVector move = m_unk830;
    Common::CharaAnimation* animation = m_unk5a8->vf104(-1);
    if (animation != nullptr) {
        int flags = animation->m_play.flags;
        if ((flags & ROOT_MOTION_X) == 0) {
            move.x = 0.0f;
        }
        if ((flags & ROOT_MOTION_Y) == 0) {
            move.y = 0.0f;
        }
        if ((flags & ROOT_MOTION_Z) == 0) {
            move.z = 0.0f;
        }
    }
    Eva::EmMatrix rotation;
    Battle::SetRotationFromAngles(&rotation, m_angle918, m_yaw910, m_roll920);
    const Eva::EmMatrix& identity = Eva::EmMathConst::mIdentity;
    Eva::EmMatrix m;
    m.Row(0) = identity.Row(0);
    m.Row(1) = identity.Row(1);
    m.Row(2) = identity.Row(2);
    m.Row(3) = identity.Row(3);
    m.m[3][0] = move.x;
    m.m[3][1] = move.y;
    m.m[3][2] = move.z;
    Battle::PostMultiplyMatrix(&m, &rotation);
    m.m[3][3] = 0.0f;
    return m.Row(3);
}

int ILobbyChara::sub_14048f4e0() {
    if (m_ground5b0 == nullptr) {
        return 0;
    }
    return m_ground5b0->sub_1400443b0();
}

int ILobbyChara::vf17() {
    if (CMapAdaptor::HasInstance() && IsOnCurrentMap() != 0 && m_unk5a8 != nullptr) {
        return 1;
    }
    return 0;
}

void ILobbyChara::sub_14048f540(int arg1, const Eva::EmVector& position) {
    Eva::EmVector place = Eva::EmMathConst::vW + position;
    place.y += 0.01f;
    sub_14048c1c0(place);
    m_velocity810 = Eva::EmMathConst::vZero;
    m_accel820 = Eva::EmMathConst::vZero;
}

void ILobbyChara::sub_14048f660() {
    if (m_unk5a8 == nullptr) {
        if (m_unk520 != NO_RESOURCE) {
            sub_140487f90()->sub_140416cc0();
        }
        m_unk518 = nullptr;
        sub_1404aae00();
        m_unk3b0 = 0;
    }
}

void ILobbyChara::sub_14048f6b0() {
    m_position7f0 = Eva::EmMathConst::vW;
    m_position800 = Eva::EmMathConst::vW;
    m_velocity810 = Eva::EmMathConst::vZero;
    m_accel820 = Eva::EmMathConst::vZero;
    m_unk830 = Eva::EmMathConst::vZero;
    m_unk840 = Eva::EmMathConst::vZero;
    m_unk850 = Eva::EmMathConst::vZero;
    m_unk860 = Eva::EmMathConst::vZero;
    m_unk870 = Eva::EmMathConst::vZero;
    m_unk880 = Eva::EmMathConst::vUp;
    m_unk890 = Eva::EmMathConst::vZero;
    m_unk8a0 = Eva::EmMathConst::vZero;
    m_unk8b0 = 0;
    m_unk8b4 = 0;
    m_unk8c0 = Eva::EmMathConst::vZero;
    m_unk8d0 = 0;
    m_unk8d4 = 0;
    m_unk8d8 = 0;
    m_unk8dc = -1;
    m_unk950 = Eva::EmMathConst::vW;
}

void ILobbyChara::sub_14048f810() {
    m_angle918 = 0.0f;
    m_angle91c = 0.0f;
}

void ILobbyChara::sub_14048f820(float value) {
    m_angle91c = QuantizeAngle(value);
    if (m_angle91c <= 3.14159274f) {
        m_angle91c = Smaller(m_angle91c, dat_1414b8f78);
    } else {
        m_angle91c = Larger(m_angle91c, dat_1414b8f7c);
    }
    m_angle91c = sub_140278b90(m_angle918, m_angle91c);
}

void ILobbyChara::sub_14048f8c0() {
    m_action630.sub_140491f90(&LobbyCharaAction::sub_1404920f0);
    m_action630.sub_140491f90(&LobbyCharaAction::sub_140492000);
    m_action630.sub_140491f90(&LobbyCharaAction::sub_140492340);
    m_action630.sub_140491f90(&LobbyCharaAction::sub_1404938a0);
    m_action630.sub_140491f90(&LobbyCharaAction::sub_140493770);
    m_action630.sub_140491f90(&LobbyCharaAction::sub_140493da0);
}

void ILobbyChara::sub_14048fbb0(float seconds) {
    m_unk3d8 = m_unk3d4;
    m_unk3d4 = static_cast<unsigned int>(seconds * 60.0f * 65536.0f);
}

void ILobbyChara::sub_14048fbd0(float value) {
    m_unk3d0 = m_unk3cc;
    m_unk3cc = value;
}

void ILobbyChara::sub_14048fbf0() {
    CResourceAdaptor::GetInstance();
    if (m_unk518 != nullptr && m_unk5a8 == nullptr && sub_140488e30() != 0 && CLobbyCharaManager::GetInstance()->vf02() != 0) {
        sub_140486300();
        m_unk3b0 = 2;
        vf20();
        if (m_costume534 >= 0) {
            m_unk5a8->vf58(m_costume534, 0, 0.0f);
        }
        sub_1404aa550();
        m_flags3b4 |= 0x20000;
    }
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
