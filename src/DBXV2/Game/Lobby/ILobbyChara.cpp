#include "XG/DateTime.h"
#include "XG/Heap.h"
#include <math.h>
#include <string.h>
#include "Eva/EmModel.h"
#include "Eva/Skeleton.h"
#include "Game/Common/Chara.h"
#include "Game/Lobby/CMapAdaptor.h"
#include "Game/Lobby/CameraManager.h"
#include "Game/Lobby/CharaRide.h"
#include "Game/Battle/FpfMath.h"
#include "Game/Common/CharaAnimation.h"
#include "Game/Common/FrameTiming.h"
#include "Game/Common/System/RenderSettings.h"
#include "Game/Lobby/CharaStateShareBase.h"
#include "Game/Lobby/CharaStateUtil.h"
#include "Game/Lobby/Command.h"
#include "Game/Lobby/ILobbyChara.h"
#include "Game/Lobby/LobbyMoveStep.h"

// Accessors and small tests of the lobby character. Most names are GUESSES. The
// numbers in the map tests are map ids (ILobbyObject +0x1c), those of the
// action tests are the ids of PlayAction.

int MobIsZero(const XG::Eva::EmVector* v);  // 0x1400d0e90

namespace XG {
namespace Game {
namespace Battle {
void SetRotationFromAngles(Eva::EmMatrix* out, float pitch, float yaw, float roll);  // 0x1400d9ba0
void MatrixFromQuat(Eva::EmMatrix* out, const Eva::EmQuat* q);  // 0x140096e50
float SnapAngle(float angle);                                    // 0x1400c6980
}

void sub_140077b90(Eva::EmMatrix* out, const Eva::EmMatrix* matrix, float s, float c);  // 0x140077b90 turns about y
void sub_140079ff0(Eva::EmMatrix* matrix, const Eva::EmVector* offset);                  // 0x140079ff0 moves along the rows
void sub_140096fa0(Eva::EmQuat* out, const Eva::EmVector* from, const Eva::EmVector* to);  // 0x140096fa0 the turn between two directions
int sub_1402900c0(int chara);  // 0x1402900c0 nonzero for created characters
int sub_1402900d0(int chara);  // 0x1402900d0
float sub_140278b90(float base, float angle);  // 0x140278b90 the turn of the angle nearest to base

namespace Lobby {

void sub_1404a5130(const Eva::EmVector* rotation, float* pitch, float* yaw);  // 0x1404a5130
int sub_1404a4bc0(const Eva::EmVector* move, const Eva::EmVector* normal);    // 0x1404a4bc0

// XG::Game::Lobby::CConfig. GUESS: the meaning of the members.
class CConfig : public CSingleton<CConfig> {
public:
    CConfig();  // 0x1403d0da0
    int sub_14029dfa0();                  // 0x14029dfa0 (folded) GUESS: whether models may be simplified
    float sub_1403d0e80(bool is_second);  // 0x1403d0e80 GUESS: where the second or third level begins

    unsigned char m_pad08[0x74];
    int m_unk7c;  // +0x7c whether characters outside of the view are left out
    int m_unk80;  // +0x80 and those behind the map
    unsigned char m_pad84[0x10];
    float m_unk94;  // +0x94 GUESS: players further away are hidden
    unsigned char m_pad98[0x54];
    int m_unkec;  // +0xec whether the level of detail is used
    unsigned char m_padf0[0x40];
};
static_assert(sizeof(CConfig) == 0x130, "CConfig size");

// XG::Game::Lobby::CLobbyObjNameView. Only the call below is known.
class CLobbyObjNameView : public CSingleton<CLobbyObjNameView> {
public:
    CLobbyObjNameView();  // 0x140403b00
    int sub_140404690();  // 0x140404690 an id

private:
    unsigned char m_pad08[0x4060];
};
static_assert(sizeof(CLobbyObjNameView) == 0x4068, "CLobbyObjNameView size");

// GUESS: what the global below points to; the data of the characters goes back to it.
class LobbyCharaDataPool {
public:
    void sub_1403c3940(void* entry);  // 0x1403c3940
};
extern LobbyCharaDataPool* dat_141588770;

CMapAdaptor* sub_1402f9d60();  // 0x1402f9d60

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
    void sub_140963930(void* owner, unsigned int mask, int arg3);  // 0x140963930 stops the effects of an owner
    void sub_140965080(const void* place, int arg2, int arg3, int arg4, int arg5, int arg6);  // 0x140965080 plays an effect
};

// Only the calls below are known. The instance getter and the first two
// accessors are folded with other classes.
class CLobbyCharaManager {
public:
    virtual void vf00();
    virtual void vf01();
    virtual int vf02();                           // GUESS: whether models may be created
    virtual void vf03();
    virtual void vf04();
    virtual void vf05();
    virtual int vf06(int arg);                    // 0x140498cc0 an id
    virtual void vf07();
    virtual void vf08();
    virtual void vf09();
    virtual void vf10();
    virtual ILobbyChara* vf11(int id);            // 0x140498bf0
    virtual void vf12();
    virtual void vf13(int id);                    // 0x140499720 removes a character

    static CLobbyCharaManager* GetInstance();     // 0x1403bc240
    int sub_1401088d0();                          // 0x1401088d0 an id
    int sub_1401088e0();                          // 0x1401088e0 an id
    int sub_140498be0();                          // 0x140498be0 an id
    int sub_140499360(const ILobbyCharaData* data);  // 0x140499360
    int sub_140499410();                          // 0x140499410 (folded)
    int sub_1404993b0(const int& id);             // 0x1404993b0
    int sub_1404993e0(const ILobbyCharaData* data);  // 0x1404993e0
    int sub_140499490(const ILobbyCharaData* data);  // 0x140499490
};

int sub_1404a58e0(int id);  // 0x1404a58e0
float sub_14004b940();      // 0x14004b940 (folded) the seconds since the last frame

extern void* dat_1415880a0;        // with it all maps allow the same
extern VfxSystem1* g_vfx_sys1;      // dat_141568368
extern const float dat_14109f2b0;  // 1.0, default height for IsNearGround
extern const int dat_14109dbb8;    // -1
extern const float dat_14109dbc0;  // 0.21
extern const float dat_14109dbc8;  // 0.5
extern const float dat_14109dbcc;  // 0.03125
extern const float dat_14109dbd0;  // 80000
extern const float dat_14109dbd4;  // 0.5
extern const float dat_14109dbe4;  // 12, the distance up to which a character is looked at
extern const float dat_14109dbe8;  // 0.45, how far it may be to the side
extern float dat_1414b8f74;        // 0.000174533
extern float dat_1414b9378;        // 0.95882
extern float dat_1414b8f78;        // limit of the pitch upward
extern float dat_1414b8f7c;        // and downward

// 0x1414b8f30, what vf20 starts with.
LobbyCharaParams dat_1414b8f30 = {0, 0, 0, 0, 0, 0, 0, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0.8f, 1.65f, 0.5f};

namespace {

const long long GROUND_NO_LANDING = 0x10;  // in GetGroundKind
const float NO_WATER_HEIGHT = -9999.0f;
const float NO_LIMIT_HEIGHT = 99999.0f;
const int NO_RESOURCE = 0x3ff;

// Frames in 16.16 fixed point, like Battle::MobStatusTime.
struct LobbyFrames {
    explicit LobbyFrames(float frames) : value(static_cast<int>(frames * 65536.0f)) {}
    int value;
};

enum LobbyCharaBone {
    BONE_UPPER = 4,
    BONE_UPPER_OTHER = 1,
    BONE_LOWER = 0x18
};

const Eva::EmVector FORWARD_AXIS(0.0f, 0.0f, -1.0f, 1.0f);
const Eva::EmVector UP_AXIS(0.0f, 1.0f, 0.0f, 1.0f);
const Eva::EmVector ORIGIN(0.0f, 0.0f, 0.0f, 1.0f);

enum RootMotionFlag {  // CharaAnimation +0x48
    ROOT_MOTION_X = 1,
    ROOT_MOTION_Y = 2,
    ROOT_MOTION_Z = 4
};

enum LobbyMoveKind {  // LobbyMoveStep +0x08; the low four bits are one of the first four
    MOVE_LOCAL = 1,     // along the axes of the character
    MOVE_WORLD = 2,
    MOVE_FORWARD = 4,   // along its direction
    MOVE_TO = 8,        // to a place
    MOVE_BY_STICK = 0x10,
    MOVE_TURN = 0x20,   // turns to where it moves
    MOVE_LEVEL = 0x80,  // clears the pitch
    MOVE_WHILE_RISING = 0x400,
    MOVE_WHILE_FALLING = 0x800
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

static inline void ResetRotation(ILobbyChara* chara) {
    chara->m_yaw910 = 0.0f;
    chara->m_targetYaw914 = 0.0f;
    chara->m_angle918 = 0.0f;
    chara->m_angle91c = 0.0f;
    chara->m_roll920 = 0.0f;
    chara->m_unk924 = 0.0f;
    chara->m_unk928 = 0.0f;
    chara->m_forward930.Set(0.0f, 0.0f, -1.0f, 0.0f);
    chara->m_unk940 = 0.5f;
    chara->m_unk944 = 0;
    chara->m_unk960.Set(0.0f, 0.0f, -1.0f, 0.0f);
    if (chara->m_unk5a8 != nullptr) {
        chara->m_unk5a8->vf95(Eva::EmMathConst::qIdentity);
    }
}

// The value in memory without its sign bit, as the states have it.
static inline float Abs(float value) {
    *reinterpret_cast<unsigned int*>(&value) &= 0x7fffffff;
    return value;
}

static inline float Dot(const Eva::EmVector& a, const Eva::EmVector& b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

static inline Eva::EmVector Cross(const Eva::EmVector& a, const Eva::EmVector& b) {
    return Eva::EmVector(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x, a.w);
}

static inline Eva::EmVector Normalize(const Eva::EmVector& v) {
    Eva::EmVector r = v;
    float length = Length(r);
    if (length != 0.0f) {
        r.v = _mm_mul_ps(r.v, _mm_set1_ps(1.0f / length));
    }
    return r;
}

static __forceinline Eva::EmVector Transform(const Eva::EmMatrix& m, const Eva::EmVector& v) {
    Eva::EmVector r;
    _mm_store_ps(&r.x, _mm_add_ps(_mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(v.x), m.r[0]), _mm_mul_ps(_mm_set1_ps(v.y), m.r[1])),
                                             _mm_mul_ps(_mm_set1_ps(v.z), m.r[2])),
                                  m.r[3]));
    return r;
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

static __forceinline void MultiplyRow(float* row, const Eva::EmMatrix& rhs) {
    _mm_store_ps(row, _mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(row[3]), rhs.r[3]), _mm_mul_ps(_mm_set1_ps(row[2]), rhs.r[2])),
                                 _mm_add_ps(_mm_mul_ps(_mm_set1_ps(row[0]), rhs.r[0]), _mm_mul_ps(_mm_set1_ps(row[1]), rhs.r[1]))));
}

