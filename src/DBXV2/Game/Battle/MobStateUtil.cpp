#include "Game/Battle/MobStateUtil.h"
#include "Eva/EmCamera.h"
#include "Eva/EmMath.h"
#include "Eva/EmModel.h"
#include "Game/Battle/BattleUtil.h"
#include "Game/Battle/CameraManager.h"
#include "Game/Battle/Command.h"
#include "Game/Battle/Mob.h"
#include "Game/Battle/MobStateShareBase.h"
#include "Game/Battle/Shot/Manager.h"
#include <cmath>
#include <cstring>
#include <vector>
#include <xmmintrin.h>

// Views of what this unit reads.
struct MobUtilPad {
    unsigned char m_pad000[0x100];
    float m_x100;
    float m_y104;
};
// The two sets of rules that heal the fighters, such as training; the calls are folded (GUESS: names).
struct MobUtilRulesA {
    float sub_14018cc50();  // ki
    float sub_14018cc80();  // stamina
    float sub_14018ccb0();  // health
    unsigned char m_pad00[0x98];
    int m_health98;   // 2 only while the fighter does nothing
    int m_ki9c;
    int m_staminaa0;
};
struct MobUtilRulesB : MobUtilRulesA {
    float shared_14018cc50();
    float shared_14018cc80();
    float shared_14018ccb0();
};
struct MobUtilBattle {
    int sub_140156480(int index1, int index2);  // of the same side
    int shared_vfunc_140156500();
    int sub_140156190();
    XG::Game::Battle::Mob* GetMob(int index) const {
        return static_cast<unsigned int>(index) < 14 ? m_mobs3a58[index] : nullptr;
    }
    unsigned char m_pad0000[0x3a58];
    XG::Game::Battle::Mob* m_mobs3a58[14];
    unsigned char m_pad3ac8[0x9a78];
    MobUtilRulesA* m_rulesd540;
    MobUtilRulesB* m_rulesd548;
};
extern MobUtilBattle* dat_1415681c0;
extern XG::Game::Battle::CameraManager* dat_14157f168;
extern XG::Game::Battle::Shot::Manager* dat_14157f960;

struct MobUtilAura {
    void sub_140102370(int kind, int arg);
};
struct MobUtilCombi {
    XG::Game::Battle::Mob* sub_140107470();  // the owner
    XG::Game::Battle::Mob* sub_1401074a0();  // the partner
};
XG::Eva::EmVector sub_140278eb0(const XG::Eva::EmCamera* camera, float x, float y);
void sub_1402792a0(const XG::Eva::EmVector* dir, float* yaw, float* pitch, float* roll);
// Ends early where a ray hits something (0x1401441f0).
struct MobUtilRayHit;
int sub_1401441f0(const XG::Eva::EmVector* from, const XG::Eva::EmVector* to, int layers, XG::Eva::EmVector* pos,
                  XG::Eva::EmVector* normal, MobUtilRayHit* hit);
int sub_1401441a0(const XG::Eva::EmVector* from, XG::Eva::EmVector* to, int layers);
void sub_140140210(void* physics, int collides);
int sub_140290000(const char* code);
extern "C" void MobMatrixLookAt(XG::Eva::EmMatrix* out, const XG::Eva::EmVector* eye, const XG::Eva::EmVector* at, const XG::Eva::EmVector* up);

struct MobMovePair {
    unsigned short m_from00;
    unsigned short m_to02;
};
extern MobMovePair g_mob_linked_moves[4];         // dat_14157fd20, filled when the game starts
extern const MobMovePair g_mob_turned_moves[5];   // dat_140f6c658
extern const XG::Game::Battle::MobHitEntry g_mob_guarded_hit;  // dat_140f71310
extern float g_mob_throw_steer_cos;               // dat_141487cd4, 100 degrees
extern float g_mob_front_cos;                     // dat_14148a268, 45 degrees
extern float g_mob_back_cos;                      // dat_14148a26c, 105 degrees
extern const float g_mob_ki_per_frame;            // dat_140f6889c, 10, as the next two
extern const float g_mob_stamina_per_frame;       // dat_140f68898
extern const float g_mob_health_per_frame;        // dat_140f68894

// What a ray hit, filled by the physics library.
struct MobUtilRayBody {
    void Reset() {
        m_body00 = 0xffffff;
        m_key04 = 0xffff;
        m_unk08 = -1;
        m_surface0c = 0;
        m_unk10 = -1;
        m_unk18 = nullptr;
    }
    unsigned int m_body00;
    unsigned short m_key04;
    int m_unk08;
    int m_surface0c;  // kind of ground
    int m_unk10;
    void* m_unk18;
};
struct MobUtilRayHit {
    MobUtilRayHit() : m_unk68(nullptr) { Reset(); }
    void Reset() {
        m_pos00.v = _mm_setzero_ps();
        m_normal10.v = _mm_setzero_ps();
        m_fraction20 = 3.40282e+38f;
        m_bodies28[0].Reset();
        m_bodies28[1].Reset();
    }
    XG::Eva::EmVector m_pos00;
    XG::Eva::EmVector m_normal10;
    float m_fraction20;
    MobUtilRayBody m_bodies28[2];  // the ray's own and the one that was hit
    void* m_unk68;
};

