// Helpers the battle code shares.
#include "Game/Battle/BattleUtil.h"

#include <cmath>
#include <vector>
#include <xmmintrin.h>

#include "Eva/EmCamera.h"
#include "Game/Battle/AllstarBuffSetting.h"
#include "Game/Battle/Mob.h"
#include "Game/Battle/MobStateUtil.h"
#include "Game/Battle/MobVfxParam.h"
#include "XG/DateTime.h"
#include "XG/MapObject.h"
#include "XG/MapWorld.h"

namespace XG { namespace Game { namespace Battle {

void MatrixFromQuat(Eva::EmMatrix* out, const Eva::EmQuat* quat);  // 0x140096e50

// Views of objects other units own.
struct BattleUtilState {
    int Func182640();  // sub_140182640
    unsigned char m_pad00[0x34];
    int m_value34;
};
struct BattleUtilSystem {
    Mob* GetMob(int index) const { return static_cast<unsigned int>(index) < 14 ? m_mobs3a58[index] : nullptr; }
    unsigned char m_pad0000[0x24];
    unsigned int m_flags24;
    unsigned char m_pad0028[0x3960 - 0x28];
    MapWorld* m_map3960;
    unsigned char m_pad3968[0x3a58 - 0x3968];
    Mob* m_mobs3a58[14];
    unsigned char m_pad3ac8[0x4a68 - 0x3ac8];
    void* m_stage4a68;
    unsigned char m_pad4a70[0x10];
    BattleUtilState* m_state4a80;
};
struct BattleUtilEvent {
    unsigned char m_pad000[0x928];
    int m_kind928;
};
struct BattleUtilMode {
    virtual void vf00() = 0;
    virtual void vf01() = 0;
    virtual void vf02() = 0;
    virtual void vf03() = 0;
    virtual void vf04() = 0;
    virtual void vf05() = 0;
    virtual void vf06() = 0;
    virtual void vf07() = 0;
    virtual void vf08() = 0;
    virtual void vf09() = 0;
    virtual void vf10() = 0;
    virtual void vf11() = 0;
    virtual void vf12() = 0;
    virtual void vf13() = 0;
    virtual void vf14() = 0;
    virtual void vf15() = 0;
    virtual void vf16() = 0;
    virtual void vf17() = 0;
    virtual int GetMode() = 0;  // +0x90
    int IsAllstar() { return GetMode() == 7; }
};
struct BattleUtilAllstar {
    AllstarBuffSetting* GetBuffSetting();  // folded, 0x1402510f0
};
struct BattleUtilQuest {
    int IsAllstarMode() const { 
        if (m_modea00 != nullptr) {
            return m_modea00->IsAllstar();
        }
        return 0;
    }
    AllstarBuffSetting* GetAllstarBuffSetting() const { return IsAllstarMode() ? m_allstara20->GetBuffSetting() : nullptr; }
    unsigned char m_pad000[0xa00];
    BattleUtilMode* m_modea00;
    unsigned char m_pada08[0x18];
    BattleUtilAllstar* m_allstara20;
};
// What a ray hit (CameraRayHit of the cameras).
struct BattleUtilRayBody {
    BattleUtilRayBody() : m_body00(0xffffff), m_key04(0xffff), m_unk08(-1), m_surface0c(0), m_unk10(-1), m_unk18(nullptr) {}
    unsigned int m_body00;
    unsigned short m_key04;
    int m_unk08;
    int m_surface0c;
    int m_unk10;
    void* m_unk18;
};
struct BattleUtilRayHit {
    BattleUtilRayHit() {
        m_pos00.v = _mm_setzero_ps();
        m_normal10.v = _mm_setzero_ps();
        m_fraction20 = 3.40282e+38f;
        m_unk68 = nullptr;
    }
    int GetSurface();  // folded, 0x1402df4a0
    Eva::EmVector m_pos00;
    Eva::EmVector m_normal10;
    float m_fraction20;
    BattleUtilRayBody m_bodies28[2];
    void* m_unk68;
};
struct BattleUtilMaterials {
    __int64 GetMaterial(const BattleUtilRayHit* hit);  // sub_14030a180, what the ground is made of
};
struct BattleUtilStage {
    unsigned char m_pad00[0x70];
    BattleUtilMaterials* m_materials70;
};
// GUESS: the random generator can be replaced, its second virtual function sets the seed.
struct BattleUtilRandom {
    virtual void vf00() = 0;
    virtual void SetSeed(unsigned int seed) = 0;
};
int BattleUtilCastRay(const Eva::EmVector* from, const Eva::EmVector* to, int layers, Eva::EmVector* pos,
                      Eva::EmVector* normal, BattleUtilRayHit* hit);  // sub_1401441f0
int BattleUtilCharaId(const char* code);                              // sub_140290000
extern BattleUtilSystem* g_battle_util_system;           // dat_1415681c0
extern BattleUtilQuest* g_battle_util_quest;             // dat_1415681b8
extern BattleUtilEvent* g_battle_util_event;             // dat_1415827e8
extern std::vector<BattleUtilStage*> g_battle_util_stages;  // dat_141587a58
extern float g_battle_util_front_cos;                    // dat_14148a268
extern float g_battle_util_back_cos;                     // dat_14148a26c

namespace {

const float kPi = 3.14159265f;

// Angles are kept as multiples of 2 pi / 65536.
__forceinline float QuantizeAngle(float angle) {
    float scaled = angle * 10430.378f;
    float rounded = scaled >= 0.0f ? scaled + 0.5f : scaled - 0.499999940f;
    return static_cast<float>(static_cast<unsigned short>(static_cast<int>(static_cast<float>(static_cast<int>(rounded))))) *
           9.58738019e-05f;
}
__forceinline float LengthOf(const Eva::EmVector& v) { return std::sqrt(v.y * v.y + v.x * v.x + v.z * v.z); }
__forceinline void MakeUnit(Eva::EmVector* v) {
    float length = LengthOf(*v);
    if (length != 0.0f) {
        v->v = _mm_mul_ps(v->v, _mm_set1_ps(1.0f / length));
    }
}
__forceinline void MakeLevelUnit(Eva::EmVector* v) {
    float length = std::sqrt(v->z * v->z + v->x * v->x);
    if (length != 0.0f) {
        v->v = _mm_mul_ps(v->v, _mm_set1_ps(1.0f / length));
    }
}
__forceinline float DotOf(const Eva::EmVector& a, const Eva::EmVector& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
__forceinline Eva::EmVector Cross(const Eva::EmVector& a, const Eva::EmVector& b) {
    return Eva::EmVector(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x, a.w);
}
__forceinline float ClampUnit(float value) {
    float clamped = -1.0f;
    if (value >= -1.0f) {
        clamped = value < 1.0f ? value : 1.0f;
    }
    return clamped;
}
__forceinline void CopyOf(Eva::EmVector* out, const Eva::EmVector& v) {
    out->x = v.x;
    out->y = v.y;
    out->z = v.z;
    out->w = v.w;
}
__forceinline int IsEvent24Inline() { return g_battle_util_event != nullptr && g_battle_util_event->m_kind928 == 0x18; }
// The z axis of a matrix.
__forceinline __m128 Forward(Eva::EmMatrix m) {
    return _mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(0.0f), m.r[1]), _mm_mul_ps(_mm_set1_ps(0.0f), m.r[0])),
                      _mm_mul_ps(_mm_set1_ps(1.0f), m.r[2]));
}

}  // namespace

float BattleUtil::LeanAngle(float angle) {
    float lean = QuantizeAngle(angle);
    float turned = lean;
    if (turned > kPi) {
        lean += -kPi * 2.0f;
        if (turned < kPi * 1.5f) {
            lean = turned - kPi * 1.5f;
        }
    } else if (turned > kPi * 0.5f) {
        lean = kPi * 0.5f - turned;
    }
    return lean;
}

float BattleUtil::NearestAngle(float from, float to) {
    float turn = to - from;
    if (turn > kPi) {
        to += -kPi * 2.0f;
    } else if (turn < -kPi) {
        to += kPi * 2.0f;
    }
    return to;
}

int BattleUtil::GetSide(const Eva::EmVector* dir, const Eva::EmVector* front) {
    Eva::EmVector flat = *dir;
    Eva::EmVector flatFront = *front;
    flat.y = 0.0f;
    flatFront.y = 0.0f;
    MakeLevelUnit(&flat);
    MakeLevelUnit(&flatFront);
    float cosine = DotOf(flat, flatFront);
    if (cosine > g_battle_util_front_cos) {
        return kSideFront;
    }
    if (cosine < g_battle_util_back_cos) {
        return kSideBack;
    }
    return Cross(flat, flatFront).y >= 0.0f ? kSideLeft : kSideRight;
}

int BattleUtil::IsBehind(const Eva::EmVector* dir, const Eva::EmVector* front) {
    Eva::EmVector flat = *dir;
    Eva::EmVector flatFront = *front;
    flat.y = 0.0f;
    flatFront.y = 0.0f;
    MakeLevelUnit(&flat);
    MakeLevelUnit(&flatFront);
    return DotOf(flat, flatFront) < 0.0f;
}

Eva::EmVector BattleUtil::StickToWorld(const Eva::EmCamera* camera, float x, float y) {
    if (camera != nullptr) {
        const Eva::EmVector& position = camera->GetPosition();
        Eva::EmVector view = camera->GetInterest() - position;
        Eva::EmVector front;
        CopyOf(&front, view);
        front.y = 0.0f;
        MakeLevelUnit(&front);
        Eva::EmVector side;
        side.v = _mm_mul_ps(Cross(Eva::EmMathConst::vUp, front).v, _mm_set1_ps(x));
        Eva::EmVector out;
        out.v = _mm_add_ps(_mm_mul_ps(_mm_set1_ps(y), front.v), side.v);
        return out;
    }
    Eva::EmVector stick;
    stick.x = x;
    stick.y = 0.0f;
    stick.z = y;
    stick.w = 1.0f;
    return stick;
}

int BattleUtil::GetHitSide(Mob* mob, const MobHitRecord* record, const Eva::EmVector* pos) {
    if (mob == nullptr || record == nullptr || record->m_table70 == nullptr) {
        return 0;
    }
    Eva::EmVector where = *reinterpret_cast<const Eva::EmVector*>(record->m_pos10);
    if (pos != nullptr) {
        where = *pos;
    }
    int kind = record->m_kindd8;
    int side = mob->vf74(&where, 0, record->m_table70->GetFlag(), kind == 1);
    if (MobStateUtil::GuardsByItself(mob, 0) && ((mob->m_flags58 & 0x10) != 0 || side != 3 || kind == 1)) {
        side = 5;
    }
    return side;
}

void BattleUtil::QuatToAngles(const Eva::EmQuat* rotate, float* pitch, float* yaw) {
    if (pitch == nullptr && yaw == nullptr) {
        return;
    }
    Eva::EmMatrix matrix;
    MatrixFromQuat(&matrix, rotate);
    Eva::EmVector dir;
    dir.v = Forward(matrix);
    float length = LengthOf(dir);
    if (length != 0.0f) {
        dir.v = _mm_mul_ps(_mm_set1_ps(1.0f / length), dir.v);
    }
    if (yaw != nullptr) {
        *yaw = QuantizeAngle(std::atan2(dir.x, dir.z));
    }
    if (pitch != nullptr) {
        *pitch = std::asin(-ClampUnit(dir.y));
    }
}

void BattleUtil::DirToAngles(const Eva::EmVector* dir, const float* offset, float* pitch, float* yaw) {
    Eva::EmVector unit = *dir;
    MakeUnit(&unit);
    if (yaw != nullptr) {
        float angle = std::atan2(unit.x, unit.z);
        if (offset != nullptr) {
            angle += offset[1];
        }
        *yaw = QuantizeAngle(angle);
    }
    if (pitch != nullptr) {
        float angle = std::asin(-ClampUnit(unit.y));
        if (offset != nullptr) {
            angle += offset[0];
        }
        *pitch = angle;
    }
}

int BattleUtil::IsOverVoid(Mob* mob) {
    if (!IsEvent24Inline() || mob == nullptr || mob->vf62()) {
        return 0;
    }
    if (mob->m_sub6430.m_checked0d0) {
        return mob->m_sub6430.m_altCancel0d4;
    }
    if ((g_battle_util_system == nullptr || g_battle_util_system->m_stage4a68 == nullptr) && g_battle_util_event == nullptr) {
        return 0;
    }
    if (static_cast<int>(g_battle_util_stages.size()) <= 0) {
        return 0;
    }
    BattleUtilStage* stage = g_battle_util_stages[0];
    if (stage == nullptr) {
        return 0;
    }
    BattleUtilMaterials* materials = stage->m_materials70;
    if (materials == nullptr || mob->m_owned4e0 == nullptr) {
        return 0;
    }
    Eva::EmVector pos = mob->m_owned4e0->GetPos();
    Eva::EmVector from;
    Eva::EmVector to;
    CopyOf(&from, pos);
    from.y = mob->m_stats0b0.m_radius250 * 0.5f + pos.y;
    CopyOf(&to, pos);
    to.y = pos.y - 200.0f;
    Eva::EmVector stop;
    Eva::EmVector normal;
    BattleUtilRayHit hit;
    if (BattleUtilCastRay(&from, &to, 0x1e, &stop, &normal, &hit)) {
        if (materials->GetMaterial(&hit) == 1 || stop.y < -0.1f) {
            return 1;
        }
    }
    return 0;
}

int BattleUtil::IsEvent24() { return IsEvent24Inline(); }

int BattleUtil::HitsCeiling(Mob* mob, float distance) {
    if (mob == nullptr || mob->m_owned4e0 == nullptr) {
        return 0;
    }
    Eva::EmVector way = mob->m_velocity1a90;
    const Eva::EmVector& still = Eva::EmMathConst::vW;
    if (way.x == still.x && way.y == still.y && way.z == still.z && way.w == still.w) {
        return 0;
    }
    MakeUnit(&way);
    Eva::EmVector reach;
    reach.v = _mm_mul_ps(way.v, _mm_set1_ps(200.0f));
    Eva::EmVector pos = mob->m_owned4e0->GetPos();
    Eva::EmVector from;
    CopyOf(&from, pos);
    from.y += mob->m_stats0b0.m_radius250;
    Eva::EmVector to;
    to.v = _mm_add_ps(pos.v, reach.v);
    Eva::EmVector stop;
    Eva::EmVector normal;
    BattleUtilRayHit hit;
    if (BattleUtilCastRay(&from, &to, 0x1f, &stop, &normal, &hit) && LengthOf(stop - from) < distance && normal.y <= -0.9f) {
        switch (hit.GetSurface()) {
        case 2:
        case 3:
            return 1;
        }
    }
    return 0;
}

int BattleUtil::IsDM2(Mob* mob) {
    static int id = BattleUtilCharaId("DM2");
    return mob->m_stats0b0.m_model0c == id;
}

int BattleUtil::IsInBattle(Mob* mob) {
    if (mob == nullptr || g_battle_util_system == nullptr) {
        return 0;
    }
    for (int i = 0; i < 14; ++i) {
        Mob* other = g_battle_util_system->GetMob(i);
        if (other != nullptr && other == mob) {
            return 1;
        }
    }
    return 0;
}

float BattleUtil::GetAllstarBuff(int kind) {
    BattleUtilQuest* quest = g_battle_util_quest;
    if (quest == nullptr || !quest->IsAllstarMode()) {
        return 0.0f;
    }
    AllstarBuffSetting* setting = quest->GetAllstarBuffSetting();
    if (setting != nullptr) {
        return setting->Func091950(kind);
    }
    return 0.0f;
}

Mob* BattleUtil::GetMob(int index) {
    if (index >= 0 && index <= 13 && g_battle_util_system != nullptr && (g_battle_util_system->m_flags24 & 0x10) != 0) {
        return g_battle_util_system->GetMob(index);
    }
    return nullptr;
}

MapObject* BattleUtil::GetStagePoint(const char* name, MapWorld* map, Eva::EmVector* pos, Eva::EmVector* dir) {
    if (name == nullptr) {
        return nullptr;
    }
    if (map == nullptr) {
        map = g_battle_util_system->m_map3960;
        if (map == nullptr) {
            return nullptr;
        }
    }
    MapObject* object = map->FindObject(name);
    if (object != nullptr) {
        const Eva::EmMatrix& matrix = object->m_matrix;
        if (pos != nullptr) {
            *pos = matrix.Row(3);
        }
        if (dir != nullptr) {
            dir->v = _mm_add_ps(Eva::EmMathConst::vW.v, Forward(matrix));
        }
    }
    return object;
}

int BattleUtil::IsKind1(int kind) { return kind == 1; }

int BattleUtil::Func279AD0() {
    BattleUtilState* state = nullptr;
    if (g_battle_util_system != nullptr) {
        state = g_battle_util_system->m_state4a80;
    }
    if (state != nullptr && state->m_value34 == 1) {
        return state->Func182640();
    }
    return 1;
}

int BattleUtil::IsLocalRule7(Mob* mob) {
    if (mob != nullptr && mob->IsLocalPlayer() && mob->m_stats0b0.IsRule7() && (mob->m_stats0b0.m_flags00 & 0x100) == 0) {
        return 1;
    }
    return 0;
}

void BattleUtil::SeedFromTime(Eva::EmRandom* random) {
    DateTime date;
    _FILETIME now;
    GetTickTimeLocal(now);
    ConvertDateTime(now, date);
    reinterpret_cast<BattleUtilRandom*>(random)->SetSeed((date.millisecond << 16) | date.second);
}

void BattleUtil::PlayEffect(MobVfxOwner* owner, int id) {
    MobVfxSystem* vfx = g_mob_vfx_system;
    if (vfx == nullptr) {
        return;
    }
    MobVfxParam param;
    param.m_owner08 = reinterpret_cast<Vfx::IVfxOwner*>(owner);
    param.m_effectId00 = -1;
    vfx->Play(&param, 3, id, 1, -1, -1);
}

} } }  // namespace XG::Game::Battle