// m = m * rhs
static __forceinline void Multiply(Eva::EmMatrix* m, const Eva::EmMatrix& rhs) {
    MultiplyRow(m->m[0], rhs);
    MultiplyRow(m->m[1], rhs);
    MultiplyRow(m->m[2], rhs);
    MultiplyRow(m->m[3], rhs);
}

// GUESS: name. The model stays at its height while these play.
static inline int IsActionWithoutHeight(int action) {
    switch (action) {
    case 3: case 4: case 5: case 7: case 8: case 9:
    case 0x15: case 0x16:
    case 0x1c: case 0x1d:
        return 1;
    }
    return 0;
}

static inline Eva::EmQuat TurnAboutX(float angle) {
    float s = sinf(angle * 0.5f);
    float c = cosf(angle * 0.5f);
    Eva::EmQuat q;
    q.v = _mm_setr_ps(s, 0.0f, 0.0f, c);
    return q;
}

static __forceinline Eva::EmMatrix RotationX(float angle) {
    float s = sinf(angle);
    float c = cosf(angle);
    Eva::EmMatrix m;
    m = Eva::EmMathConst::mIdentity;
    m.m[1][1] = c;
    m.m[1][2] = s;
    m.m[2][1] = -s;
    m.m[2][2] = c;
    return m;
}

static __forceinline Eva::EmMatrix RotationY(float angle) {
    float s = sinf(angle);
    float c = cosf(angle);
    Eva::EmMatrix m;
    m = Eva::EmMathConst::mIdentity;
    m.m[0][0] = c;
    m.m[0][2] = -s;
    m.m[2][0] = s;
    m.m[2][2] = c;
    return m;
}

inline LobbyCharaRecord::LobbyCharaRecord()
    : m_unk00(Eva::EmMathConst::vW),
      m_unk10(Eva::EmMathConst::vW),
      m_unk20(Eva::EmMathConst::vW),
      m_unk30(Eva::EmMathConst::vW),
      m_forward40(FORWARD_AXIS),
      m_rotation50(Eva::EmMathConst::mIdentity),
      m_flags90(0),
      m_action94(0),
      m_state98(0),
      m_frame9c(0.0f),
      m_unka0(0),
      m_unkb0(Eva::EmMathConst::vW),
      m_unkc0(FORWARD_AXIS) {}

static inline void GetLocalDateTime(DateTime& date) {
    _FILETIME now;
    GetTickTimeLocal(now);
    ConvertDateTime(now, date);
}

inline void LobbyCharaUnk9d0::Clear() {
    m_time00 = 0.0f;
    m_time04 = 0.0f;
    m_unk08 = 0.0f;
    m_unk0c = dat_14109dbb8;
    m_unk10 = 0;
    m_unk14 = 0;
    m_unk20 = Eva::EmMathConst::vZero;
    m_unk30 = 0;
}

__forceinline void ILobbyChara::LookAt(int id, const float& elapsed, const int& arg) {
    if (m_unk9d0.m_unk0c == id) {
        m_unk9d0.m_time00 += elapsed;
        m_unk9d0.m_time04 = 0.0f;
    } else {
        sub_14048ba40(id, 2, arg, 0.125f, Eva::EmMathConst::vZero, 0);
        m_unk9d0.m_time04 = 0.0f;
    }
}

__forceinline void ILobbyChara::LookAway(const float& elapsed) {
    if (m_unk9d0.m_unk0c != dat_14109dbb8) {
        m_unk9d0.m_time04 += elapsed;
        m_unk9d0.m_time00 += elapsed;
        if (m_unk9d0.m_time04 > 0.125f) {
            m_unk9d0.Restore(m_unka10);
        }
    }
}

void ILobbyChara::sub_140485ee0(const Eva::EmVector& place) { m_unk8e0.push_back(place); }

void ILobbyChara::sub_140485f10(const Eva::EmVector* offset) {
    Eva::EmMatrix m;
    const Eva::EmMatrix& identity = Eva::EmMathConst::mIdentity;
    m.Row(0) = identity.Row(0);
    m.Row(1) = identity.Row(1);
    m.Row(2) = identity.Row(2);
    m.Row(3) = identity.Row(3);
    Eva::EmMatrix rotation;
    Battle::SetRotationFromAngles(&rotation, m_angle918, m_yaw910, m_roll920);
    sub_140079ff0(&m, offset);
    Multiply(&m, rotation);
    sub_140079ff0(&m, &m_position7f0);
    _mm_store_ps(&m_position7f0.x, Transform(m, ORIGIN).v);
}

void ILobbyChara::vf47(int noInput) {
    m_flags3b4 &= ~0x2000;
    m_flags3c4 &= ~0x80;
    if (noInput == 0) {
        sub_14048c2c0(1);
        if (m_ground5b0 != nullptr) {
            m_flags3c8 &= ~1;
        }
    }
}

void ILobbyChara::sub_140486170() {
    if (m_unk5a8 == nullptr) {
        return;
    }
    Eva::EmVector offset = Eva::EmMathConst::vZero;
    if (IsRideAction() != 0) {
        if (m_ride610 != nullptr) {
            offset.y += m_ride610->GetParam4c();
        } else {
            offset.y += 0.2f;
        }
    }
    int id = m_unk380;
    if (CLobbyCharaManager::GetInstance()->sub_1404993b0(id) == 0) {
        int action = m_action630.m_id;
        if (action >= 0x3c) {
            m_unk900 = m_unk5a8->vf76();
        } else if (action <= 1 || IsActionWithoutHeight(action)) {
            m_unk900 = m_unk5a8->vf76();
            m_unk900.y = 0.0f;
        }
    }
    if (sub_140488bc0() != 0) {
        offset.y -= 0.25f;
    }
    Eva::EmVector position = m_position7f0;
    m_unk5a8->vf59(position + (offset - m_unk900));
}