namespace XG {
namespace Game {
namespace Battle {

void MatrixFromQuat(Eva::EmMatrix* out, const Eva::EmQuat* quat);  // 0x140096e50

namespace {

enum { kFormActive = 0x10, kMobs = 14 };

inline float SquareOf(const Eva::EmVector& v) { return v.y * v.y + v.x * v.x + v.z * v.z; }
__forceinline void MakeUnit(Eva::EmVector* v) {
    float length = std::sqrt(SquareOf(*v));
    if (length != 0.0f) {
        v->v = _mm_mul_ps(v->v, _mm_set1_ps(1.0f / length));
    }
}
__forceinline Eva::EmVector UnitOf(Eva::EmVector v) {
    MakeUnit(&v);
    return v;
}
__forceinline void MakeLevelUnit(Eva::EmVector* v) {
    v->y = 0.0f;
    float length = std::sqrt(v->z * v->z + v->x * v->x);
    if (length != 0.0f) {
        v->v = _mm_mul_ps(v->v, _mm_set1_ps(1.0f / length));
    }
}
__forceinline float DotOf(const Eva::EmVector& a, const Eva::EmVector& b) { return a.y * b.y + a.x * b.x + a.z * b.z; }
__forceinline Eva::EmVector Subtract(const Eva::EmVector& a, const Eva::EmVector& b) {
    Eva::EmVector out;
    out.v = _mm_sub_ps(a.v, b.v);
    return out;
}
inline float Round(float value) { return static_cast<float>(static_cast<int>(value >= 0.0f ? value + 0.5f : value - 0.49999994f)); }
// Angles are kept as multiples of 2 pi / 65536.
inline float FromSteps(float steps) { return static_cast<float>(static_cast<unsigned short>(static_cast<int>(Round(steps)))) * 9.58738019e-05f; }

// A ball to see on the screen.
struct ViewBall {
    ViewBall() {
        std::memset(this, 0, sizeof(*this));
    }
    void SetRadius(float radius) {
        m_square1c = radius * radius;
        m_diameter2c = radius * 2.0f;
    }
    Eva::EmVector m_center00;
    float m_zero10[3];
    float m_square1c;
    float m_zero20[3];
    float m_diameter2c;
};

// SetRotationFromAngles, inlined.
__forceinline void RotationFromAngles(Eva::EmMatrix* out, float pitch, float yaw, float roll) {
    const Eva::EmMatrix& identity = Eva::EmMathConst::mIdentity;
    out->Row(0) = identity.Row(0);
    out->Row(1) = identity.Row(1);
    out->Row(2) = identity.Row(2);
    out->Row(3) = identity.Row(3);
    float sp = std::sin(pitch);
    float cp = std::cos(pitch);
    float sy = std::sin(yaw);
    float cy = std::cos(yaw);
    float sr = std::sin(roll);
    float cr = std::cos(roll);
    out->m[0][0] = sy * sp * sr + cr * cy;
    out->m[0][1] = sr * cp;
    out->m[0][2] = sr * sp * cy - cr * sy;
    out->m[1][0] = cr * sp * sy - sr * cy;
    out->m[1][1] = cr * cp;
    out->m[1][2] = cy * sp * cr + sr * sy;
    out->m[2][0] = sy * cp;
    out->m[2][1] = -sp;
    out->m[2][2] = cy * cp;
}

__forceinline int SideOf(const Mob* mob, const Eva::EmVector* dir, Eva::EmVector* local) {
    Eva::EmVector flat = *dir;
    Eva::EmVector front = mob->GetDir1cd0();
    MakeLevelUnit(&flat);
    float cosine = DotOf(flat, front);
    if (local != nullptr) {
        mob->RemoveYaw(&flat);
        *local = flat;
    }
    if (cosine > g_mob_front_cos) {
        return kSideFront;
    }
    if (cosine < g_mob_back_cos) {
        return kSideBack;
    }
    if (local == nullptr) {
        mob->RemoveYaw(&flat);
    }
    return flat.x > 0.0f ? kSideRight : kSideLeft;
}

}  // namespace

__forceinline Eva::EmVector MobStateUtil::StickDirInline(Mob* mob) {
    const MobUtilPad* pad = static_cast<const MobUtilPad*>(mob->GetPad());
    return UnitOf(sub_140278eb0(mob->vf54(), pad->m_x100, pad->m_y104));
}

namespace {

// Bits of Mob::m_hitFlags1df8 (GUESS: names).
enum {
    THROW_TO_ALLY_OF_BASE = 0x1000,
    THROW_TO_ALLY = 0x2000,
    THROW_TO_POINT = 0x4000,
    THROW_IGNORE_WALLS = 0x8000,
    THROW_STEERED = 0x200000,
};

struct MobUtilActionInfo {
    unsigned char m_pad00[0x20];
    float m_gravity20;
};

namespace Throw {

inline const float& Min(const float& a, const float& b) { return b < a ? b : a; }
inline float Abs(float v) {
    *reinterpret_cast<unsigned int*>(&v) &= 0x7fffffff;
    return v;
}
inline float LengthSq(const Eva::EmVector& v) { return v.y * v.y + v.x * v.x + v.z * v.z; }
inline float Dot(const Eva::EmVector& a, const Eva::EmVector& b) { return a.y * b.y + a.x * b.x + a.z * b.z; }
inline Eva::EmVector Scale(float s, Eva::EmVector v) {
    Eva::EmVector r;
    _mm_store_ps(&r.x, _mm_mul_ps(_mm_set1_ps(s), v.v));
    return r;
}
inline void AddTo(Eva::EmVector& a, const Eva::EmVector& b) { a.v = _mm_add_ps(a.v, b.v); }
inline Eva::EmVector Add(Eva::EmVector a, Eva::EmVector b) {
    Eva::EmVector r;
    _mm_store_ps(&r.x, _mm_add_ps(a.v, b.v));
    return r;
}
inline Eva::EmVector Splat(float s) {
    Eva::EmVector r;
    r.v = _mm_set1_ps(s);
    return r;
}
inline void MulTo(Eva::EmVector& a, const Eva::EmVector& b) { a.v = _mm_mul_ps(a.v, b.v); }
inline Eva::EmVector Mul(Eva::EmVector v, float s) {
    Eva::EmVector r;
    _mm_store_ps(&r.x, _mm_mul_ps(v.v, _mm_set1_ps(s)));
    return r;
}
inline Eva::EmVector Cross(Eva::EmVector a, const Eva::EmVector& b) {
    return Eva::EmVector(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x, a.w);
}
inline void Normalize(Eva::EmVector& v) {
    float length = std::sqrt(LengthSq(v));
    if (length != 0.0f) {
        MulTo(v, Splat(1.0f / length));
    }
}
inline Eva::EmVector Direction(Eva::EmVector v) {
    Normalize(v);
    return v;
}
inline void NormalizeXZ(Eva::EmVector& v) {
    v.y = 0.0f;
    float length = std::sqrt(LengthSq(v));
    if (length != 0.0f) {
        MulTo(v, Splat(1.0f / length));
    }
}
inline Eva::EmVector Transform(const Eva::EmVector& v, const Eva::EmMatrix& m) {
    Eva::EmVector r;
    r.v = _mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(v.x), m.r[0]), _mm_mul_ps(_mm_set1_ps(v.y), m.r[1])),
                     _mm_mul_ps(_mm_set1_ps(v.z), m.r[2]));
    return Add(m.Row(3), r);
}
inline Eva::EmVector RotateY(Eva::EmVector v, float angle) {
    float s = std::sin(angle);
    float c = std::cos(angle);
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
    return Transform(v, m);
}

// A direction the fighter may be thrown in and how far it can fly that way.
struct ThrowCandidate {
    float m_distanceSq00;
    Eva::EmVector m_dir10;
};

}  // namespace Throw

const float THROW_ANGLES[] = {0.0f, -30.0f, 30.0f, -60.0f, 60.0f, -90.0f, 90.0f, -120.0f, 120.0f, -135.0f, 135.0f};
const int THROW_ANGLE_COUNT = sizeof(THROW_ANGLES) / sizeof(THROW_ANGLES[0]);

}  // namespace