int ILobbyChara::sub_140486690() {
    if ((m_flags3b4 & 0x20) != 0) {
        return 0;
    }
    int node = m_unk5a8->vf65(0);
    const Eva::Skeleton* skeleton = m_unk5a8->vf166();
    const Eva::Transform& transform = skeleton->GetNodeLocalTransform(node);
    float angle = 0.0f;
    sub_1404a5130(&transform.rotate, nullptr, &angle);
    if (!(Abs(angle) > dat_1414b8f74)) {
        m_flags3b4 |= 0x20;
        return 0;
    }
    Eva::EmMatrix m;
    m = skeleton->GetNodeGlobalMatrix(node);
    m.Row(3) = Eva::EmMathConst::vW;
    float s = sinf(m_targetYaw914);
    float c = cosf(m_targetYaw914);
    sub_140077b90(&m, &m, s, c);
    Eva::EmVector direction = RotateAxis(m, FORWARD_AXIS.v);
    sub_14048bf70(direction, 1);
    m_flags3b4 |= 0x20;
    return 1;
}

void ILobbyChara::vf30(float elapsed) {
    Common::IChara* model = m_unk5a8;
    if (model == nullptr) {
        return;
    }
    if (m_unk3a0 == 2 && m_follow608 == nullptr && vf34(0) == 0) {
        return;
    }
    elapsed *= m_action630.m_speed90;
    int node = model->vf65(0);
    m_action630.RunStep(&LobbyCharaAction::ApplyTimeScale);
    int mode = m_unkab8;
    Eva::EmVector old = model->vf166()->GetNodeLocalTransform(node).translate;
    Eva::EmMatrix rotation;
    Battle::SetRotationFromAngles(&rotation, 0.0f, m_yaw910, m_roll920);
    model->vf60(rotation);
    float pitch = m_unk944 != 0 ? 0.0f : m_angle918;
    model->vf95(TurnAboutX(pitch));
    sub_140486170();
    float step;
    if (mode == 2) {
        step = 0.0f;
    } else {
        model->vf02(elapsed);
        step = elapsed;
    }
    int changed = m_action630.Update(step);
    m_action630.UpdateRepeat();
    if (changed == 0) {
        const Battle::BacType00Animation* before = m_action630.m_animation70;
        m_action630.RunStep(&LobbyCharaAction::sub_140492ff0);
        if ((m_action630.m_flags08 & 4) != 0) {
            model->vf02(0.0f);
        }
        changed = 0;
        if (before != m_action630.m_animation70) {
            changed = 1;
            m_action630.sub_140494380();
        }
    }
    model->vf03(elapsed);
    const Eva::Transform& transform = model->vf166()->GetNodeLocalTransform(node);
    m_unk830 = changed != 0 ? Eva::EmMathConst::vZero : transform.translate - old;
    m_flags3b4 &= ~0x20;
    Common::System::RenderSettingDesc desc;
    Common::System::RenderSettings::GetDesc(desc);
    if (desc.unk0c > 0) {
        vf33();
    }
    if ((m_flags3b4 & 0x20000) != 0) {
        m_flags3b4 = (m_flags3b4 & ~0x20000) | 0x40000;
    }
}

int ILobbyChara::CheckGroundContact() {
    if (m_unk970 == 0 && m_position7f0.y - GetGroundHeight() > 0.2f) {
        return 0;
    }
    if (sub_140488f80(0.5f) != 0) {
        return 0;
    }
    if ((m_flags3b4 & 8) != 0) {
        return 0;
    }
    if ((m_flags3b4 & LOBBY_CHARA_OWN_VELOCITY) != 0 && m_velocity810.y > 0.0f) {
        return 0;
    }
    if ((m_unk850 - m_unk840).y > 1.1920929e-07f) {
        return 0;
    }
    return 1;
}

void ILobbyChara::PlayAction(int id, int force, int keepSounds) {
    if (id == -1) {
        return;
    }
    if (force == 0 && id == m_action630.m_id) {
        return;
    }
    if (m_unk5a8 == nullptr) {
        return;
    }
    if (force == 0 && (m_flags3c8 & LOBBY_CHARA_NO_CAMERA_STICK) != 0) {
        m_unk7e4 = id;
        return;
    }
    switch (m_action630.m_id) {
    case 0xb:
        if (m_unk5f8 != nullptr) {
            m_unk5f8->sub_140495c10();
        }
        break;
    case 0x20:
        if (m_ride610 != nullptr) {
            m_ride610->sub_1404a0080(0);
        }
        break;
    case 0x5d:
    case 0x61:
        g_vfx_sys1->sub_140963930(m_vfxOwner5e0, 0xffffffff, -1);
        break;
    }
    if (!(id >= 0xa && id <= 0xc)) {
        if (m_unk5f8 != nullptr) {
            m_unk5f8->sub_140495c10();
        }
    }
    if (!(id >= 0x20 && id <= 0x32)) {
        if (m_ride610 != nullptr && m_ride610->IsStarting() == 0) {
            m_ride610->sub_1404a0080(0);
        }
    }
    if (id >= 0x16 && id <= 0x1b) {
        if (m_unk618 != nullptr) {
            m_unk618->sub_140499ab0();
        }
        m_flags3c8 |= LOBBY_CHARA_WALK_ONLY;
        if (id != 0x18) {
            m_flags3c8 &= ~0x1180000;
        }
    }
    if (!(id >= 0x15 && id <= 0x1b)) {
        if (m_unk618 != nullptr) {
            m_unk618->sub_140499a50();
        }
        m_flags3c8 &= ~0x1a0000;
    }
    switch (m_action630.m_id) {
    case 0x19a:
    case 0x19b:
    case 0x19c:
    case 0x19d:
        g_vfx_sys1->sub_140963930(m_vfxOwner5c8, 0xffffffff, -1);
        break;
    }
    m_unk5a8->vf83(1.0f);
    m_unk8d8 = 0;
    if (id >= 0 && id <= 1) {
        m_unk8dc = -1;
    }
    if (!IsAirborne()) {
        sub_14048f820(0.0f);
        m_roll920 = 0.0f;
        m_unk924 = 0.0f;
    }
    m_unk940 = m_states728[m_state_id720]->vf05();
    m_unk928 = (m_flags3c8 & 0x10000) != 0 ? 0.0f : m_states728[m_state_id720]->vf06();
    m_unk944 = 0;
    if (keepSounds == 0 && m_unk5c0 != nullptr) {
        m_unk5c0->sub_1404a1df0();
        m_unk5c0->sub_1404a1e30();
    }
    unsigned int flags = m_flags3b4;
    m_flags3c4 &= ~1;
    m_flags3b4 &= 0xffffe037;
    if ((flags & 8) != 0) {
        sub_14048c4a0();
    }
    m_unk5a8->vf21(0xa, 0, 0.0f, 0);
    m_unk5a8->vf21(0xb, 0, 0.0f, 0);
    m_unk5a8->vf21(9, 0, 0.0f, 0);
    if ((m_flags3b4 & LOBBY_CHARA_ON_RIDE) == 0) {
        m_unk860 = Eva::EmMathConst::vZero;
        m_unk870 = Eva::EmMathConst::vZero;
    }
    m_unkadc.sub_1402a2290();
    if (m_unk600 != nullptr && m_unk600->m_unk08 != nullptr) {
        LobbyCharaUnk600::Item* item = *m_unk600->m_unk08;
        if (item != nullptr) {
            item->m_unk10 = 0;
        }
    }
    m_action630.Start(id);
    m_action630.m_speed90 = 1.0f;
    int turned = sub_140486690();
    if ((m_flags3b4 & LOBBY_CHARA_ON_RIDE) == 0) {
        if (m_unk724 != LOBBY_STATE_BOOST_DASH && m_state_id720 != LOBBY_STATE_SCRIPT) {
            m_targetYaw914 = Battle::SnapAngle(m_targetYaw914);
            m_yaw910 = m_targetYaw914;
        } else {
            sub_14048c0f0(m_yaw910, 1);
        }
        if (m_state_id720 == LOBBY_STATE_JUMP) {
            m_angle91c = Battle::SnapAngle(m_angle91c);
            m_angle918 = m_angle91c;
        }
    }
    m_unk830 = Eva::EmMathConst::vZero;
    m_action630.sub_140492ff0();
    if (turned != 0) {
        Common::CharaAnimation* animation = m_unk5a8->vf104(-1);
        if (animation != nullptr) {
            animation->m_blend7c = 1.0f;
        }
    }
    m_action630.CollectCancelRanges();
    m_action630.sub_140494380();
    m_action630.m_frame64 = -1;
    if (m_state_id720 >= LOBBY_STATE_RISE && m_state_id720 <= LOBBY_STATE_BOOST_DASH) {
        m_action630.sub_1404916b0(m_unk3d4);
    }
}