// The same steps as MobShareStateCombiStarterDamage::CalcLaunch, with the values
// that the hit left in the fighter.
void MobStateUtil::CalcThrow(Mob* mob, Eva::EmVector* velocity, Eva::EmVector* accel) {
    if (mob == nullptr) return;
    unsigned int flags = mob->m_hitFlags1df8;
    Eva::EmVector speed;
    speed.x = mob->m_hitTarget1dd0[0];
    speed.y = mob->m_hitTarget1dd0[1];
    speed.z = mob->m_hitTarget1dd0[2];
    speed.w = 0.0f;

    if ((flags & THROW_TO_POINT) != 0) {
        int state = mob->m_sub11d0.m_state3f0;
        if (state == MOB_STATE_DAMAGE_AIR || state == MOB_STATE_FLOAT_DOWN || state == MOB_STATE_BLOW_DOWN ||
            state == MOB_STATE_SPIN_DOWN) {
            if ((mob->m_flags54 & 0x30) == 0) {
                speed = speed - mob->m_pos1a70;
                Throw::Normalize(speed);
                Throw::MulTo(speed, Throw::Splat(mob->m_hitSpeed1dbc));
                speed.y = 0.0f;
            } else {
                speed = speed - mob->GetCenterPos();
                Throw::Normalize(speed);
                Throw::MulTo(speed, Throw::Splat(mob->m_hitSpeed1dbc));
            }
        }
    }

    if ((flags & (THROW_TO_ALLY | THROW_TO_ALLY_OF_BASE)) != 0) {
        Mob* ally = nullptr;
        if ((flags & THROW_TO_ALLY) != 0) {
            ally = FindNearestAlly(mob, 1);
        } else if ((flags & THROW_TO_ALLY_OF_BASE) != 0 && mob->m_link1e20[1] != nullptr) {
            ally = FindNearestAlly(mob->m_link1e20[1], 1);
        }
        if (ally != nullptr) {
            // Thrown in an arc that ends three units short of the ally.
            *accel = Eva::EmVector(0.0f, 0.0f, 0.0f, 1.0f);
            velocity->v = (ally->m_snapshot400.m_pos00 - mob->m_snapshot400.m_pos00).v;
            if (Throw::LengthSq(*velocity) > 16.0f) {
                velocity->v = (*velocity - Throw::Scale(3.0f, Throw::Direction(*velocity))).v;
            }
            float rate = Throw::LengthSq(*velocity) * (1.0f / 900.0f);
            rate = rate < 0.0f ? 0.0f : Throw::Min(rate, 1.0f);
            accel->y = -0.0045f - (1.0f - rate) * 0.003f;
            float frames = (rate + 1.0f) * 60.0f;
            float step = 1.0f / frames;
            velocity->x = step * velocity->x;
            velocity->z = step * velocity->z;
            velocity->y = step * velocity->y - accel->y * 0.5f * frames;
            return;
        }
    }

    *velocity = mob->m_hitDir1d70;
    Throw::NormalizeXZ(*velocity);
    Mob* attacker = mob->m_link1e20[0];
    if (attacker != nullptr) {
        unsigned int moving = attacker->m_flags54 & 0x400;
        if (moving != 0 || (flags & THROW_STEERED) != 0) {
            // Bend the throw towards where the attacker faces or moves.
            float weight = mob->m_hitSteer1dce * 0.01f;
            Eva::EmVector aim = reinterpret_cast<const Eva::EmVector&>(attacker->m_dir1cd0);
            if (moving != 0) {
                aim = attacker->m_velocity1a90;
                Throw::NormalizeXZ(aim);
                weight = 0.9f;
            }
            if (aim.x * velocity->x + aim.y * velocity->y + aim.z * velocity->z >= g_mob_throw_steer_cos) {
                const __m128 identity = Eva::EmMathConst::qIdentity.v;
                aim.v = Throw::Add(*velocity, aim).v;
                Throw::Normalize(aim);
                Eva::EmVector turn(velocity->y * aim.z - velocity->z * aim.y,
                                   velocity->z * aim.x - velocity->x * aim.z,
                                   velocity->x * aim.y - velocity->y * aim.x, Throw::Dot(aim, *velocity));
                Eva::EmQuat rotation;
                rotation.v = _mm_add_ps(identity, _mm_mul_ps(_mm_sub_ps(turn.v, identity), _mm_set1_ps(weight)));
                Eva::EmMatrix matrix;
                MatrixFromQuat(&matrix, &rotation);
                velocity->v = Throw::Transform(*velocity, matrix).v;
            }
        }
    }
    Eva::EmVector side = Throw::Cross(Eva::EmMathConst::vUp, *velocity);
    velocity->v = Throw::Add(Throw::Mul(*velocity, speed.z), Throw::Mul(side, speed.x)).v;
    velocity->y = speed.y + velocity->y;
    if (speed.y > 0.0f && velocity->y <= 0.0f) {
        velocity->y = speed.y;
    }

    if ((flags & THROW_IGNORE_WALLS) == 0 && std::fabs(Throw::Direction(*velocity).y) <= 0.5f && mob->m_hitTime1de2 > 0) {
        // Take the direction with the longest free path.
        std::vector<Throw::ThrowCandidate> candidates;
        candidates.reserve(THROW_ANGLE_COUNT);
        for (int i = 0; i < THROW_ANGLE_COUNT; ++i) {
            Eva::EmVector turned = Throw::RotateY(*velocity, THROW_ANGLES[i] * 0.0174532924f);
            Eva::EmVector path = Throw::Scale(static_cast<float>(mob->m_hitTime1de2), turned);
            if (BattleUtil::IsEvent24()) {
                path = Throw::Scale(1.3f, path);
            }
            int blocked = 0;
            Eva::EmVector from = Throw::Add(mob->m_snapshot400.m_pos00, Throw::Scale(0.25f, Eva::EmMathConst::vY));
            Eva::EmVector to = Throw::Add(from, path);
            Eva::EmVector hitPos;
            Eva::EmVector normal;
            MobUtilRayHit hit;
            if (sub_1401441f0(&from, &to, 0x1f, &hitPos, &normal, &hit) != 0) {
                if (normal.y <= -0.9f && Throw::Abs(Throw::Direction(*velocity).y) < 0.5f) {
                    velocity->y = Throw::Abs(velocity->y) * -1.0f;
                    turned.y = velocity->y;
                }
                blocked = 1;
            } else {
                hitPos = to;
            }
            Throw::ThrowCandidate candidate;
            candidate.m_distanceSq00 = Throw::LengthSq(hitPos - from);
            candidate.m_dir10 = turned;
            candidates.push_back(candidate);
            if (blocked == 0) {
                break;
            }
        }
        float best = -1.0f;
        for (std::vector<Throw::ThrowCandidate>::iterator it = candidates.begin(); it != candidates.end(); ++it) {
            float distance = it->m_distanceSq00;
            if (distance > best) {
                *velocity = it->m_dir10;
                best = distance;
            }
        }
    }

    if (Throw::Direction(*velocity).y < 0.1f) {
        // Change the climb when the flight ends in water or close to it (surfaces 1 to 3 and 12, GUESS).
        MobUtilRayHit hit;
        Eva::EmVector end = Throw::Add(mob->m_snapshot400.m_pos00, Throw::Scale(static_cast<float>(mob->m_hitTime1de2), *velocity));
        Eva::EmVector from = end;
        Eva::EmVector down = end;
        Eva::EmVector start = mob->m_snapshot400.m_pos00;
        Eva::EmVector to = end;
        Eva::EmVector hitPos;
        Eva::EmVector normal;
        if (sub_1401441f0(&start, &to, 0x1f, &hitPos, &normal, &hit) != 0) {
            int surface = hit.m_bodies28[1].m_surface0c;
            if (surface == 1 || surface == 2 || surface == 3 || surface == 0xc) {
                from = Throw::Add(Throw::Scale(0.1f, Throw::Direction(start - hitPos)), hitPos);
                down = start;
            }
        }
        // The flight does not end below the ground.
        down.y -= 200.0f;
        if (sub_1401441f0(&from, &down, 0x1f, &to, &normal, &hit) != 0 && end.y <= to.y) {
            end.x = to.x;
            end.z = to.z;
            end.w = to.w;
            end.y = to.y + 0.1f;
        }
        Eva::EmVector above;
        above.x = end.x;
        above.z = end.z;
        above.w = end.w;
        above.y = end.y + 4.0f;
        Eva::EmVector surfacePos;
        Eva::EmVector surfaceNormal;
        if (sub_1401441f0(&end, &above, 0x1f, &surfacePos, &surfaceNormal, &hit) != 0) {
            int surface = hit.m_bodies28[1].m_surface0c;
            if (surface == 2 || surface == 3 || surface == 0xc) {
                if (velocity->y < 0.02f) {
                    velocity->y = -0.03f;
                } else if (velocity->y > 0.0f) {
                    velocity->y *= -1.5f;
                }
            }
        }
    }
    *accel = Eva::EmVector(0.0f, mob->m_hitGravity1ddc, 0.0f, 1.0f);
    if (accel->y == 0.0f) {
        accel->y = (*reinterpret_cast<MobUtilActionInfo**>(reinterpret_cast<unsigned char*>(&mob->m_sub11d0) + 0x48))->m_gravity20;
    }
}

float MobStateUtil::CalcDamage(float attack, float amount, float defense) {
    float damage = attack * 0.01f * amount - defense;
    return damage > 0.0f ? damage : 0.0f;
}

int MobStateUtil::GetSide(const Mob* mob, const Eva::EmVector* dir, Eva::EmVector* local) { return SideOf(mob, dir, local); }

Eva::EmVector MobStateUtil::GetStickDir(Mob* mob) {
    if (mob == nullptr) {
        return Eva::EmMathConst::vUp;
    }
    return StickDirInline(mob);
}

Eva::EmVector MobStateUtil::GetJumpDir(Mob* mob, float minCos) {
    if (mob == nullptr) {
        return Eva::EmMathConst::vUp;
    }
    Eva::EmVector dir = StickDirInline(mob);
    MobTarget& target = mob->m_sub1fd0;
    if (mob->m_snapshot400.IsTarget(target.GetTarget()) || target.GetMarker() != nullptr || target.GetQuestObject() != nullptr) {
        Eva::EmVector toTarget = Subtract(mob->m_snapshot400.m_target40, mob->m_snapshot400.m_center30);
        if (target.GetMarker() != nullptr) {
            toTarget = target.GetMarkerDir();
        }
        if (target.GetQuestObject() != nullptr) {
            toTarget = target.GetObjectDir();
        }
        MakeLevelUnit(&toTarget);
        Eva::EmVector unit = dir;
        MakeUnit(&unit);
        if (DotOf(unit, toTarget) > minCos) {
            dir = toTarget;
        }
        MakeUnit(&dir);
    }
    return dir;
}

void MobStateUtil::DirToAngles(const Eva::EmVector* dir, float* pitch, float* roll) {
    sub_1402792a0(dir, nullptr, pitch, roll);
    if (pitch != nullptr) {
        *pitch = FromSteps(*pitch * -10430.378f);
    }
    if (roll != nullptr) {
        *roll = FromSteps(*roll * 10430.378f + 32768.0f);
    }
}

int MobStateUtil::GuardsByItself(Mob* mob, int fromBehind) {
    if (mob == nullptr || (mob->m_flags58 & 0x200) != 0 || (mob->m_flags78 & 0x400) == 0 || mob->Func0CFFE0() != 0) {
        return 0;
    }
    if ((mob->m_flags58 & (1u << 21)) != 0) {
        return 0;
    }
    if ((mob->m_flags58 & (1u << 28)) != 0) {
        return 0;
    }
    if ((mob->m_flags58 & (1u << 22)) != 0) {
        return 0;
    }
    if (fromBehind == 0 && (mob->m_flags58 & (1u << 23)) != 0) {
        return 0;
    }
    if ((mob->m_flags5c & (1u << 10)) != 0) {
        return 0;
    }
    if ((mob->m_flags5c & (1u << 11)) != 0) {
        return 0;
    }
    if ((mob->m_flags5c & (1u << 16)) != 0) {
        return 0;
    }
    if ((mob->m_flags5c & (1u << 20)) != 0) {
        return 0;
    }
    if ((mob->m_flags58 & 0x20) != 0 || (fromBehind == 0 && (mob->m_flags54 & 0x100) != 0)) {
        return 1;
    }
    switch (mob->m_sub11d0.m_state3f0) {
    case MOB_STATE_FW:
    case MOB_STATE_RUN:
    case MOB_STATE_DODGE:
    case MOB_STATE_SHOOTING_FW:
    case MOB_STATE_DAMAGE_GUARD:
        return 1;
    }
    return 0;
}

int MobStateUtil::IsIdle(const Mob* mob) {
    if (mob == nullptr) {
        return 0;
    }
    return mob->m_snapshot400.m_idlec4;
}

void MobStateUtil::SetYaw(Mob* mob, float yaw) {
    if (mob == nullptr) {
        return;
    }
    mob->SetYaw(yaw, 1);
    MobBody* body = mob->m_body4d8;
    Eva::EmMatrix turn;
    RotationFromAngles(&turn, mob->m_motion1cb0[2], mob->m_motion1cb0[0], mob->m_motion1cb0[4]);
    body->vf60(&turn);
}

void MobStateUtil::SetPos(Mob* mob, const Eva::EmVector* pos) {
    if (mob == nullptr) {
        return;
    }
    mob->m_pos1a70 = *pos;
    mob->m_pos1a70.w = 1.0f;
    mob->PlaceBody();
    mob->m_owned4e0->SetPos(*pos);
}

namespace {

// What a hit does to a guard (GUESS: names).
struct GuardFlags {
    unsigned int m_low : 3;
    unsigned int m_middle : 3;
    unsigned int m_bit6 : 1;
    unsigned int m_sides : 3;  // GuardSides
    unsigned int m_rest : 22;
};
struct GuardSides {
    enum { kFront = 0x80, kRight = 0x100, kLeft = 0x200, kAll = 0x380 };
    __forceinline static void Add(unsigned int* sides, int side) {
        switch (side) {
        case kSideFront: *sides |= kFront; break;
        case kSideRight: *sides |= kRight; break;
        case kSideLeft: *sides |= kLeft; break;
        }
    }
};

}  // namespace