void ILobbyChara::sub_1404871e0(int force) {
    CLobbyCharaManager* manager = CLobbyCharaManager::GetInstance();
    int action = 0;
    int onGround = 0;
    if (!(m_data510 != nullptr && manager->sub_140499490(m_data510) != 0 && m_follow608 == nullptr)) {
        if (IsAirborne()) {
            if (sub_140488f80(dat_14109dbc0) == 0) {
                onGround = 1;
                sub_1404899e0();
            }
        } else {
            if (sub_140488f80(dat_14109dbc8) != 0) {
                sub_14048c4a0();
            } else {
                onGround = 1;
            }
        }
        if ((GetGroundKind() & GROUND_NO_LANDING) != 0) {
            onGround = 0;
            sub_14048c4a0();
        }
        if ((m_flags3c8 & LOBBY_CHARA_WALK_ONLY) != 0) {
            action = 0x16;
        } else {
            action = onGround == 0;
        }
    }
    PlayAction(action, force, 0);
}

void ILobbyChara::sub_140487330(int state) {
    if (state < 0) {
        return;
    }
    if (state != LOBBY_STATE_NONE && state != LOBBY_STATE_SCRIPT && (m_flags3c8 & LOBBY_CHARA_NO_CAMERA_STICK) != 0) {
        m_unk7e0 = state;
        return;
    }
    if (m_states728[m_state_id720] != nullptr) {
        m_unkab4 = 0;
        if (sub_140489080() != 0) {
            m_stateChangesab0++;
        }
        m_states728[m_state_id720]->vf02();
        m_unk724 = m_state_id720;
        m_state_id720 = state;
        m_states728[state]->vf01();
    }
}

void ILobbyChara::sub_1404873d0() {
    Command* command;
    if (m_command628 == nullptr) {
        command = XG_NEW Command(m_unk620);
    } else {
        m_command628->Reset();
        command = m_command628;
    }
    m_command628 = command;
    if (m_command628 != nullptr) {
        m_command628->SetOwner(this);
    }
}

void ILobbyChara::vf24(const Eva::EmVector& position) {
    LobbyMapView* map = CMapAdaptor::GetInstance()->sub_1403b2c30();
    if (map == nullptr) {
        return;
    }
    if (m_ground5b0 != nullptr && (m_flags3c8 & 8) != 0) {
        vf25();
        m_flags3c8 &= ~8;
    }
    if (m_ground5b0 == nullptr) {
        SetPosition(position);
        m_ground5b0 = XG_NEW PhysChar(map->m_world70, this, 0);
        if (m_ground5b0 != nullptr) {
            m_unkb04 = m_ground5b0->m_unk90;
        }
        if (sub_140489100() != 0) {
            m_unkb04 = dat_14109dbcc;
            m_ground5b0->sub_1404b4a00(m_unkb04);
        }
        switch (m_unk39c) {
        case 1:
        case 3:
            if (m_follow608 != nullptr) {
                m_unkb04 = dat_14109dbd0;
                m_ground5b0->sub_1404b4a00(m_unkb04);
            } else {
                m_flags3c8 |= LOBBY_CHARA_TELEPORT;
                m_flags3b4 |= LOBBY_CHARA_SCRIPT;
            }
            break;
        }
    }
}

void ILobbyChara::vf25() {
    if (m_ground5b0 != nullptr) {
        delete m_ground5b0;
        m_ground5b0 = nullptr;
    }
}

void ILobbyChara::vf35(Eva::EmDrawContext* context) {
    Common::IChara* model = m_unk5a8;
    if (model != nullptr && vf34(1) != 0 && sub_140488d90() == 0) {
        model->vf09(context);
    }
}

void ILobbyChara::vf40(Eva::EmDrawContext* context) {
    Common::IChara* model = m_unk5a8;
    if (model != nullptr && vf34(1) != 0 && sub_140488d90() == 0) {
        model->vf14(context);
    }
}

void ILobbyChara::vf39(Eva::EmDrawContext* context) {
    Common::IChara* model = m_unk5a8;
    if (model != nullptr && vf34(1) != 0 && sub_140488d90() == 0) {
        model->vf13(context);
    }
}

void ILobbyChara::vf36(Eva::EmDrawContext* context) {
    Common::IChara* model = m_unk5a8;
    if (model != nullptr && vf34(0) != 0 && sub_140488d90() == 0) {
        model->vf11(context);
    }
}

void ILobbyChara::vf37(Eva::EmDrawContext* context) {
    Common::System::RenderSettingDesc desc;
    Common::System::RenderSettings::GetDesc(desc);
    if (desc.unk0c > 0) {
        Common::IChara* model = m_unk5a8;
        if (model != nullptr && vf34(0) != 0 && sub_140488d90() == 0) {
            model->vf10(context);
        }
    }
}

void ILobbyChara::vf38(Eva::EmDrawContext* context) {
    Common::IChara* model = m_unk5a8;
    if (model != nullptr && vf34(0) != 0 && sub_140488d90() == 0) {
        model->vf12(context);
    }
}

void ILobbyChara::vf42(Eva::EmDrawContext* context) {
    Common::IChara* model = m_unk5a8;
    if (model != nullptr && vf34(1) != 0 && sub_140488d90() == 0) {
        model->vf16(context);
    }
}

void ILobbyChara::vf44(Eva::EmDrawContext* context) {
    Common::IChara* model = m_unk5a8;
    if (model != nullptr && vf34(1) != 0 && sub_140488d90() == 0) {
        model->vf18(context);
    }
}

void ILobbyChara::vf43(Eva::EmDrawContext* context) {
    Common::IChara* model = m_unk5a8;
    if (model != nullptr && vf34(1) != 0 && sub_140488d90() == 0) {
        model->vf17(context);
    }
}

void ILobbyChara::vf41(Eva::EmDrawContext* context) {
    Common::IChara* model = m_unk5a8;
    if (model != nullptr && vf34(1) != 0 && sub_140488d90() == 0) {
        model->vf15(context);
    }
}

void ILobbyChara::vf19() {
    sub_1404aa5d0();
    vf51();
    sub_14048f660();
    if (m_data510 != nullptr) {
        dat_141588770->sub_1403c3940(&m_data510->m_unk90);
        m_data510 = nullptr;
    }
    if (m_command628 != nullptr) {
        delete m_command628;
        m_command628 = nullptr;
    }
    if (m_unk620 != nullptr) {
        delete m_unk620;
        m_unk620 = nullptr;
    }
    LobbyMapView* map = CMapAdaptor::GetInstance()->sub_1403b2c30();
    if (map != nullptr) {
        if (m_unk5a8 != nullptr) {
            m_unk5a8->vf35(map->m_world70);
        }
    } else if (m_unk5a8 != nullptr) {
        m_unk5a8->vf51(0, 0.0f);
    }
    m_unk8e0.clear();
    if (m_unk5a8 != nullptr) {
        delete m_unk5a8;
        m_unk5a8 = nullptr;
    }
    vf25();
    if (m_unk5c0 != nullptr) {
        delete m_unk5c0;
        m_unk5c0 = nullptr;
    }
    if (m_unk618 != nullptr) {
        delete m_unk618;
        m_unk618 = nullptr;
    }
    if (m_ride610 != nullptr) {
        delete m_ride610;
        m_ride610 = nullptr;
    }
    if (m_unk5f8 != nullptr) {
        delete m_unk5f8;
        m_unk5f8 = nullptr;
    }
    if (m_unk600 != nullptr) {
        delete m_unk600;
        m_unk600 = nullptr;
    }
    if (m_follow608 != nullptr) {
        delete m_follow608;
        m_follow608 = nullptr;
    }
    for (int i = 0; i < 23; i++) {
        if (m_states728[i] != nullptr) {
            delete m_states728[i];
            m_states728[i] = nullptr;
        }
    }
    if (m_unk3a4 != -1) {
        CLobbyCharaManager::GetInstance()->vf13(m_unk3a4);
        m_unk3a4 = -1;
    }
    m_unka50 = nullptr;
    m_unk520 = NO_RESOURCE;
    m_unk528 = nullptr;
}

float ILobbyChara::sub_140487dd0() { return m_unk518->m_model08->m_unk44 + 0.15f; }