int MobStateUtil::TurnGuardSides(unsigned int* flags, const Mob* mob, const Eva::EmVector* hitDir) {
    if (hitDir == nullptr) {
        hitDir = &mob->m_hitDir1d70;
    }
    Eva::EmVector from(-hitDir->x, -hitDir->y, -hitDir->z, -hitDir->w);
    int side = SideOf(mob, &from, nullptr);
    GuardFlags guard = *reinterpret_cast<const GuardFlags*>(flags);
    if (guard.m_sides == 0) {
        guard.m_sides = 1;
    }
    if (guard.m_middle == 0) {
        guard.m_middle = 7;
    }
    if (guard.m_low == 0) {
        guard.m_low = 7;
    }
    unsigned int value = reinterpret_cast<const unsigned int&>(guard);
    unsigned int front = value & GuardSides::kFront;
    unsigned int right = value & GuardSides::kRight;
    unsigned int left = value & GuardSides::kLeft;
    int frontSide = kSideFront;
    int rightSide = kSideRight;
    int leftSide = kSideLeft;
    if (front != 0) {
        frontSide = side;
    }
    if (right != 0) {
        switch (side) {
        case kSideFront: break;
        case kSideBack: rightSide = kSideLeft; break;
        case kSideRight: rightSide = kSideBack; break;
        case kSideLeft: rightSide = kSideFront; break;
        }
    }
    if (left != 0) {
        switch (side) {
        case kSideFront: break;
        case kSideBack: leftSide = kSideRight; break;
        case kSideRight: leftSide = kSideFront; break;
        case kSideLeft: leftSide = kSideBack; break;
        }
    }
    unsigned int turned = 0;
    if (front != 0) {
        GuardSides::Add(&turned, frontSide);
    }
    if (right != 0) {
        GuardSides::Add(&turned, rightSide);
    }
    if (left != 0) {
        GuardSides::Add(&turned, leftSide);
    }
    *flags = (value & ~GuardSides::kAll) | turned;
    return frontSide == kSideBack || rightSide == kSideBack || leftSide == kSideBack;
}

Mob* MobStateUtil::FindNearestAlly(const Mob* mob, int inBattle) {
    if (mob == nullptr) {
        return nullptr;
    }
    MobUtilBattle* battle = dat_1415681c0;
    Mob* nearest = nullptr;
    float best = 0.0f;
    for (int i = 0; i < kMobs; ++i) {
        if (mob->m_index44 == i) {
            continue;
        }
        Mob* other = battle->GetMob(i);
        if (other == nullptr || battle->sub_140156480(mob->m_index44, other->m_index44) == 0 || other->vf65() != 0) {
            continue;
        }
        if (inBattle != 0 && other->vf62() != 0) {
            continue;
        }
        float distance = SquareOf(Subtract(mob->m_snapshot400.m_body20, other->m_snapshot400.m_body20));
        if (nearest == nullptr || best > distance) {
            best = distance;
            nearest = other;
        }
    }
    return nearest;
}

Mob* MobStateUtil::FindNearestEnemy(const Mob* mob) {
    if (mob == nullptr) {
        return nullptr;
    }
    MobUtilBattle* battle = dat_1415681c0;
    Mob* nearest = nullptr;
    float best = 0.0f;
    for (int i = 0; i < kMobs; ++i) {
        if (mob->m_index44 == i) {
            continue;
        }
        Mob* other = battle->GetMob(i);
        if (other == nullptr || battle->sub_140156480(mob->m_index44, other->m_index44) != 0) {
            continue;
        }
        if ((mob->m_sub1fd0.m_seen090 & (1u << other->m_index44)) == 0) {
            continue;
        }
        float distance = SquareOf(Subtract(mob->m_snapshot400.m_body20, other->m_snapshot400.m_body20));
        if (nearest == nullptr || best > distance) {
            best = distance;
            nearest = other;
        }
    }
    return nearest;
}

int MobStateUtil::GetBacId(const Mob* mob) { return mob->m_sub11d0.m_bacId0b8; }
int MobStateUtil::GetSspSuccessAction(int bacId) { return bacId + 2; }
int MobStateUtil::GetSspFailAction(int bacId) { return bacId + 3; }
int MobStateUtil::GetSspLoopAction(int bacId) { return bacId + 1; }
const MobHitEntry* MobStateUtil::GetGuardedHit() { return &g_mob_guarded_hit; }

int MobStateUtil::GetAuraKind(const Mob* mob) {
    if ((mob->m_stats0b0.m_flags00 & kFormActive) != 0) {
        switch (mob->GetFormKind()) {
        case -1:
            return -1;
        case 0: case 4: case 10: case 11: case 12: case 13: case 14: case 20: case 22: case 39:
            return 0;
        case 1: case 5: case 21: case 23: case 40:
            return 1;
        case 2: case 3: case 6: case 41:
            return 2;
        default:
            return 0;
        }
    }
    return -1;
}

int MobStateUtil::GetLinkedAction(const Mob* mob, int bacId) { return mob->GetRelation()->GetLinkedAction(bacId); }

int MobStateUtil::GetNeutralAction(const Mob* mob, int bacId) {
    int action = mob->GetRelation()->GetLinkedAction(bacId);
    for (int i = 0; i < 4; ++i) {
        if (action == g_mob_linked_moves[i].m_from00) {
            return g_mob_linked_moves[i].m_to02;
        }
    }
    return action;
}

int MobStateUtil::FormToStep(int form) {
    switch (form) {
    case 1: case 7: case 8: case 9: case 36:
        return 2;
    case 2: case 3: case 37:
        return 3;
    case 0: case 11: case 12: case 13: case 14: case 15: case 16: case 17: case 18: case 19:
    case 27: case 30: case 31: case 32: case 33: case 34: case 35: case 38:
        return 1;
    case -1: case 4: case 5: case 6: case 42:
        return 0;
    }
    return 0;
}

int MobStateUtil::GetFormStep(const Mob* mob) {
    if ((mob->m_stats0b0.m_flags00 & kFormActive) != 0) {
        switch (mob->GetFormKind()) {
        case -1: case 4: case 5: case 6: case 42:
            return 0;
        case 0: case 11: case 12: case 13: case 14: case 15: case 16: case 17: case 18: case 19:
        case 27: case 30: case 31: case 32: case 33: case 34: case 35: case 38:
            return 1;
        case 1: case 7: case 8: case 9: case 36:
            return 2;
        case 2: case 3: case 37:
            return 3;
        }
    }
    return 0;
}

float MobStateUtil::GetKiPerFrame(const Mob* mob) {
    int state = mob->m_sub11d0.m_state3f0;
    int still = 0;
    if (state == MOB_STATE_FW || state == MOB_STATE_SHOOTING_FW) {
        still = 1;
    }
    if (dat_1415681c0->m_rulesd540 != nullptr) {
        MobUtilRulesA* rules = dat_1415681c0->m_rulesd540;
        if (still == 0 && rules->m_ki9c == 2) {
            return 0.0f;
        }
        return rules->sub_14018cc50();
    }
    if (dat_1415681c0->m_rulesd548 != nullptr) {
        MobUtilRulesB* rules = dat_1415681c0->m_rulesd548;
        if (still == 0 && rules->m_ki9c == 2) {
            return 0.0f;
        }
        return rules->shared_14018cc50();
    }
    return g_mob_ki_per_frame;
}

float MobStateUtil::GetStaminaPerFrame(const Mob* mob) {
    int state = mob->m_sub11d0.m_state3f0;
    int still = 0;
    if (state == MOB_STATE_FW || state == MOB_STATE_SHOOTING_FW) {
        still = 1;
    }
    if (dat_1415681c0->m_rulesd540 != nullptr) {
        MobUtilRulesA* rules = dat_1415681c0->m_rulesd540;
        if (still == 0 && rules->m_staminaa0 == 2) {
            return 0.0f;
        }
        return rules->sub_14018cc80();
    }
    if (dat_1415681c0->m_rulesd548 != nullptr) {
        MobUtilRulesB* rules = dat_1415681c0->m_rulesd548;
        if (still == 0 && rules->m_staminaa0 == 2) {
            return 0.0f;
        }
        return rules->shared_14018cc80();
    }
    return g_mob_stamina_per_frame;
}

float MobStateUtil::GetHealthPerFrame(const Mob* mob) {
    int state = mob->m_sub11d0.m_state3f0;
    int still = 0;
    if (state == MOB_STATE_FW || state == MOB_STATE_SHOOTING_FW) {
        still = 1;
    }
    if (dat_1415681c0->m_rulesd540 != nullptr) {
        MobUtilRulesA* rules = dat_1415681c0->m_rulesd540;
        if (still == 0 && rules->m_health98 == 2) {
            return 0.0f;
        }
        return rules->sub_14018ccb0();
    }
    if (dat_1415681c0->m_rulesd548 != nullptr) {
        MobUtilRulesB* rules = dat_1415681c0->m_rulesd548;
        if (still == 0 && rules->m_health98 == 2) {
            return 0.0f;
        }
        return rules->shared_14018ccb0();
    }
    return g_mob_health_per_frame;
}

int MobStateUtil::GetTargetPos(Mob* mob, Eva::EmVector* pos) {
    if (mob == nullptr) {
        return 0;
    }
    MobTarget& target = mob->m_sub1fd0;
    if (static_cast<unsigned int>(mob->m_sub1fd0.m_target_mode164) <= 1) {
        const Mob* fighter = mob->m_sub1fd0.m_target050;
        if (fighter != nullptr) {
            *pos = fighter->m_pos1a70;
            return 1;
        }
    }
    MobLockOnTarget* marker = target.GetMarker();
    if (marker != nullptr) {
        *pos = marker->m_posd0;
        return 1;
    }
    MobTargetObject* object = target.GetQuestObject();
    if (object != nullptr) {
        *pos = *object->sub_1403d0e40();
        return 1;
    }
    MobPointSource* point = target.GetPoint();
    if (point != nullptr) {
        *pos = *point->vf11();
        return 1;
    }
    return 0;
}

int MobStateUtil::IsSkillAction(const Mob* mob) { return mob->m_sub11d0.m_bacId0b8 >= 300; }

int MobStateUtil::WasInCombiSkill(const Mob* mob) {
    if (mob != nullptr) {
        switch (mob->m_sub11d0.m_previousState3f4) {
        case MOB_STATE_COMBI_ACTIVATION_OWNER_WAITING:
        case MOB_STATE_COMBI_ACTIVATION_OWNER:
        case MOB_STATE_COMBI_ACTIVATION_PARTNER_WAITING:
        case MOB_STATE_COMBI_ACTIVATION_PARTNER:
        case MOB_STATE_COMBI_ACTIVATION_TARGET_MOVE_TO:
        case MOB_STATE_COMBI_ACTIVATION_TARGET:
            return 1;
        }
    }
    return 0;
}

int MobStateUtil::IsInCombiSkill(const Mob* mob) {
    if (mob != nullptr) {
        switch (mob->m_sub11d0.m_state3f0) {
        case MOB_STATE_COMBI_ACTIVATION_OWNER_WAITING:
        case MOB_STATE_COMBI_ACTIVATION_OWNER:
        case MOB_STATE_COMBI_ACTIVATION_PARTNER_WAITING:
        case MOB_STATE_COMBI_ACTIVATION_PARTNER:
        case MOB_STATE_COMBI_ACTIVATION_TARGET_MOVE_TO:
        case MOB_STATE_COMBI_ACTIVATION_TARGET:
            return 1;
        }
    }
    return 0;
}

int MobStateUtil::IsCombiOwner(const Mob* mob) {
    if (mob != nullptr) {
        switch (mob->m_sub11d0.m_state3f0) {
        case MOB_STATE_COMBI_ACTIVATION_OWNER_WAITING:
        case MOB_STATE_COMBI_ACTIVATION_OWNER:
            return 1;
        }
    }
    return 0;
}

int MobStateUtil::IsCombiPartner(const Mob* mob) {
    if (mob != nullptr) {
        switch (mob->m_sub11d0.m_state3f0) {
        case MOB_STATE_COMBI_ACTIVATION_PARTNER_WAITING:
        case MOB_STATE_COMBI_ACTIVATION_PARTNER:
            return 1;
        }
    }
    return 0;
}

__forceinline int MobStateUtil::IsCombiAttackerInline(const Mob* mob) {
    if (mob == nullptr) {
        return 0;
    }
    switch (mob->m_sub11d0.m_state3f0) {
    case MOB_STATE_COMBI_STARTER_WAIT:
    case MOB_STATE_COMBI_ACTIVATION_OWNER_WAITING:
    case MOB_STATE_COMBI_ACTIVATION_OWNER:
    case MOB_STATE_COMBI_ACTIVATION_PARTNER_WAITING:
    case MOB_STATE_COMBI_ACTIVATION_PARTNER:
        return 1;
    }
    return 0;
}

int MobStateUtil::IsCombiAttacker(const Mob* mob) { return IsCombiAttackerInline(mob); }

int MobStateUtil::IsCombiTarget(const Mob* mob) {
    if (mob != nullptr) {
        switch (mob->m_sub11d0.m_state3f0) {
        case MOB_STATE_COMBI_ACTIVATION_TARGET_MOVE_TO:
        case MOB_STATE_COMBI_ACTIVATION_TARGET:
            return 1;
        }
    }
    return 0;
}

int MobStateUtil::IsInCombi(const Mob* mob) {
    if (mob != nullptr) {
        switch (mob->m_sub11d0.m_state3f0) {
        case MOB_STATE_COMBI_STARTER_WAIT:
        case MOB_STATE_COMBI_STARTER_DAMAGE:
        case MOB_STATE_COMBI_ACTIVATION_OWNER_WAITING:
        case MOB_STATE_COMBI_ACTIVATION_OWNER:
        case MOB_STATE_COMBI_ACTIVATION_PARTNER_WAITING:
        case MOB_STATE_COMBI_ACTIVATION_PARTNER:
        case MOB_STATE_COMBI_ACTIVATION_TARGET_MOVE_TO:
        case MOB_STATE_COMBI_ACTIVATION_TARGET:
            return 1;
        }
    }
    return 0;
}

int MobStateUtil::IsInCombiStart(const Mob* mob) {
    if (mob != nullptr) {
        switch (mob->m_sub11d0.m_state3f0) {
        case MOB_STATE_COMBI_STARTER_WAIT:
        case MOB_STATE_COMBI_STARTER_DAMAGE:
            return 1;
        }
    }
    return 0;
}

int MobStateUtil::IsCombiStarter(const Mob* mob) {
    if (mob != nullptr && mob->m_sub11d0.m_state3f0 == MOB_STATE_COMBI_STARTER_WAIT) {
        return 1;
    }
    return 0;
}

int MobStateUtil::IsCombiStartTarget(const Mob* mob) {
    if (mob != nullptr && mob->m_sub11d0.m_state3f0 == MOB_STATE_COMBI_STARTER_DAMAGE) {
        return 1;
    }
    return 0;
}