Eva::EmVector ILobbyChara::sub_140487df0() {
    Eva::EmVector position = GetPosition();
    position.y += m_unk424;
    return position;
}

int ILobbyChara::sub_140487e30(Eva::EmVector* out) {
    int result = 0;
    if ((m_flags3b4 & LOBBY_CHARA_ON_RIDE) != 0 && m_ride610->GetRideId() == RIDE_ID_OWN_ACTIONS) {
        *out = m_position7f0;
        out->y += 1.4f;
        return 1;
    }
    if (m_unk5a8 != nullptr) {
        int node = m_unk5a8->vf65(2);
        if (vf27() != 0) {
            node = m_unk5a8->vf65(1);
        }
        if (node >= 0) {
            result = 1;
            m_unk5a8->vf67(*out, node);
        }
        CLobbyCharaManager* manager = CLobbyCharaManager::GetInstance();
        if (m_data510 != nullptr && m_data510->m_id == manager->sub_1401088d0()) {
            out->y += 1.0f;
        } else if (sub_140488bc0() != 0) {
            out->y += 1.35f;
        }
    }
    if (result == 0) {
        *out = m_position7f0;
        out->y += 1.4f;
    }
    return result;
}

ILobbyCharaData* ILobbyChara::GetData() const {
    return m_data510;
}

const std::vector<Eva::EmVector>& ILobbyChara::sub_140488030() const {
    return m_unk8e0;
}

const Eva::EmVector* ILobbyChara::vf52() {
    return CameraManager::GetInstance()->sub_140251ed0();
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

LobbyCommandPad* ILobbyChara::sub_1404882f0() const { return m_unk620; }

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

int ILobbyChara::vf34(int arg) {
    Common::IChara* model = m_unk5a8;
    if (model == nullptr) {
        return 0;
    }
    if ((m_flags3c4 & 1) != 0) {
        return 0;
    }
    if ((m_flags3c4 & 0x80) != 0) {
        return 0;
    }
    if ((m_flags3c4 & 0x400) != 0) {
        return 0;
    }
    if (m_unk3b0 != 2 && m_unk3b0 != 3) {
        return 0;
    }
    if ((m_flags3c8 & 0x100) == 0) {
        if (m_unk39c != 0 && *sub_1404aabf0() == 0) {
            return 0;
        }
        if (m_unk3a0 == 3) {
            const CConfig* config = CConfig::GetInstance();
            const float* distance = sub_1404aaa90();
            if (*distance >= config->m_unk94) {
                return 0;
            }
            if ((m_flags3c8 & LOBBY_CHARA_NO_CAMERA_STICK) != 0) {
                return 0;
            }
        }
        if (arg != 0) {
            CLobbyCharaManager* manager = CLobbyCharaManager::GetInstance();
            int near_slot = m_data510 != nullptr && manager->sub_140499360(m_data510) != 0;
            if (model->vf108(CameraManager::GetInstance()->GetCamera(), 1.0f, 0, near_slot) != 0) {
                return 0;
            }
        }
    }
    return 1;
}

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
    m_unkadc.m_active00 = 1;
    m_unkadc.m_unk04 = arg1;
    m_unkadc.m_unk08 = arg2;
    m_unkadc.m_unk0c = arg3;
    m_unkadc.m_unk18 = static_cast<float>(arg4);
    m_unkadc.m_unk1c = static_cast<float>(arg4);
    m_unkadc.m_unk20 = static_cast<float>(arg5);
    m_unkadc.m_unk24 = 0;
}

void ILobbyChara::sub_140489ad0(int kind, const Eva::EmVector* move, const Eva::EmVector* accel, float elapsed) {
    int mode = m_unkab8;
    int turned = 0;
    if ((kind & MOVE_WHILE_RISING) != 0) {
        if (m_unk8d4 != 0) {
            return;
        }
        if (m_unk8d0 == 0) {
            if (m_command628->IsJumpPressed() != 0 || m_command628->IsRiseHeld() != 0) {
                m_unk8d0 = 1;
            }
        } else if (m_command628->IsRiseHeld() == 0) {
            m_unk8d0 = 0;
        }
        if (m_unk8d0 == 0) {
            return;
        }
    }
    if ((kind & MOVE_WHILE_FALLING) != 0) {
        if (m_unk8d0 != 0) {
            return;
        }
        if (m_unk8d4 == 0) {
            if (m_command628->IsFallPressed() != 0 || m_command628->IsFallHeld() != 0) {
                m_unk8d4 = 1;
            }
        } else if (m_command628->IsRiseHeld() == 0 && m_command628->IsFallHeld() == 0) {
            m_unk8d4 = 0;
        }
        if (m_unk8d4 == 0) {
            return;
        }
    }
    m_unk944 = kind & MOVE_LEVEL;
    if (m_unk944 != 0) {
        sub_14048f810();
    }
    if ((m_flags3b4 & 0x40) != 0) {
        kind &= ~MOVE_TURN;
    }
    int type = kind & 0xf;
    Command* command = m_command628;
    LobbyCommandPad* pad = m_unk620;
    Eva::EmVector stick = Eva::EmMathConst::vZero;
    if (command != nullptr && (kind & MOVE_BY_STICK) != 0) {
        stick = Eva::EmVector(command->GetMoveStick().x, command->GetMoveStick().y, 0.0f, 1.0f);
    }
    if (LengthSq(stick) < 0.1f || type != MOVE_FORWARD) {
        m_unk860 = Eva::EmMathConst::vZero;
        m_unk870 = Eva::EmMathConst::vZero;
    }
    Eva::EmVector old = m_position7f0;
    switch (type) {
    case MOVE_LOCAL: {
        float rate = elapsed * 60.0f;
        Eva::EmVector offset = Eva::EmMathConst::vZero + (Scale(rate, *move) + Scale(rate, Scale(rate, Scale(0.5f, *accel))));
        offset.w = 1.0f;
        sub_140485f10(&offset);
        break;
    }
    case MOVE_WORLD: {
        float rate = elapsed * 60.0f;
        SetPosition(Scale(rate, *move) + Scale(rate, Scale(rate, Scale(0.5f, *accel))) + old);
        break;
    }
    case MOVE_FORWARD: {
        if (mode != 0) {
            break;
        }
        if (pad != nullptr && LengthSq(m_unk860) == 0.0f) {
            m_unk870 = sub_1404a50a0(this, dat_1414b9378);
        }
        Eva::EmVector direction = m_unk870;
        if (m_follow608 != nullptr) {
            direction = m_follow608->sub_1401a69a0();
            m_unk870 = direction;
        }
        if ((kind & (MOVE_TURN | MOVE_BY_STICK)) == (MOVE_TURN | MOVE_BY_STICK)) {
            if ((MobIsZero(move) != 0 && MobIsZero(accel) != 0) || elapsed == 0.0f) {
                if (LengthSq(direction) == 0.0f) {
                    return;
                }
                if (IsTalking() != 0) {
                    Eva::EmVector forward = GetForward();
                    Eva::EmVector side = Cross(forward, direction);
                    float speed = 60.0f;
                    if (m_follow608 != nullptr) {
                        speed = 15.0f;
                    }
                    if (side.y < 0.1f) {
                        if (side.y > -0.1f) {
                            if (Dot(forward, direction) >= 0.0f) {
                                return;
                            }
                            if (!(side.y > 0.0f)) {
                                speed = -speed;
                            }
                        } else {
                            speed = -speed;
                        }
                    }
                    if (speed == 0.0f) {
                        return;
                    }
                    direction = Transform(RotationY(speed * elapsed * 0.0174532924f), forward);
                }
                sub_14048bf70(direction, 0);
                return;
            }
            if (m_ground5b0 != nullptr && m_ground5b0->m_unk110 != 0) {
                Eva::EmVector step = Scale(-move->z, direction);
                Eva::EmVector normal = m_ground5b0->m_unk100;
                if (sub_1404a4bc0(&step, &normal) != 0) {
                    if (LengthSq(direction) != 0.0f) {
                        sub_14048bf70(direction, 0);
                    }
                    return;
                }
            }
        }
        if ((kind & MOVE_TURN) != 0 && (m_state_id720 == LOBBY_STATE_RUN || m_state_id720 == LOBBY_STATE_BOOST_DASH)) {
            turned = 1;
            direction = GetForward();
            sub_14048bf70(m_unk870, 0);
        } else if (m_angle918 != 0.0f && stick.y > 0.0f) {
            float length = Length(direction);
            direction.y = Transform(RotationX(m_angle918), FORWARD_AXIS).y;
            direction = Scale(length, Normalize(direction));
        }
        Eva::EmVector step = Scale(-move->z, direction);
        step.y += move->y;
        if (!IsAirborne() && m_ground5b0 != nullptr && !IsFlag1() && (m_flags3c8 & 2) != 0) {
            Eva::EmQuat slope;
            sub_140096fa0(&slope, &Eva::EmMathConst::vUp, &m_unk880);
            Eva::EmMatrix m;
            Battle::MatrixFromQuat(&m, &slope);
            step = Transform(m, step);
        }
        float rate = elapsed * 60.0f;
        SetPosition(Scale(rate, step) + Scale(rate, Scale(rate, Scale(0.5f, *accel))) + m_position7f0);
        if (turned != 0) {
            return;
        }
        break;
    }
    case MOVE_TO:
        sub_14048f540(kind, *move);
        break;
    }
    if ((kind & MOVE_TURN) != 0) {
        Eva::EmVector direction = m_position7f0 - old;
        direction.y = 0.0f;
        if (direction.x * direction.x + direction.z * direction.z != 0.0f) {
            sub_14048bf70(direction, 0);
        }
    }
}

void ILobbyChara::sub_14048a490(const LobbyMoveStep* step, float elapsed) {
    if (step == nullptr) {
        return;
    }
    Eva::EmVector move(step->m_velX0c, step->m_velY10, step->m_velZ14, 0.0f);
    Eva::EmVector turn(step->m_accelX18, step->m_accelY1c, step->m_accelZ20, 0.0f);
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
    sub_140489ad0(step->m_flags08, &velocity, &turn, elapsed);
}

void ILobbyChara::sub_14048a5e0(int id) { m_unk5a8->vf124(0, id, 0.0f, 0, 0.0f, 0, 0.0f); }

void ILobbyChara::vf20() {
    sub_14048f1f0();
    m_params3f0 = dat_1414b8f30;
    if (m_unk518 != nullptr) {
        m_params3f0.m_unk0c = m_unk518->m_unkd0;
        m_params3f0.m_unk10 = m_unk518->m_unkd4;
        m_params3f0.m_unk04 = m_params3f0.m_unk0c;
        m_params3f0.m_unk08 = m_params3f0.m_unk10;
        m_params3f0.m_unk14 = m_unk518->m_unk160;
        if (m_unk518->m_model08 != nullptr) {
            m_params3f0.m_unk34 = m_unk518->m_model08->m_unk38;
            if (sub_1402900c0(m_params3f0.m_unk0c) != 0) {
                m_params3f0.m_unk3c = dat_14109dbd4;
            }
            sub_1404aafd0(m_params3f0.m_unk38);
            sub_1404aafe0(m_params3f0.m_unk3c);
            LobbyCharaBounds* bounds = sub_1404aaa80();
            bounds->m_center = Eva::EmMathConst::vW;
            bounds->m_center.y += *sub_1404aaa70() * 0.5f;
            bounds->m_center.w = *sub_140458c50();
            bounds->m_min = bounds->m_center;
            bounds->m_min.x -= *sub_140458c50();
            bounds->m_min.y -= *sub_1404aaa70() * 0.5f;
            bounds->m_min.z -= *sub_140458c50();
            bounds->m_max = bounds->m_center;
            bounds->m_max.x += *sub_140458c50();
            bounds->m_max.y += *sub_1404aaa70() * 0.5f;
            bounds->m_max.z = bounds->m_max.z + *sub_140458c50();
        }
    }
    if (sub_1402900c0(m_params3f0.m_unk0c) != 0) {
        m_params3f0.m_flags00 |= 1;
    }
    if (m_follow608 == nullptr) {
        switch (m_unk39c) {
        case 1:
        case 3:
            m_flags3c8 |= LOBBY_CHARA_TELEPORT;
            m_flags3b4 |= LOBBY_CHARA_SCRIPT;
            break;
        }
    }
    m_unk5a8->vf43();
    if (m_unk5f8 != nullptr) {
        m_unk5f8->sub_140495d00();
    }
    if (m_unk618 != nullptr) {
        m_unk618->sub_140499a80();
    }
    if (m_unk600 != nullptr) {
        m_unk600->sub_1402a0800(m_unk5a8, 0);
        if (m_unk39c != 0) {
            m_unk600->sub_1402a08e0(1);
        }
    }
    if ((m_unk39c == 0 || m_unk3a0 == 3) && m_unk5c0 != nullptr) {
        int bank = -1;
        if (m_data510 != nullptr) {
            m_unk398 = m_data510->m_unk08;
        }
        if (sub_1402900c0(m_unk380) != 0) {
            bank = sub_1402900d0(m_unk380) != 0 ? m_unk398 + 0x18b : m_unk398 + 0x17c;
        }
        m_unk5c0->m_unk0c = bank;
    }
    sub_14048c3d0(1);
    if (m_unk5a8 != nullptr) {
        unsigned short motion = m_unk3a8;
        if (m_data510 != nullptr && CLobbyCharaManager::GetInstance()->sub_140499490(m_data510) != 0) {
            motion = 5;
        }
        m_unk5a8->vf21(motion, 0, 0.0f, 0);
    }
    switch (m_unk39c) {
    case 1:
    case 3:
        if (m_follow608 == nullptr) {
            sub_1404871e0(1);
            sub_140487330(LOBBY_STATE_SCRIPT);
            break;
        }
    default:
        sub_1404871e0(1);
        sub_140487330(LOBBY_STATE_FW);
        break;
    }
    if (m_unk5a8 != nullptr) {
        m_action630.sub_1404914e0();
        m_unk5a8->vf02(0.0f);
    }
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

void ILobbyChara::vf31(float elapsed) {
    const LobbyFrames frames(Common::GetRenderFrameRate() * elapsed);
    if (m_unk5a8 != nullptr) {
        m_action630.RunStep(&LobbyCharaAction::sub_140494040);
        if ((m_flags3c8 & 0x2000000) == 0) {
            m_action630.RunStep(&LobbyCharaAction::Move);
        }
        m_action630.RunStep(&LobbyCharaAction::SetStatusFlags);
        m_action630.RunStep(&LobbyCharaAction::SetCollisionFlags);
        m_action630.RunStep(&LobbyCharaAction::sub_140493ac0);
        m_action630.RunStep(&LobbyCharaAction::MoveEyes);
    }
    if (m_ground5b0 != nullptr) {
        if (m_unk5a8 != nullptr) {
            if (m_ground5b0->m_unk118 != 0) {
                if ((m_flags3b4 & 0x10000) == 0) {
                    m_unk5a8->vf53(1, 0);
                    m_flags3b4 |= 0x10000;
                }
            } else {
                if ((m_flags3b4 & 0x10000) != 0) {
                    m_unk5a8->vf53(0, 0);
                    m_flags3b4 &= ~0x10000;
                }
            }
        }
        sub_14048dbc0(elapsed);
        LobbyFrames step = frames;
        m_ground5b0->vf06(&step.value);
    }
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
    ResetRotation(this);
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

void ILobbyChara::sub_14048b580() {
    m_flags3c4 = 2;
    m_flags3b4 = 0;
    m_unk3b8 = 0;
    m_unk3bc = 0;
    m_unk3d0 = 0.0f;
    m_unk3d4 = 0;
    m_unk3d8 = 0;
    m_flags3c8 = 0x12;
    m_unk3cc = 0.0f;
    DateTime date;
    GetLocalDateTime(date);
    m_random3e0.SetSeed((date.millisecond << 16 | date.second) + m_unk380);
    memset(&m_params3f0, 0, sizeof(m_params3f0));
    m_unk430 = 0;
    m_unk434 = 0;
    m_record440 = LobbyCharaRecord();
    m_unk5b8 = 0;
    m_unk3ac = 0;
    m_unk518 = nullptr;
    m_unk5a8 = nullptr;
    m_ground5b0 = nullptr;
    m_action630.m_chara = this;
    m_action630.Clear();
    m_state_id720 = LOBBY_STATE_NONE;
    m_unk724 = LOBBY_STATE_NONE;
    m_unk7e0 = 0;
    m_unk7e4 = 0;
    m_unk900 = Eva::EmMathConst::vZero;
    sub_14048f6b0();
    ResetRotation(this);
    m_unk970 = 0;
    m_water974.sub_14037b250();
    m_unk988.Reset();
    m_unk9b0 = 0;
    m_unk9b4 = 0;
    m_unk9b8 = dat_14109dbb8;
    m_unk9bc = 0;
    m_unk9c0 = 0;
    m_unkab4 = 0;
    m_unkaa4 = 1;
    m_unkaa8 = 1.0f;
    m_unkaac = 1;
    m_stateChangesab0 = 0;
    m_unkab8 = sub_140489080() == 0 ? 3 : 0;
    m_unka90 = 0;
    m_unk9c4 = 0;
    m_unk9c8 = 0;
    m_unkb08 = 0;
    m_unkb0c = 0;
    m_unkb10 = 0;
    m_unkb14 = 0;
    m_unkb04 = 0.0f;
    m_muted = 0;
    m_unk3a4 = -1;
}

void ILobbyChara::vf09(int muted) {
    m_unk5c0->sub_1404a1cd0(muted);
    m_muted = muted;
}

void ILobbyChara::sub_14048b8f0(float value) { m_action630.m_speed90 = value; }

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
    m_unk9d0.m_time00 = 0.0f;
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


void ILobbyChara::sub_14048c4c0(const float& elapsed, const int& arg) {
    if (IsOnCurrentMap() == 0) {
        return;
    }
    if ((m_flags3c8 & 0x200000) != 0) {
        m_unk9d0.Clear();
        m_unka10.m_unk30 = 1;
        return;
    }
    if (m_unka10.m_unk30 != 0) {
        m_unk9d0.Restore(m_unka10);
        m_unka10.m_unk30 = 0;
    }
    int id = CLobbyCharaManager::GetInstance()->vf06(1);
    ILobbyChara* target = CLobbyCharaManager::GetInstance()->vf11(id);
    if (target == nullptr) {
        return;
    }
    Eva::EmVector forward = m_forward930;
    Eva::EmVector direction = target->m_position7f0 - m_position7f0;
    float distance = sqrtf(direction.x * direction.x + direction.y * direction.y + direction.z * direction.z);
    if (distance != 0.0f) {
        direction.v = _mm_mul_ps(direction.v, _mm_set1_ps(1.0f / distance));
    }
    if (!(dat_14109dbe8 > Dot(forward, direction)) && dat_14109dbe4 >= distance) {
        LookAt(target->m_unk3a4, elapsed, arg);
    } else {
        LookAway(elapsed);
    }
}

void ILobbyChara::sub_14048c7d0(const float& elapsed, const int& arg) {
    if (IsOnCurrentMap() == 0) {
        return;
    }
    if ((m_flags3c8 & 0x200000) != 0) {
        m_unk9d0.Clear();
        m_unka10.m_unk30 = 1;
        return;
    }
    if (m_unka10.m_unk30 != 0) {
        m_unk9d0.Restore(m_unka10);
        m_unka10.m_unk30 = 0;
    }
    int id = m_unk9b8;
    if (id == dat_14109dbb8) {
        id = CLobbyObjNameView::GetInstance()->sub_140404690();
    }
    if (id != dat_14109dbb8) {
        LookAt(id, elapsed, arg);
    } else {
        LookAway(elapsed);
    }
}

void ILobbyChara::vf45() {
    m_record440.m_unk10 = m_record440.m_unk00;
    m_record440.m_unk00 = m_position7f0;
    m_record440.m_unk20 = GetPosition();
    m_record440.m_unk30 = sub_140487df0();
    m_record440.m_forward40 = m_forward930;
    Battle::SetRotationFromAngles(&m_record440.m_rotation50, m_angle918, m_yaw910, m_roll920);
    m_record440.m_flags90 = m_flags3b4;
    m_record440.m_action94 = m_action630.m_id;
    m_record440.m_state98 = m_state_id720;
    m_record440.m_frame9c = static_cast<float>(m_action630.m_frame64 >> 16) + static_cast<float>(m_action630.m_frame64 & 0xffff) * (1.0f / 65536.0f);
    if ((m_record440.m_flags90 & LOBBY_CHARA_AIRBORNE) == 0) {
        m_record440.m_unkb0 = m_record440.m_unk00;
        m_record440.m_unkc0 = m_forward930;
    }
}

void ILobbyChara::vf33() {
    Common::IChara* model = m_unk5a8;
    if (model != nullptr && model->vf138() != 0) {
        model->vf06();
    }
}

void ILobbyChara::sub_14048d710() {
    if (m_ground5b0->m_unkf8 == 0 && Abs(m_unk840.y) > 0.05f) {
        m_unk890.y += m_unk840.y;
    }
    float height = m_ground5b0->m_unkf4 * 0.4f + m_unk890.y * 0.6f;
    m_unk890.y = height;
    if (GetHeightAboveGround() < 0.005f) {
        m_unk890.y = 0.0f;
        height = GetHeightAboveGround();
    }
    m_unk890.y = height;
    if (m_unk850.y < 0.0f) {
        m_unk890.y = 0.0f;
        if (GetPosition().y - height < GetGroundHeight() + 0.01f) {
            m_unk890.y = m_ground5b0->m_unkf4;
        } else {
            m_unk890.y = 0.0f;
        }
    }
    if (m_ground5b0->m_unkf8 == 0) {
        int slow = 0;
        if (m_ground5b0->m_unkfc != 0 && LengthSq(m_unk840) > 0.001f && Dot(Normalize(m_unk840), Normalize(m_unk850)) < -0.9f) {
            slow = 1;
        }
        if (LengthSq(m_unk8c0) > 0.01f) {
            slow = 1;
        }
        float x = m_unk840.x;
        float z = m_unk840.z;
        if (slow != 0) {
            x *= 0.25f;
            z *= 0.25f;
        }
        m_unk890.x = (x + m_unk890.x) * 0.6f;
        m_unk890.z = (z + m_unk890.z) * 0.6f;
    } else {
        m_unk890.x *= 0.4f;
        m_unk890.z *= 0.4f;
    }
    _mm_store_ps(&m_unk890.x, _mm_min_ps(m_unk890.v, _mm_setr_ps(0.5f, 0.5f, 0.5f, 0.0f)));
    _mm_store_ps(&m_unk890.x, _mm_max_ps(m_unk890.v, _mm_setr_ps(-0.5f, -0.5f, -0.5f, 0.0f)));
}

void ILobbyChara::sub_14048dbc0(float elapsed) {
    if ((m_flags3b4 & LOBBY_CHARA_SCRIPT) != 0) {
        m_unk850 = Scale(elapsed * 60.0f, m_velocity810);
        return;
    }
    if (m_unk39c == 0) {
        switch (m_state_id720) {
        case LOBBY_STATE_WALK:
        case LOBBY_STATE_RUN:
        case LOBBY_STATE_JUMP:
        case LOBBY_STATE_RISE:
        case LOBBY_STATE_FALL:
        case LOBBY_STATE_BOOST_DASH:
        case LOBBY_STATE_FREE_FALL:
        case LOBBY_STATE_SUITE_HEIGHT:
            if (GetGroundHeight() > m_position7f0.y && IsAirborne()) {
                m_position7f0.y = GetGroundHeight() + 0.05f;
            }
            break;
        }
    }
    if (CanMoveCamera() == 0 && !((m_flags3c8 & LOBBY_CHARA_NO_AIR) != 0 && IsAirborne())) {
        m_unk850 = Eva::EmMathConst::vW;
        return;
    }
    _mm_store_ps(&m_unk8c0.x, _mm_add_ps(_mm_mul_ps(_mm_set1_ps(0.2f), (m_unk8b0 > 0 ? m_unk8a0 : Eva::EmMathConst::vZero).v),
                                         _mm_mul_ps(_mm_set1_ps(0.8f), m_unk8c0.v)));
    Common::CharaAnimation* animation = m_unk5a8 != nullptr ? m_unk5a8->vf104(-1) : nullptr;
    if (animation != nullptr && (animation->m_play.flags & (ROOT_MOTION_X | ROOT_MOTION_Y | ROOT_MOTION_Z)) != 0) {
        m_unk850 = m_position7f0 - m_position800 + sub_14048f360();
    } else {
        m_unk850 = m_position7f0 - m_position800;
    }
    if (Dot(m_unk850, m_unk850) != 0.0f) {
        float dot = Dot(Normalize(m_unk850), Normalize(m_unk8c0));
        if (dot < 0.0f) {
            _mm_store_ps(&m_unk850.x, _mm_add_ps(_mm_loadu_ps(&m_unk8c0.x), Scale(dot + 1.0f, m_unk850).v));
        } else {
            _mm_store_ps(&m_unk850.x, _mm_add_ps(_mm_loadu_ps(&m_unk850.x), m_unk8c0.v));
        }
    } else {
        m_unk850 = m_unk8c0;
    }
    if (((m_flags3c8 & LOBBY_CHARA_NO_AIR) != 0 && CheckGroundContact() != 0) || (m_flags3b4 & LOBBY_CHARA_ON_RIDE) != 0) {
        if ((GetGroundKind() & GROUND_NO_LANDING) != 0 && GetGroundKind() != GROUND_NO_LANDING) {
            // Slides down the slope.
            Eva::EmVector normal = m_ground5b0->m_unkd0;
            Eva::EmVector up = Eva::EmMathConst::vUp;
            Eva::EmVector slope = Cross(Cross(normal, up), normal);
            _mm_store_ps(&m_unk850.x, _mm_add_ps(_mm_loadu_ps(&m_unk850.x), Scale(elapsed * 60.0f, Scale(-0.8f, slope)).v));
        }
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
    m_action630.RunStep(&LobbyCharaAction::CheckCamera);
    m_action630.RunStep(&LobbyCharaAction::CheckAura);
    m_action630.RunStep(&LobbyCharaAction::sub_140492340);
    m_action630.RunStep(&LobbyCharaAction::sub_1404938a0);
    m_action630.RunStep(&LobbyCharaAction::ShowParts);
    m_action630.RunStep(&LobbyCharaAction::sub_140493da0);
}

void ILobbyChara::sub_14048f930() {
    CConfig* config = CConfig::GetInstance();
    CameraManager* cameras = CameraManager::GetInstance();
    Eva::EmCamera* camera = cameras->GetCamera();
    Eva::EmVector position;
    position.x = 0.0f;
    position.y = 0.0f;
    position.z = 0.0f;
    position.w = 0.0f;
    if (IsOnCurrentMap() == 0) {
        return;
    }
    position = m_position7f0;
    if (vf28() != 0) {
        position.y += 0.3f;
    } else {
        position.y += 1.0f;
    }
    if (config->m_unk7c != 0) {
        Eva::EmVector place = m_position7f0;
        const Eva::EmMatrix& identity = Eva::EmMathConst::mIdentity;
        Eva::EmMatrix m;
        m.Row(0) = identity.Row(0);
        m.Row(1) = identity.Row(1);
        m.Row(2) = identity.Row(2);
        m.Row(3) = identity.Row(3);
        m.m[3][0] = place.x;
        m.m[3][1] = place.y;
        m.m[3][2] = place.z;
        Eva::EmVector out;
        const Eva::EmFrustum* frustum = reinterpret_cast<const Eva::EmFrustum*>(vf52());
        const Eva::EMG_BOUNDING* bounds = reinterpret_cast<const Eva::EMG_BOUNDING*>(sub_1404aaa80());
        sub_1404ab060(Eva::emCalcViewFrustumCulling(&out, &m, &camera->GetViewMatrix(), frustum, bounds) != 0);
        if (vf34(1) != 0 && *sub_1404aabf0() != 0 && config->m_unk80 != 0) {
            const Eva::EmVector& eye = cameras->GetCamera()->GetPosition();
            Eva::EmVector normal;
            int visible = 0;
            visible = sub_1402f9d60()->CastRay(&eye, &position, 0x1d, &normal, nullptr, nullptr);
            sub_1404ab0a0(visible);
        } else {
            sub_1404ab0a0(1);
        }
    }
    sub_1404aafb0(1);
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

void ILobbyChara::sub_14048fcd0() {
    CLobbyCharaManager* manager = CLobbyCharaManager::GetInstance();
    CConfig* config = CConfig::GetInstance();
    if (m_data510 == nullptr || sub_1404a58e0(m_data510->m_id) == 0) {
        return;
    }
    if (config->sub_14029dfa0() == 0 || config->m_unkec == 0) {
        return;
    }
    float second = config->sub_1403d0e80(false);
    float third = config->sub_1403d0e80(true);
    Common::CharaLodParam param;
    param.camera = CameraManager::GetInstance()->GetCamera();
    param.interval = 0.0f;
    param.distance[0] = 0.0f;
    param.flags = 0x100;
    param.distance[1] = second;
    param.distance[2] = third;
    int is_changed = 0;
    int level = m_unk518->m_unk11c;
    if (IsOnCurrentMap() != 0 && m_unka94 == 0 && manager->sub_140499410() != 0) {
        if (m_unk9c4 != level) {
            is_changed = 1;
        }
    }
    switch (m_unk9c4) {
    case 1:
        param.flags |= 2;
        break;
    case 2:
        param.flags |= 4;
        break;
    case 3:
        param.flags |= 8;
        break;
    }
    if (is_changed != 0) {
        Common::IChara* model = m_unk5a8;
        if (model->vf08(param, sub_14004b940()) != 0 && m_unk3b0 == 2) {
            m_unk3b0 = 3;
        }
    } else if (m_unk3b0 == 3) {
        Common::IChara* model = m_unk5a8;
        if (model->vf08(param, sub_14004b940()) == 0) {
            m_flags3b4 |= 0x20000;
            m_flags3b4 &= ~0x40000;
            m_unk3b0 = 2;
            vf30(sub_14004b940());
        }
    }
}

void ILobbyChara::sub_14048ff10() {
    int active;
    switch (m_action630.m_id) {
    case 0x5b:
    case 0x5c:
    case 0x5f:
    case 0x60:
        if ((m_unk39c == 0 || m_unk39c == 2) && m_unkb24 == 0) {
            LobbyCharaUnkb30 place;
            place.m_effect00 = 0x12c;
            place.m_owner08 = m_vfxOwner5e0;
            sub_14048b1d0(place, 0, 3, 0);
        }
    case 0x5a:
    case 0x5e:
        if (m_unkbc4 != 0) {
            m_unkbc4 = 0;
            if (m_unkbc0 != 0 && m_unkb24 != 0) {
                g_vfx_sys1->sub_1409640e0(&m_unkb30, m_unkbb0, m_unkbb4);
            }
        }
        active = 1;
        break;
    case 0x5d:
    case 0x61:
        active = 0;
        break;
    default:
        active = 0;
        break;
    }
    if (active != 0) {
        if (m_unkb20 == 0) {
            return;
        }
        m_unkb20 = 0;
    } else {
        if (m_unkb24 == 0) {
            return;
        }
        m_unkbb8 |= 1;
    }
    m_unkb24 = active;
    m_unkbc4 = active;
    g_vfx_sys1->sub_140965080(&m_unkb30, m_unkbb0, m_unkbb4, m_unkbb8, -1, -1);
    if (m_unk3a0 == 3 && m_unk5c0 != nullptr) {
        if (m_unkb24 != 0) {
            m_unk5c0->sub_1404a1900(2, 0x2c, m_position7f0, m_forward930, 2);
        } else {
            m_unk5c0->sub_1404a1d70(2, 0x2c, 500);
            m_unk5c0->sub_1404a1870(2, 0x2d, 0);
        }
    }
}

int ILobbyChara::sub_140490a40() {
    int landing = 0;
    if (CanRise() != 0 && sub_140489370() != 0 && sub_140489330() == 0) {
        return 0;
    }
    switch (m_action630.m_id) {
    case 0x102:
    case 0x103:
        return 0;
    }
    if (CheckGroundContact() == 0 || (GetGroundKind() & GROUND_NO_LANDING) == 0) {
        return 0;
    }
    if (m_ground5b0 == nullptr || m_ground5b0->m_unke0 == 0) {
        sub_14048c4a0();
    }
    float height = GetHeightAboveGround();
    if ((m_flags3c8 & LOBBY_CHARA_NO_AIR) != 0) {
        if (GetGroundKind() != GROUND_NO_LANDING) {
            if ((m_flags3c8 & LOBBY_CHARA_WALK_ONLY) == 0 && m_state_id720 >= LOBBY_STATE_FW && m_state_id720 <= LOBBY_STATE_FREE_FALL) {
                sub_140487330(LOBBY_STATE_FREE_FALL);
                landing = 1;
            }
            return landing;
        }
    } else if (GetGroundKind() != GROUND_NO_LANDING || !(m_action630.m_id >= 0x11 && m_action630.m_id <= 0x12)) {
        return landing;
    }
    if (height < 0.2f && m_state_id720 != LOBBY_STATE_TELEPORT) {
        static_cast<CharaStateShareBase*>(m_states728[m_state_id720])->AlignToGround();
        sub_140487330(LOBBY_STATE_TELEPORT);
        landing = 1;
    }
    return landing;
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