int MobStateUtil::IsDamageState(int state) {
    switch (state) {
    case MOB_STATE_BOUND:
    case MOB_STATE_DOWN:
    case MOB_STATE_DAMAGE:
    case MOB_STATE_DAMAGE_AIR:
    case MOB_STATE_GUARD_BREAK:
    case MOB_STATE_YOROKE_DAMAGE:
    case MOB_STATE_RECEIVE:
    case MOB_STATE_FLOAT_DOWN:
    case MOB_STATE_BLOW_DOWN:
    case MOB_STATE_SPIN_DOWN:
    case MOB_STATE_WALL_DOWN:
    case MOB_STATE_KUZURE_DOWN:
    case MOB_STATE_SQUASH_DOWN:
    case MOB_STATE_LARGE_SHOT_DAMAGE:
    case MOB_STATE_TAIYOU:
    case MOB_STATE_SHOCK_DAMAGE:
    case MOB_STATE_SLEEP_DAMAGE:
    case MOB_STATE_PARALYSIS_DAMAGE:
    case MOB_STATE_HYPNO_PREV:
    case MOB_STATE_LOCK_SKILL_DAMAGE:
    case MOB_STATE_COMBI_STARTER_DAMAGE:
    case MOB_STATE_COMBI_ACTIVATION_TARGET_MOVE_TO:
    case MOB_STATE_COMBI_ACTIVATION_TARGET:
    case MOB_STATE_PLAYER_RAID_HYPNO:
        return 1;
    }
    return 0;
}

int MobStateUtil::IsNotDamageState(int state) { return IsDamageState(state) == 0; }

int MobStateUtil::CanRecover(const Mob* mob) {
    if (mob == nullptr) {
        return 0;
    }
    MobUtilBattle* battle = dat_1415681c0;
    int state = mob->m_sub11d0.m_state3f0;
    int hits = mob->m_value1f30;
    if (battle->shared_vfunc_140156500() != 0 || battle->sub_140156190() != 0) {
        const MobUtilRulesA* rules = battle->m_rulesd540;
        if (rules == nullptr) {
            rules = battle->m_rulesd548;
        }
        if (rules != nullptr && rules->m_health98 == 1) {
            if (hits != 0) {
                return 0;
            }
            return 1;
        }
    }
    if (IsDamageState(state) != 0) {
        return 0;
    }
    return 1;
}

int MobStateUtil::IsFree(const Mob* mob) {
    if (mob != nullptr) {
        switch (mob->m_sub11d0.m_state3f0) {
        case MOB_STATE_SKILL:
        case MOB_STATE_WAIT_SSP:
        case MOB_STATE_TAG_JOIN:
            return 0;
        }
        return 1;
    }
    return 0;
}

// A state of the fighter hides the target from it, unless that is a giant (m_mode40 1 or 2).
__forceinline int MobStateUtil::HidesTargetInline(Mob* mob) {
    if ((mob->m_flags5c & 0x20000000) != 0) {
        MobTarget& aim = mob->m_sub1fd0;
        if (mob->m_sub1fd0.HasFighter()) {
            const Mob* target = mob->m_sub1fd0.m_target050;
            if ((mob->m_sub1fd0.m_seen090 & (1u << target->m_index44)) != 0 && aim.GetKind() == 0) {
                switch (target->m_mode40) {
                case 1:
                case 2:
                    return 0;
                }
                return 1;
            }
        }
    }
    return 0;
}

int MobStateUtil::HidesTarget(Mob* mob) { 
    if (mob != nullptr && HidesTargetInline(mob)) {
        return 1;
    }
    return 0;
}

int MobStateUtil::IsNotGuardState(int state) {
    switch (state) {
    case MOB_STATE_GUARD:
    case MOB_STATE_DAMAGE_GUARD:
    case MOB_STATE_GUARD_BREAK:
    case MOB_STATE_ULT_COMB:
        return 0;
    }
    return 1;
}

int MobStateUtil::IsInForm40Or41(const Mob* mob) {
    if (mob != nullptr && (mob->m_stats0b0.m_flags00 & kFormActive) != 0) {
        switch (mob->GetFormKind()) {
        case 40:
        case 41:
            return 1;
        }
    }
    return 0;
}

int MobStateUtil::IsLargeModel(int model) {
    if (model == sub_140290000("BRL") || model == sub_140290000("BUL") || model == sub_140290000("ZMD")) {
        return 1;
    }
    return 0;
}

int MobStateUtil::IsHitState(int state) { return state >= MOB_STATE_DAMAGE && state <= MOB_STATE_DAMAGE_GUARD; }

int MobStateUtil::IsInSight(Mob* mob, const Mob* other) {
    if (mob == nullptr || other == nullptr) {
        return 0;
    }
    Eva::EmCamera* camera = dat_14157f168->GetCamera();
    Eva::EmVector pos = other->m_snapshot400.m_center30;
    int local = mob->IsLocalPlayer();
    ViewBall ball;
    ball.SetRadius(other->GetBcsHeight());
    ball.m_center00 = pos;
    Eva::EmVector out;
    int seen;
    if (local != 0) {
        Eva::EmFrustum frustum;
        frustum.SetPerspectiveFovLH(camera->GetFovY(), camera->GetAspect(), camera->GetNearClip(),
                                    *reinterpret_cast<const float*>(reinterpret_cast<const unsigned char*>(mob) + 0x238));
        seen = Eva::emCalcViewFrustumCulling(&out, &Eva::EmMathConst::mIdentity, &camera->GetViewMatrix(), &frustum,
                                             reinterpret_cast<const Eva::EMG_BOUNDING*>(&ball));
    } else {
        Eva::EmVector at;
        at.v = _mm_add_ps(mob->GetDir().v, mob->m_snapshot400.m_center30.v);
        Eva::EmMatrix view;
        MobMatrixLookAt(&view, &mob->m_snapshot400.m_center30, &at, &Eva::EmMathConst::vUp);
        seen = Eva::emCalcViewFrustumCulling(&out, &Eva::EmMathConst::mIdentity, &view,
                                             reinterpret_cast<const Eva::EmFrustum*>(reinterpret_cast<const unsigned char*>(mob) + 0x23c),
                                             reinterpret_cast<const Eva::EMG_BOUNDING*>(&ball));
    }
    if (seen == 0) {
        return 0;
    }
    if (local != 0) {
        return sub_1401441a0(&camera->GetPosition(), &pos, 0x1c) != 0 ? 0 : 1;
    }
    return sub_1401441a0(&mob->m_snapshot400.m_center30, &pos, 0x1c) != 0 ? 0 : 1;
}

int MobStateUtil::IsMobIndex(unsigned int index) { return index <= 13; }

int MobStateUtil::IsCombiWith(Mob* mob, const Mob* other) {
    if (mob != nullptr && other != nullptr && IsCombiAttackerInline(mob) && IsCombiAttackerInline(other)) {
        MobUtilCombi* combi = reinterpret_cast<MobUtilCombi*>(&mob->m_sub_b10);
        if (combi != nullptr && (combi->sub_140107470() == other || combi->sub_1401074a0() == other)) {
            return 1;
        }
    }
    return 0;
}

int MobStateUtil::IsStaggerState(unsigned int state) {
    switch (state) {
    case MOB_STATE_DAMAGE:
    case MOB_STATE_GUARD_BREAK:
    case MOB_STATE_YOROKE_DAMAGE:
    case MOB_STATE_WALL_DOWN:
    case MOB_STATE_KUZURE_DOWN:
    case MOB_STATE_SQUASH_DOWN:
        return 1;
    }
    return 0;
}

int MobStateUtil::IsAirDamageState(int state) {
    switch (state) {
    case MOB_STATE_DAMAGE_AIR:
    case MOB_STATE_FLOAT_DOWN:
    case MOB_STATE_BLOW_DOWN:
    case MOB_STATE_SPIN_DOWN:
        return 1;
    }
    return 0;
}

int MobStateUtil::IsInLockSkill(const Mob* mob) {
    if (mob != nullptr) {
        switch (mob->m_sub11d0.m_state3f0) {
        case MOB_STATE_LOCK_SKILL:
        case MOB_STATE_LOCK_SKILL_DAMAGE:
            return 1;
        }
    }
    return 0;
}

int MobStateUtil::IsTargetShown(Mob* mob) {
    if (mob == nullptr) {
        return 0;
    }
    if ((mob->m_flags68 & 0x10) != 0 && mob->m_sub1fd0.HasFighter()) {
        return 0;
    }
    if (HidesTargetInline(mob)) {
        return 0;
    }
    if (mob->GetSlotCount() != 0) {
        return 0;
    }
    int bacId = mob->m_sub11d0.m_bacId0b8;
    int skill = mob->GetSkillType();
    switch (bacId) {
    case 0x19a:
    case 0x19f:
    case 0x1a5:
    case 0x1aa:
        if (skill == -1) {
            return 0;
        }
        break;
    }
    switch (dat_14157f168->GetIndex(nullptr)) {
    case 2:
    case 3:
        return 0;
    }
    return 1;
}

int MobStateUtil::IsTurnedMove(const Mob* mob, int bacId) {
    int action = mob->GetRelation()->GetLinkedAction(bacId);
    for (int i = 0; i < 5; ++i) {
        if (action == g_mob_turned_moves[i].m_to02) {
            return 1;
        }
    }
    return 0;
}

int MobStateUtil::IsLinkedMove(const Mob* mob, int bacId) {
    int action = mob->GetRelation()->GetLinkedAction(bacId);
    for (int i = 0; i < 4; ++i) {
        if (action == g_mob_linked_moves[i].m_from00 || action == g_mob_linked_moves[i].m_to02) {
            return 1;
        }
    }
    return 0;
}

int MobStateUtil::IsPlainMove(const Mob* mob) {
    if (mob == nullptr) {
        return 0;
    }
    switch (mob->m_sub11d0.m_state3f0) {
    case MOB_STATE_FW:
    case MOB_STATE_RUN:
    case MOB_STATE_JUMP:
    case MOB_STATE_RISE:
    case MOB_STATE_FALL:
    case MOB_STATE_SUITE_HEIGHT:
    case MOB_STATE_BOOST_DASH:
    case MOB_STATE_GUARD:
    case MOB_STATE_SHOOTING_FW:
    case MOB_STATE_BOUND:
    case MOB_STATE_DOWN:
    case MOB_STATE_WAKEUP:
    case MOB_STATE_DOWN_RECOVERY:
    case MOB_STATE_GUARD_BREAK:
    case MOB_STATE_SWAY:
    case MOB_STATE_SWAY_SKILL:
    case MOB_STATE_BLOW_DOWN:
    case MOB_STATE_SPIN_DOWN:
    case MOB_STATE_WALL_DOWN:
    case MOB_STATE_KUZURE_DOWN:
    case MOB_STATE_SQUASH_DOWN:
    case MOB_STATE_STUN:
    case MOB_STATE_TAIYOU:
    case MOB_STATE_SHOCK_DAMAGE:
    case MOB_STATE_SLEEP_DAMAGE:
    case MOB_STATE_PARALYSIS_DAMAGE:
    case MOB_STATE_FLASH_REVIVE:
        return 1;
    }
    switch (mob->m_sub11d0.m_bacId0b8) {
    case 166: case 167: case 185: case 186: case 187: case 192: case 200: case 201: case 204: case 219:
    case 264: case 265: case 266: case 267: case 268: case 273: case 274: case 275: case 276:
    case 410: case 411: case 415: case 425: case 430: case 435: case 603: case 604:
    case 700: case 701: case 702: case 703: case 704: case 705: case 706: case 707: case 708:
    case 710: case 711: case 713: case 714: case 716: case 717:
    case 750: case 751: case 752: case 753: case 754: case 755: case 756: case 757: case 758: case 759: case 760:
    case 761: case 762:
        return 1;
    }
    return 0;
}

__forceinline int MobStateUtil::IsSkillStateInline(int state) {
    switch (state) {
    case MOB_STATE_SKILL:
    case MOB_STATE_LOCK_SKILL:
        return 1;
    }
    return 0;
}

int MobStateUtil::IsSkillState(int state) { return IsSkillStateInline(state); }

int MobStateUtil::IsUsingSkill(const Mob* mob) {
    if (mob == nullptr) {
        return 0;
    }
    return IsSkillStateInline(mob->m_sub11d0.m_state3f0);
}

void MobStateUtil::Restart(Mob* mob) {
    if (mob == nullptr) {
        return;
    }
    if ((mob->m_stats0b0.m_flags00 & kFormActive) != 0) {
        reinterpret_cast<MobUtilAura*>(mob->m_aura_a00)->sub_140102370(2, 0);
    }
    mob->RevertForm(1, 0);
    mob->vf60();
    dat_14157f960->Update(mob, 0);
    Command* command = mob->GetCommand();
    if (command != nullptr) {
        command->ClearInputRing();
        command->ResetBcmState();
        command->ClearHoldCancelState();
    }
    mob->m_sub1fd0.Focus(0, -1, 30.0f);
    mob->EmptyList6678();
    mob->m_bad_status.m_obj1f8->Func11CCB0();
    if (mob->m_owned4e0 != nullptr) {
        sub_140140210(mob->m_owned4e0, 1);
    }
}

int MobStateUtil::GetTurnedMove(int bacId) {
    switch (bacId) {
    case 3:
        return g_mob_turned_moves[1].m_from00;
    case 4:
        return g_mob_turned_moves[2].m_from00;
    case 5:
        return g_mob_turned_moves[3].m_from00;
    case 6:
        return g_mob_turned_moves[4].m_from00;
    }
    return -1;
}

void MobStateUtil::ReadVelocity(Mob* mob) {
    if (mob == nullptr) {
        return;
    }
    const Eva::EmVector zero = Eva::EmMathConst::vZero;
    Eva::EmVector velocity = zero;
    Eva::EmVector accel = zero;
    CalcThrow(mob, &velocity, &accel);
    mob->m_velocity1a90 = velocity;
    mob->m_vec1aa0 = accel;
}

int MobStateUtil::GetPart(const MobPartRow* row, int index, int* id, int* place) {
    if (row == nullptr) {
        return 0;
    }
    if ((row->m_flags58 & 4) != 0) {
        *id = row->m_ids40[index];
        *place = row->m_first3a + index;
        return 1;
    }
    *id = row->m_ids40[0];
    *place = row->m_first3a + index;
    if (row->m_ids40[0] > -1) {
        *id += index;
    }
    return 1;
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
