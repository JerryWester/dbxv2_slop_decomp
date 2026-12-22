#include "Game/Battle/CameraEvent.h"
#include "Game/Battle/BattleEventCamera.h"
#include "Game/Battle/CameraInternal.h"
#include "Game/Common/Chara.h"
#include "Game/Common/CommonSceneShadow.h"
#include "Game/Common/FrameTiming.h"
#include "Game/Common/Scene.h"
#include "Game/Quest/QSTResourceManager.h"
#include "MassPtcl/MassiveParticlesInterface.h"
#include "XG/DateTime.h"
#include <float.h>

void sub_140032a20(char* output, const char* format, ...);
void sub_140079ff0(XG::Eva::EmMatrix* m, const XG::Eva::EmVector* offset);  // moves the matrix

namespace XG { namespace Game { 
int sub_14028fea0(const char* name);  // id of a bone (GUESS)

namespace Quest {
const char* GetSpawnName(int stage, int area);  // sub_1408155d0
}

namespace Battle {

// Sums that differ in which side is copied first.
static inline Eva::EmVector AddTo(const Eva::EmVector& a, Eva::EmVector b) {
    b.v = _mm_add_ps(a.v, b.v);
    return b;
}
static inline Eva::EmVector AddBoth(const Eva::EmVector& a, const Eva::EmVector& b) {
    Eva::EmVector r = a;
    const Eva::EmVector other = b;
    r.v = _mm_add_ps(r.v, other.v);
    return r;
}
static inline void Scale(Eva::EmVector* v, float rate) { v->v = _mm_mul_ps(v->v, _mm_set1_ps(rate)); }
static inline void Move(Eva::EmVector* v, const Eva::EmVector& step) { v->v = _mm_add_ps(step.v, v->v); }
static inline Eva::EmVector SubBoth(const Eva::EmVector& a, const Eva::EmVector& b) {
    Eva::EmVector r = a;
    r.v = _mm_sub_ps(r.v, b.v);
    return r;
}

// The step of one frame, for steps given at the nominal frame rate.
static inline Eva::EmVector GetFrameStep(const Eva::EmVector& step) {
    const float nominal = Common::GetNominalFrameRate();
    Eva::EmVector r;
    r.v = _mm_div_ps(_mm_mul_ps(_mm_set1_ps(nominal), step.v), _mm_set1_ps(Common::GetEffectiveFrameRate()));
    return r;
}

// Partial views of other classes; names are GUESSES.
struct EventCameraFlags {
    unsigned char unk000[0xc8];
    int IsSet(int bit) const { return m_flags0c8 >> bit & 1; }
    unsigned __int64 m_flags0c8;
};
extern EventCameraFlags* g_1415681b8;
struct CameraMapNode {
    unsigned char unk000[0xa0];
    Eva::EmMatrix m_world0a0;
};
extern std::vector<void*> g_141587a58;  // the loaded stages
// Finds a node of the stage, with its position and direction.
CameraMapNode* sub_140279a10(const char* name, void* map, Eva::EmVector* position, Eva::EmVector* direction);
void sub_140096150(const Mob* mob, Eva::EmMatrix* out);  // world matrix of the mob
int sub_1400b94f0(CameraMobManager* manager, unsigned int flags);
void sub_1400b9c80(CameraMobManager* manager, float dt);

struct CameraStageView {
    int unk00;
    float offset04[3];
    float angles10[3];
    float fovY1c;
};
struct CameraStageViewTable;
struct CameraStageViews {
    int GetMatrix(int index, Eva::EmMatrix* out);  // sub_14018b8e0
    CameraStageViewTable* GetTable();              // sub_14018b820
};
const CameraStageView* sub_14085ee20(CameraStageViewTable* table, int index);

static inline unsigned int GetTimeSeed() {
    DateTime date;
    _FILETIME now;
    GetTickTimeLocal(now);
    ConvertDateTime(now, date);
    return (date.millisecond << 16) | date.second;
}
static inline void SetPoint(Eva::EmVector* out, const float* values) {
    out->v = _mm_setr_ps(values[0], values[1], values[2], 1.0f);
}
static inline int IsEqual(const Eva::EmVector& a, const Eva::EmVector& b) {
    return a.x == b.x && a.y == b.y && a.z == b.z && a.w == b.w;
}
static inline int IsZero(const Eva::EmVector& v) {
    Eva::EmVector dir = v;
    dir.w = 0.0f;
    if (IsEqual(dir, Eva::EmMathConst::vZero)) return 1;
    return 0;
}
static __forceinline Eva::EmMatrix Multiply(const Eva::EmMatrix& a, const Eva::EmMatrix& b) {
    Eva::EmMatrix out = a;
    for (int i = 0; i < 4; ++i) {
        const Eva::EmVector row = out.Row(i);
        const float w = row.w, y = row.y, z = row.z, x = row.x;
        out.r[i] = _mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(z), b.r[2]), _mm_mul_ps(_mm_set1_ps(w), b.r[3])),
                              _mm_add_ps(_mm_mul_ps(_mm_set1_ps(y), b.r[1]), _mm_mul_ps(_mm_set1_ps(x), b.r[0])));
    }
    return out;
}
static __forceinline void Turn(Eva::EmVector* v, const Eva::EmMatrix& m) {
    v->v = _mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(v->y), m.r[1]), _mm_mul_ps(_mm_set1_ps(v->x), m.r[0])),
                      _mm_mul_ps(_mm_set1_ps(v->z), m.r[2]));
}

// Turns around x, then y, then z.
static void SetRotationXYZ(Eva::EmMatrix* m, float x, float y, float z) {
    SetIdentity(m);
    const float sx = sinf(x);
    const float cx = cosf(x);
    const float sy = sinf(y);
    const float cy = cosf(y);
    const float sz = sinf(z);
    const float cz = cosf(z);
    m->m[0][0] = cz * cy;
    m->m[0][1] = sz * cy;
    m->m[0][2] = -sy;
    m->m[1][0] = sy * sx * cz - sz * cx;
    m->m[1][1] = sy * sx * sz + cz * cx;
    m->m[1][2] = cy * sx;
    m->m[2][0] = sy * cx * cz + sz * sx;
    m->m[2][1] = sz * sy * cx - cz * sx;
    m->m[2][2] = cy * cx;
}

// Point on a cubic Bezier curve.
static float GetCurvePoint(float p0, float p1, float p2, float p3, float t) {
    t = Max(Min(t, 1.0f), 0.0f);
    const float u = 1.0f - t;
    const float uu = u * u;
    const float tt = t * t;
    return uu * u * p0 + p1 * 3.0f * t * uu + p2 * 3.0f * tt * u + tt * t * p3;
}

// Kind 1 starts fast, kind 2 ends fast, kind 3 does both slowly.
struct CameraCurve {
    static __forceinline Eva::EmVector GetQuadratic(const Eva::EmVector& a, const Eva::EmVector& middle, const Eva::EmVector& b, float t) {
        t = Min(Max(t, 0.0f), 1.0f);
        const float u = 1.0f - t;
        const float uu = u * u;
        const float ut = (u + u) * t;
        const float tt = t * t;
        Eva::EmVector r = Eva::EmMathConst::vW;
        r.x = ut * middle.x + uu * a.x + tt * b.x;
        r.y = ut * middle.y + uu * a.y + tt * b.y;
        r.z = ut * middle.z + uu * a.z + tt * b.z;
        return r;
    }
    static __forceinline Eva::EmVector GetCubic(const Eva::EmVector& a, const Eva::EmVector& b, float t) {
        Eva::EmVector r = Eva::EmMathConst::vW;
        const float x = GetCurvePoint(a.x, a.x, b.x, b.x, t);
        const float y = GetCurvePoint(a.y, a.y, b.y, b.y, t);
        const float z = GetCurvePoint(a.z, a.z, b.z, b.z, t);
        r.x = x;
        r.y = y;
        r.z = z;
        return r;
    }
};

static __forceinline float GetRandomOffset(const Eva::EmRandom& random, float strength) {
    return random.GetFlt() * strength - strength * 0.5f;
}

static __forceinline Eva::EmVector GetRandomVector(const Eva::EmRandom& random, const float& strength) {
    return Eva::EmVector(GetRandomOffset(random, strength), GetRandomOffset(random, strength),
                         GetRandomOffset(random, strength), 1.0f);
}

// Position, direction and field of view of a stored view of the stage.
static void GetStageView(int index, const Eva::EmVector* offset, const Eva::EmVector* angles, const float* fovY,
                         Eva::EmVector* outPosition, Eva::EmVector* outDirection, float* outFovY) {
    int hasMatrix = 0;
    int hasView = 0;
    Eva::EmMatrix stage;
    Eva::EmVector viewOffset;
    Eva::EmVector viewAngles;
    float viewFovY;
    CameraStageViews* views = g_1415681c0->m_stageViewsf3f8;
    if (views) {
        hasMatrix = views->GetMatrix(index, &stage);
        CameraStageViewTable* table = views->GetTable();
        if (table) {
            const CameraStageView* view = sub_14085ee20(table, index);
            if (view) {
                hasView = 1;
                viewOffset.x = view->offset04[0];
                viewOffset.y = view->offset04[1];
                viewOffset.z = view->offset04[2];
                viewAngles.x = view->angles10[0];
                viewAngles.y = view->angles10[1];
                viewAngles.z = view->angles10[2];
                viewAngles.w = 0.0f;
                viewFovY = view->fovY1c;
            }
        }
    }
    if (outPosition) {
        Eva::EmMatrix world = Eva::EmMathConst::mIdentity;
        Eva::EmMatrix local = Eva::EmMathConst::mIdentity;
        if (hasMatrix) world = stage;
        if (hasView && hasMatrix) {
            for (int i = 0; i < 4; ++i) {
                local.m[i][0] += local.m[i][3] * viewOffset.x;
                local.m[i][1] += local.m[i][3] * viewOffset.y;
                local.m[i][2] += local.m[i][3] * viewOffset.z;
            }
        }
        if (offset) sub_140079ff0(&local, offset);
        *outPosition = Multiply(local, world).Row(3);
    }
    if (outDirection) {
        Eva::EmMatrix world = Eva::EmMathConst::mIdentity;
        Eva::EmMatrix local = Eva::EmMathConst::mIdentity;
        if (hasMatrix) {
            world = stage;
            world.Row(3) = Eva::EmMathConst::vW;
        }
        Eva::EmVector turn;
        turn.v = _mm_setzero_ps();
        if (hasView && hasMatrix) turn = viewAngles;
        if (angles) turn = Add(turn, *angles);
        const float sy = sinf(turn.y * kDegToRad);
        const float cy = cosf(turn.y * kDegToRad);
        const float sx = sinf(turn.x * kDegToRad);
        const float cx = cosf(turn.x * kDegToRad);
        Eva::EmVector front;
        front.x = (local.m[2][0] * cy + local.m[0][0] * sy) * cx - local.m[1][0] * sx;
        front.y = (local.m[2][1] * cy + local.m[0][1] * sy) * cx - local.m[1][1] * sx;
        front.z = (local.m[2][2] * cy + local.m[0][2] * sy) * cx - local.m[1][2] * sx;
        front.w = local.m[2][3];
        local.Row(2) = front;
        *outDirection = Multiply(local, world).Row(2);
    }
    if (outFovY) {
        *outFovY = 0.0f;
        if (hasView) *outFovY = viewFovY;
        if (angles) *outFovY += *fovY;  // tests the angles, not the field of view
    }
}

inline void BattleEventCamera_base::Tick() {
    const float frames = Common::GetFrameDelta() * 60.0f;
    if (m_data08->frames04 >= 0) m_time10 -= frames;
}
static __forceinline float GetMobScale(int index) {
    Mob* mob = g_1415681c0->GetMob(index);
    if (!mob) return 1.0f;
    if (!View(mob)->m_body4d8) return 1.0f;
    return View(mob)->m_body4d8->GetCameraScale();
}
static __forceinline void ScaleUp(Eva::EmVector& v, float scale) {
    if (scale > 1.0f) v = Mul(scale, v);
}
__forceinline void BattleEventCamera_base::TurnPoints(const Eva::EmMatrix& world, const Eva::EmMatrix& turn) {
    Turn(&m_position70, Multiply(world, turn));
    Turn(&m_positionEnd80, Multiply(world, turn));
    Turn(&m_interest50, Multiply(world, turn));
    Turn(&m_interestEnd60, Multiply(world, turn));
}

BattleEventCamera_base::BattleEventCamera_base(const BattleEventCameraData* data)
    : m_mobIndexa0(0) {
    m_data08 = data;
    m_time10 = 0.0f;
    m_duration14 = 0.0f;
    m_step20 = Eva::EmMathConst::vW;
    m_interestStep30 = Eva::EmMathConst::vW;
    m_interest50 = Eva::EmMathConst::vW;
    m_interestEnd60 = Eva::EmMathConst::vW;
    m_position70 = Eva::EmMathConst::vW;
    m_positionEnd80 = Eva::EmMathConst::vW;
    m_startFrame98 = data->startFrame00;
    m_endFrame9c = data->endFrame02;
    m_mobFlagsa4 = 0;
    m_oldFovY40 = -1.0f;
    CameraSlot* slot = g_14157f168->GetSlot(4);
    const float fovY = data->fovY4c;
    m_camera90 = slot->GetCamera();
    if (m_camera90 && fovY > 0.0f) {
        m_oldFovY40 = m_camera90->GetFovY();
        m_camera90->SetFovY(fovY * kDegToRad);
    }
}

inline BattleEventCamera_base::~BattleEventCamera_base() {
    if (g_14157f168 && g_14157f168->m_system08 && m_camera90 && m_oldFovY40 > 0.0f) {
        m_camera90->SetFovY(m_oldFovY40);
    }
}

Eva::EmVector BattleEventCamera_base::GetStep(const Eva::EmVector& from, const Eva::EmVector& to) const {
    Eva::EmVector step(Eva::EmMathConst::vW);
    Eva::EmVector* p = &step;
    p->v = _mm_sub_ps(to.v, from.v);
    NormalizeParts(p);
    const Eva::EmVector way = Sub(from, to);
    const float x = way.x, y = way.y, z = way.z;
    float length = sqrtf(x * x + y * y + z * z);
    if (m_time10 > 1.0f) length /= m_time10;
    step.v = _mm_mul_ps(_mm_set1_ps(length), step.v);
    return step;
}

Eva::EmVector BattleEventCamera_base::GetMobPosition(int mobIndex, int part) const {
    Mob* mob = g_1415681c0->GetMob(mobIndex);
    const char* name = "";
    switch (part) {
    case 0: name = GetCharaNodeSlotName(2); break;
    case 1: name = GetCharaNodeSlotName(3); break;
    case 2: name = GetCharaNodeSlotName(4); break;
    case 3: name = GetCharaNodeSlotName(0); break;
    }
    Eva::EmVector position = Eva::EmMathConst::vW;
    if (mob) {
        CameraMobBody* body = View(mob)->m_body4d8;
        if (body) body->GetBonePosition(&position, sub_14028fea0(name));
    }
    return position;
}

int BattleEventCamera_base::LoadPoints() {
    SetPoint(&m_interest50, m_data08->interest10);
    SetPoint(&m_interestEnd60, m_data08->interestEnd1c);
    SetPoint(&m_position70, m_data08->position28);
    SetPoint(&m_positionEnd80, m_data08->positionEnd34);
    int same = 0;
    // Never looks at the place it is at.
    if (IsEqual(m_position70, m_interest50)) {
        m_interest50.y += 1.0f;
        same = 1;
    }
    if (IsEqual(m_positionEnd80, m_interestEnd60)) {
        m_interestEnd60.y += 1.0f;
        same = 1;
    }
    if (same) return 0;
    return 1;
}

void BattleEventCamera_base::StartTimer() {
    const short frames = m_data08->frames04;
    if (frames > 0) {
        m_time10 = frames;
        m_duration14 = Common::GetRenderFrameRate() * (1.0f / 60.0f) * m_time10;
        m_time10 = m_duration14;
    } else {
        const float length = static_cast<float>(m_endFrame9c - m_startFrame98);
        m_time10 = length;
        m_duration14 = Common::GetRenderFrameRate() * (1.0f / 30.0f) * length;
        m_time10 = m_duration14;
    }
}

BattleEventCamera_Original::BattleEventCamera_Original(const BattleEventCameraData* data)
    : BattleEventCamera_base(data), m_kindb0(0.0f) {}

void BattleEventCamera_Original::Start() {
    StartTimer();
    if (!LoadPoints()) {
        Stop();
        return;
    }
    // From 100 on the curve starts in the same frame.
    float kind = m_data08->params40[0];
    if (kind >= 100.0f) kind = fmodf(kind, 100.0f);
    m_kindb0 = kind;
    if (kind == 1.0f || kind == 2.0f || kind == 3.0f) {
        if (m_data08->params40[0] - m_kindb0 == 100.0f) Update();
        return;
    }
    m_interestStep30 = GetStep(m_interest50, m_interestEnd60);
    m_step20 = GetStep(m_position70, m_positionEnd80);
    m_camera90->SetInterest(AddTo(m_interestStep30, m_interest50));
    m_camera90->SetPosition(AddTo(m_step20, m_position70));
}

void BattleEventCamera_Original::Update() {
    if (m_time10 <= 0.0f) return;
    Tick();
    if (m_kindb0 == 1.0f || m_kindb0 == 2.0f || m_kindb0 == 3.0f) {
        const Eva::EmVector interest0 = m_interest50;
        const Eva::EmVector interest1 = m_interestEnd60;
        const Eva::EmVector position0 = m_position70;
        const Eva::EmVector position1 = m_positionEnd80;
        Eva::EmVector interest = Eva::EmMathConst::vW;
        Eva::EmVector position = Eva::EmMathConst::vW;
        const float t = m_duration14 > 0.0f ? 1.0f - m_time10 / m_duration14 : 0.0f;
        if (m_kindb0 == 1.0f || m_kindb0 == 2.0f) {
            const Eva::EmVector interestMiddle = m_kindb0 == 1.0f ? interest1 : interest0;
            const Eva::EmVector positionMiddle = m_kindb0 == 1.0f ? position1 : position0;
            interest = CameraCurve::GetQuadratic(interest0, interestMiddle, interest1, t);
            position = CameraCurve::GetQuadratic(position0, positionMiddle, position1, t);
        } else if (m_kindb0 == 3.0f) {
            interest = CameraCurve::GetCubic(interest0, interest1, t);
            position = CameraCurve::GetCubic(position0, position1, t);
        }
        m_camera90->SetInterest(interest);
        m_camera90->SetPosition(position);
    } else {
        m_camera90->SetInterest(Add(GetFrameStep(m_interestStep30), m_camera90->GetInterest()));
        m_camera90->SetPosition(Add(GetFrameStep(m_step20), m_camera90->GetPosition()));
    }
    if (m_time10 <= 0.0f) {
        m_camera90->SetInterest(m_interestEnd60);
        m_camera90->SetPosition(m_positionEnd80);
    }
}

BattleEventCamera_TargetFix::BattleEventCamera_TargetFix(const BattleEventCameraData* data) : BattleEventCamera_base(data) {}

void BattleEventCamera_TargetFix::Start() {
    Mob* mob = g_1415681c0->GetMob(m_mobIndexa0);
    if (mob) {
        StartTimer();
        if (LoadPoints()) {
            m_step20 = GetStep(m_position70, m_positionEnd80);
            m_camera90->SetInterest(Eva::EmVector(View(mob)->m_pos1a70));
            m_camera90->SetPosition(Add(m_position70, m_step20));
            return;
        }
    }
    Stop();
}

void BattleEventCamera_TargetFix::Update() {
    if (m_time10 <= 0.0f) return;
    Tick();
    const Eva::EmVector mob = GetMobPosition(m_mobIndexa0, m_data08->part0c);
    m_camera90->SetInterest(mob);
    m_camera90->SetPosition(AddTo(m_step20, m_camera90->GetPosition()));
    if (m_time10 <= 0.0f) m_camera90->SetPosition(m_positionEnd80);
}

BattleEventCamera_Linear::BattleEventCamera_Linear(const BattleEventCameraData* data) : BattleEventCamera_base(data) {}

void BattleEventCamera_Linear::Start() {
    StartTimer();
    if (!LoadPoints()) {
        Stop();
        return;
    }
    m_step20 = GetStep(m_position70, m_positionEnd80);
    m_camera90->SetInterest(AddTo(m_step20, m_interest50));
    m_camera90->SetPosition(AddTo(m_step20, m_position70));
}

void BattleEventCamera_Linear::Update() {
    if (m_time10 <= 0.0f) return;
    Tick();
    m_camera90->SetInterest(Add(m_camera90->GetInterest(), m_step20));
    m_camera90->SetPosition(Add(m_camera90->GetPosition(), m_step20));
    if (m_time10 <= 0.0f) {
        const Eva::EmVector way = Sub(m_positionEnd80, m_position70);
        m_camera90->SetInterest(Add(m_interest50, way));
        m_camera90->SetPosition(Add(m_position70, way));
    }
}

BattleEventCamera_MobOffset::BattleEventCamera_MobOffset(const BattleEventCameraData* data)
    : BattleEventCamera_base(data) {
    m_offsetb0 = Eva::EmMathConst::vW;
    m_movedc0 = Eva::EmMathConst::vW;
}

void BattleEventCamera_MobOffset::Start() {
    StartTimer();
    if (!LoadPoints()) {
        Stop();
        return;
    }
    m_step20 = GetStep(m_position70, m_positionEnd80);
    const Eva::EmVector mob = GetMobPosition(m_mobIndexa0, m_data08->part0c);
    m_offsetb0 = Sub(m_position70, mob);
    m_camera90->SetInterest(mob);
    m_camera90->SetPosition(AddBoth(m_step20, Add(mob, m_offsetb0)));
}

void BattleEventCamera_MobOffset::Update() {
    if (m_time10 <= 0.0f) return;
    Tick();
    const Eva::EmVector mob = GetMobPosition(m_mobIndexa0, m_data08->part0c);
    Move(&m_movedc0, m_step20);
    m_camera90->SetInterest(mob);
    m_camera90->SetPosition(AddBoth(m_movedc0, Add(m_offsetb0, mob)));
}

BattleEventCamera_MobLinear::BattleEventCamera_MobLinear(const BattleEventCameraData* data)
    : BattleEventCamera_base(data) {
    m_movedb0 = Eva::EmMathConst::vW;
    m_unkc0 = Eva::EmMathConst::vW;
}

void BattleEventCamera_MobLinear::Start() {
    Mob* mob = g_1415681c0->GetMob(m_mobIndexa0);
    if (mob) {
        StartTimer();
        if (LoadPoints()) {
            const Eva::EmVector center = GetMobPosition(m_mobIndexa0, m_data08->part0c);
            Eva::EmMatrix world;
            sub_140096150(mob, &world);
            Eva::EmMatrix turn;
            SetRotationXYZ(&turn, m_data08->params40[0], m_data08->params40[1], m_data08->params40[2]);
            ScaleUp(m_position70, GetMobScale(m_mobIndexa0));
            ScaleUp(m_positionEnd80, GetMobScale(m_mobIndexa0));
            Turn(&m_position70, Multiply(world, turn));
            Turn(&m_positionEnd80, Multiply(world, turn));
            Turn(&m_interest50, Multiply(world, turn));
            m_step20 = GetStep(m_position70, m_positionEnd80);
            m_interestStep30 = GetStep(m_interest50, m_interestEnd60);
            Move(&m_movedb0, m_step20);
            m_camera90->SetInterest(AddBoth(Add(center, m_interest50), m_movedb0));
            m_camera90->SetPosition(AddBoth(Add(center, m_position70), m_movedb0));
            return;
        }
    }
    Stop();
}

void BattleEventCamera_MobLinear::Update() {
    if (m_time10 <= 0.0f) return;
    Tick();
    const Eva::EmVector center = GetMobPosition(m_mobIndexa0, m_data08->part0c);
    Move(&m_movedb0, m_step20);
    m_camera90->SetInterest(Add(Add(m_interest50, center), m_movedb0));
    m_camera90->SetPosition(AddBoth(m_movedb0, Add(m_position70, center)));
}

BattleEventCamera_MobLinear2::BattleEventCamera_MobLinear2(const BattleEventCameraData* data)
    : BattleEventCamera_base(data) {
    m_movedb0 = Eva::EmMathConst::vW;
    m_interestMovedc0 = Eva::EmMathConst::vW;
}

void BattleEventCamera_MobLinear2::Start() {
    Mob* mob = g_1415681c0->GetMob(m_mobIndexa0);
    if (mob) {
        StartTimer();
        if (LoadPoints()) {
            const Eva::EmVector center = GetMobPosition(m_mobIndexa0, m_data08->part0c);
            Eva::EmMatrix world;
            sub_140096150(mob, &world);
            Eva::EmMatrix turn;
            SetRotationXYZ(&turn, m_data08->params40[0], m_data08->params40[1], m_data08->params40[2]);
            ScaleUp(m_position70, GetMobScale(m_mobIndexa0));
            ScaleUp(m_positionEnd80, GetMobScale(m_mobIndexa0));
            TurnPoints(world, turn);
            m_step20 = GetStep(m_position70, m_positionEnd80);
            m_interestStep30 = GetStep(m_interest50, m_interestEnd60);
            Move(&m_movedb0, m_step20);
            Move(&m_interestMovedc0, m_interestStep30);
            m_camera90->SetInterest(AddBoth(Add(center, m_interest50), m_interestMovedc0));
            m_camera90->SetPosition(AddBoth(Add(m_position70, center), m_movedb0));
            return;
        }
    }
    Stop();
}

void BattleEventCamera_MobLinear2::Update() {
    if (m_time10 <= 0.0f) return;
    Tick();
    const Eva::EmVector center = GetMobPosition(m_mobIndexa0, m_data08->part0c);
    Move(&m_movedb0, m_step20);
    Move(&m_interestMovedc0, m_interestStep30);
    m_camera90->SetInterest(Add(Add(m_interest50, center), m_interestMovedc0));
    m_camera90->SetPosition(AddBoth(m_movedb0, Add(m_position70, center)));
}

BattleEventCamera_Rotate::BattleEventCamera_Rotate(const BattleEventCameraData* data)
    : BattleEventCamera_base(data) {
    m_unkb0 = Eva::EmMathConst::vW;
    m_anglec0 = 0.0f;
    m_centerd0 = Eva::EmMathConst::vW;
}

void BattleEventCamera_Rotate::Start() {
    Mob* mob = g_1415681c0->GetMob(m_mobIndexa0);
    if (mob) {
        StartTimer();
        if (LoadPoints()) {
            m_centerd0 = GetMobPosition(m_mobIndexa0, m_data08->part0c);
            Eva::EmMatrix world;
            sub_140096150(mob, &world);
            Eva::EmMatrix turn;
            SetRotationXYZ(&turn, m_data08->params40[0], m_data08->params40[1], m_data08->params40[2]);
            ScaleUp(m_position70, GetMobScale(m_mobIndexa0));
            ScaleUp(m_positionEnd80, GetMobScale(m_mobIndexa0));
            Turn(&m_position70, Multiply(world, turn));
            Turn(&m_positionEnd80, Multiply(world, turn));
            Turn(&m_interest50, Multiply(world, turn));
            m_camera90->SetInterest(Add(m_centerd0, m_interest50));
            m_camera90->SetPosition(Add(m_centerd0, m_position70));
            return;
        }
    }
    Stop();
}

void BattleEventCamera_Rotate::Update() {
    if (m_time10 <= 0.0f) return;
    Tick();
    if (!(m_mobFlagsa4 & 0x800)) m_centerd0 = GetMobPosition(m_mobIndexa0, m_data08->part0c);
    Eva::EmVector position = m_camera90->GetPosition();
    m_anglec0 = m_data08->positionEnd34[0];
    m_anglec0 = Clamp(30.0f / Common::GetEffectiveFrameRate() * m_anglec0, -1.5707964f, 1.5707964f);
    Eva::EmMatrix turn;
    {
        Eva::EmVector up = m_camera90->GetUpVector();
        up.x += m_data08->positionEnd34[1];
        RotationAxis(&turn, &up, m_anglec0);
    }
    const Eva::EmVector way = TransformNormal(Sub(m_centerd0, m_camera90->GetPosition()), turn);
    const Eva::EmVector turned = Sub(m_centerd0, way);
    position.x = turned.x;
    position.y = turned.y;
    position.z = turned.z;
    position.w = 1.0f;
    m_camera90->SetInterest(Add(m_interest50, m_centerd0));
    m_camera90->SetPosition(position);
}

BattleEventCamera_Gate::BattleEventCamera_Gate(const BattleEventCameraData* data, int stage, int area)
    : BattleEventCamera_base(data) {
    m_movedb0 = Eva::EmMathConst::vW;
    m_interestMovedc0 = Eva::EmMathConst::vW;
    m_staged0 = stage;
    m_aread4 = area;
}

Eva::EmVector BattleEventCamera_Gate::GetGatePosition() {
    Eva::EmVector position = Eva::EmMathConst::vW;
    if (m_staged0 < 0 || m_aread4 < 0) {
        m_staged0 = m_data08->target08;
        m_aread4 = m_data08->part0c;
    }
    if (static_cast<int>(g_141587a58.size()) > 0) {
        void* map = g_141587a58[0];
        if (map) {
            const CameraMapNode* node = sub_140279a10(Quest::GetSpawnName(m_staged0, m_aread4), map, &position, nullptr);
            if (node) m_worlde0 = node->m_world0a0;
        }
    }
    return position;
}

void BattleEventCamera_Gate::Start() {
    StartTimer();
    if (!LoadPoints()) {
        Stop();
        return;
    }
    const Eva::EmVector center = GetGatePosition();
    const Eva::EmMatrix world = m_worlde0;
    Eva::EmMatrix turn;
    SetRotationXYZ(&turn, m_data08->params40[0], m_data08->params40[1], m_data08->params40[2]);
    TurnPoints(world, turn);
    m_step20 = GetStep(m_position70, m_positionEnd80);
    m_interestStep30 = GetStep(m_interest50, m_interestEnd60);
    Move(&m_movedb0, m_step20);
    Move(&m_interestMovedc0, m_interestStep30);
    m_camera90->SetInterest(AddBoth(Add(center, m_interest50), m_interestMovedc0));
    m_camera90->SetPosition(AddBoth(Add(center, m_position70), m_movedb0));
}

void BattleEventCamera_Gate::Update() {
    if (m_time10 <= 0.0f) return;
    Tick();
    const Eva::EmVector center = GetGatePosition();
    Eva::EmVector step = m_step20;
    Eva::EmVector interestStep = m_interestStep30;
    Scale(&step, 30.0f / Common::GetRenderFrameRate());
    Scale(&interestStep, 30.0f / Common::GetRenderFrameRate());
    Move(&m_movedb0, step);
    Move(&m_interestMovedc0, interestStep);
    m_camera90->SetInterest(Add(Add(m_interest50, center), m_interestMovedc0));
    m_camera90->SetPosition(AddBoth(m_movedb0, Add(m_position70, center)));
}

BattleEventCamera_Point::BattleEventCamera_Point(const BattleEventCameraData* data, int point)
    : BattleEventCamera_base(data), m_pointb0(point) {
    m_frontc0 = Eva::EmMathConst::vZero;
    m_centerd0 = Eva::EmMathConst::vZero;
    m_dire0 = Eva::EmMathConst::vX;
    m_movedf0 = Eva::EmMathConst::vZero;
    m_interestMoved100 = Eva::EmMathConst::vZero;
    m_world110 = Eva::EmMathConst::mIdentity;
}

void BattleEventCamera_Point::Start() {
    const float distance = m_data08->params40[0];
    char name[32];
    sub_140032a20(name, m_pointb0 >= 1000 ? "MSTSPASS_%d" : "TRESPASS_%d",
                  m_pointb0 >= 1000 ? m_pointb0 - 1000 : m_pointb0);
    const CameraMapNode* node = nullptr;
    Quest::QSTResourceManager* quest = Quest::QSTResourceManager::GetInstancePtr();
    if (quest) node = reinterpret_cast<const CameraMapNode*>(quest->GetLocator(name, nullptr, &m_centerd0, &m_dire0));
    if (node) {
        m_world110 = node->m_world0a0;
    } else {
        sub_140279a10(name, nullptr, &m_centerd0, &m_dire0);
    }
    NormalizeParts(&m_dire0);
    m_frontc0 = Add(m_centerd0, Mul(distance, m_dire0));
    StartTimer();
    if (!LoadPoints()) {
        Stop();
        return;
    }
    Turn(&m_position70, m_world110);
    Turn(&m_positionEnd80, m_world110);
    Turn(&m_interest50, m_world110);
    Turn(&m_interestEnd60, m_world110);
    m_step20 = GetStep(m_position70, m_positionEnd80);
    m_interestStep30 = GetStep(m_interest50, m_interestEnd60);
    Move(&m_movedf0, m_step20);
    Move(&m_interestMoved100, m_interestStep30);
    Eva::EmVector position = Add(Add(m_position70, m_frontc0), m_movedf0);
    Eva::EmVector interest = Add(Add(m_interest50, m_centerd0), m_interestMoved100);
    m_camera90->SetPosition(position);
    m_camera90->SetInterest(interest);
    position.w = 1.0f;
    interest.w = 1.0f;
    if (IsNear(position, interest, FLT_EPSILON)) {
        position.x += 1.0f;
        m_camera90->SetPosition(position);
    }
}

void BattleEventCamera_Point::Update() {
    if (m_time10 <= 0.0f) return;
    Tick();
    Eva::EmVector step = m_step20;
    Eva::EmVector interestStep = m_interestStep30;
    Scale(&step, 30.0f / Common::GetRenderFrameRate());
    Scale(&interestStep, 30.0f / Common::GetRenderFrameRate());
    Move(&m_movedf0, step);
    Move(&m_interestMoved100, interestStep);
    const Eva::EmVector newPosition = Add(Add(m_position70, m_frontc0), m_movedf0);
    Eva::EmVector position;
    position.x = newPosition.x;
    position.y = newPosition.y;
    position.z = newPosition.z;
    position.w = 1.0f;
    const Eva::EmVector newInterest = Add(Add(m_interest50, m_centerd0), m_interestMoved100);
    Eva::EmVector interest;
    interest.x = newInterest.x;
    interest.y = newInterest.y;
    interest.z = newInterest.z;
    interest.w = 1.0f;
    m_camera90->SetPosition(position);
    m_camera90->SetInterest(interest);
    if (IsNear(position, interest, FLT_EPSILON)) {
        position.x += 1.0f;
        m_camera90->SetPosition(position);
    }
}

BattleEventCamera_Vibrate::BattleEventCamera_Vibrate(const BattleEventCameraData* data)
    : BattleEventCamera_base(data), m_strengthb0(0.0f), m_strengthStepb4(0.0f), m_intervalb8(0) {
    m_randomc0.SetSeed(GetTimeSeed());
}

void BattleEventCamera_Vibrate::Start() {
    StartTimer();
    SetPoint(&m_interest50, m_data08->interest10);
    SetPoint(&m_position70, m_data08->position28);
    m_camera90->SetInterest(m_interest50);
    m_camera90->SetPosition(m_position70);
    m_strengthb0 = m_data08->params40[0];
    m_strengthStepb4 = m_data08->params40[1];
    m_intervalb8 = static_cast<int>(m_data08->params40[2]);
    if (m_intervalb8 < 1) m_intervalb8 = 1;
}

void BattleEventCamera_Vibrate::Update() {
    if (m_time10 <= 0.0f) return;
    Tick();
    if (static_cast<int>(m_time10) % m_intervalb8 == 0) {
        Eva::EmVector offset = Eva::EmMathConst::vW;
        if (m_strengthb0 != 0.0f) {
            offset = GetRandomVector(m_randomc0, m_strengthb0);
        }
        m_camera90->SetInterest(Add(offset, m_interest50));
        m_camera90->SetPosition(Add(m_position70, offset));
        if (g_14157f168) sub_1400b9c80(g_14157f168, 0.0f);
    }
    m_strengthb0 = Max(m_strengthStepb4 + m_strengthb0, 0.0f);
}

BattleEventCamera_Shake::BattleEventCamera_Shake(const BattleEventCameraData* data) : BattleEventCamera_base(data) {}

void BattleEventCamera_Shake::Start() {
    StartTimer();
    SetPoint(&m_interest50, m_data08->interest10);
    SetPoint(&m_position70, m_data08->position28);
    SetPoint(&m_positionEnd80, m_data08->positionEnd34);
    m_camera90->SetInterest(m_interest50);
    m_camera90->SetPosition(m_position70);
    m_camera90->Calculate();
    if (IsZero(m_positionEnd80)) {
        m_springb0.velocity10.v = _mm_sub_ps(m_interest50.v, m_position70.v);
        NormalizeParts(&m_springb0.velocity10);
    } else {
        m_springb0.velocity10 = m_positionEnd80;
        NormalizeParts(&m_springb0.velocity10);
    }
    m_springb0.velocity10.w = 1.0f;
    m_springb0.pull20 = m_data08->params40[0];
    m_springb0.keep24 = Clamp(m_data08->params40[1], 0.0f, 1.0f);
}

void BattleEventCamera_Shake::Update() {
    if (m_time10 <= 0.0f) return;
    Tick();
    m_springb0.velocity10.v = SubBoth(m_springb0.velocity10, Mul(m_springb0.pull20, m_springb0.offset00)).v;
    m_springb0.velocity10.v = Mul(m_springb0.keep24, m_springb0.velocity10).v;
    m_springb0.offset00.v = AddBoth(m_springb0.velocity10, m_springb0.offset00).v;
    m_springb0.offset00.w = 1.0f;
    m_camera90->SetInterest(Add(m_interest50, m_springb0.offset00));
    m_camera90->SetPosition(Add(m_position70, m_springb0.offset00));
}

BattleEventCamera_Roll::BattleEventCamera_Roll(const BattleEventCameraData* data) : BattleEventCamera_base(data) {
    m_oldRollb0 = m_camera90->GetRoll();
}
inline BattleEventCamera_Roll::~BattleEventCamera_Roll() {
    if (g_14157f168->m_system08) m_camera90->SetRoll(m_oldRollb0);
}
void BattleEventCamera_Roll::Start() { m_camera90->SetRoll(m_data08->params40[0] * kDegToRad); }
void BattleEventCamera_Roll::Update() { m_camera90->SetRoll(m_data08->params40[0] * kDegToRad); }
void BattleEventCamera_Roll::End() { m_camera90->SetRoll(m_oldRollb0); }

BattleEventCameraEx_MobLinear2Interp::BattleEventCameraEx_MobLinear2Interp(const BattleEventCameraData* data)
    : BattleEventCamera_base(data) {
    m_kindb0 = static_cast<int>(data->extra50[0]);
    m_movedc0 = Eva::EmMathConst::vW;
    m_interestMovedd0 = Eva::EmMathConst::vW;
    m_strengthe0 = data->extra50[1];
    m_strengthStepe4 = data->extra50[2];
    m_intervale8 = static_cast<int>(data->extra50[3]);
    if (m_intervale8 < 1) m_intervale8 = 1;
    m_randomf0.SetSeed(GetTimeSeed());
}

void BattleEventCameraEx_MobLinear2Interp::Start() {
    Mob* mob = g_1415681c0->GetMob(m_mobIndexa0);
    if (mob) {
        StartTimer();
        if (LoadPoints()) {
            Eva::EmMatrix world;
            sub_140096150(mob, &world);
            Eva::EmMatrix turn;
            SetRotationXYZ(&turn, m_data08->params40[0], m_data08->params40[1], m_data08->params40[2]);
            ScaleUp(m_position70, GetMobScale(m_mobIndexa0));
            ScaleUp(m_positionEnd80, GetMobScale(m_mobIndexa0));
            TurnPoints(world, turn);
            if (static_cast<unsigned int>(m_kindb0 - 1) > 2) {
                m_step20 = GetStep(m_position70, m_positionEnd80);
                m_interestStep30 = GetStep(m_interest50, m_interestEnd60);
                Move(&m_movedc0, m_step20);
                Move(&m_interestMovedd0, m_interestStep30);
                const Eva::EmVector center = GetMobPosition(m_mobIndexa0, m_data08->part0c);
                m_camera90->SetInterest(AddBoth(Add(center, m_interest50), m_interestMovedd0));
                m_camera90->SetPosition(AddBoth(Add(m_position70, center), m_movedc0));
            }
            return;
        }
    }
    Stop();
}

void BattleEventCameraEx_MobLinear2Interp::Update() {
    if (m_time10 <= 0.0f) return;
    Tick();
    const Eva::EmVector center = GetMobPosition(m_mobIndexa0, m_data08->part0c);
    Eva::EmVector offset = Eva::EmMathConst::vW;
    if (static_cast<int>(m_time10) % m_intervale8 == 0 && m_strengthe0 != 0.0f) {
        offset = GetRandomVector(m_randomf0, m_strengthe0);
    }
    m_strengthe0 = Max(m_strengthStepe4 + m_strengthe0, 0.0f);
    if (static_cast<unsigned int>(m_kindb0 - 1) > 2) {
        Move(&m_interestMovedd0, m_interestStep30);
        Move(&m_movedc0, m_step20);
        m_camera90->SetInterest(AddBoth(m_interestMovedd0, Add(m_interest50, Add(offset, center))));
        m_camera90->SetPosition(AddBoth(m_movedc0, Add(m_position70, Add(offset, center))));
    } else {
        const Eva::EmVector interest0 = m_interest50;
        const Eva::EmVector interest1 = m_interestEnd60;
        const Eva::EmVector position0 = m_position70;
        const Eva::EmVector position1 = m_positionEnd80;
        Eva::EmVector interest = Eva::EmMathConst::vW;
        Eva::EmVector position = interest;
        const float t = m_duration14 > 0.0f ? 1.0f - m_time10 / m_duration14 : 0.0f;
        if (m_kindb0 == 1 || m_kindb0 == 2) {
            const float kind = static_cast<float>(m_kindb0);
            const Eva::EmVector interestMiddle = kind == 1.0f ? interest1 : interest0;
            const Eva::EmVector positionMiddle = kind == 1.0f ? position1 : position0;
            interest = CameraCurve::GetQuadratic(interest0, interestMiddle, interest1, t);
            position = CameraCurve::GetQuadratic(position0, positionMiddle, position1, t);
        } else if (m_kindb0 == 3) {
            interest = CameraCurve::GetCubic(interest0, interest1, t);
            position = CameraCurve::GetCubic(position0, position1, t);
        }
        m_camera90->SetInterest(Add(interest, Add(offset, center)));
        m_camera90->SetPosition(Add(position, Add(offset, center)));
    }
    if (m_time10 <= 0.0f) {
        m_camera90->SetInterest(Add(m_interestEnd60, center));
        m_camera90->SetPosition(Add(m_positionEnd80, center));
    }
}

BattleEventCameraPreset_FixedLook::BattleEventCameraPreset_FixedLook(const BattleEventCameraData* data)
    : BattleEventCamera_base(data) {}

void BattleEventCameraPreset_FixedLook::Start() {
    Eva::EmVector offset;
    offset.x = m_data08->position28[0];
    offset.y = m_data08->position28[1];
    offset.z = m_data08->position28[2];
    offset.w = 0.0f;
    Eva::EmVector angles;
    angles.x = m_data08->interest10[0];
    angles.y = m_data08->interest10[1];
    angles.z = m_data08->interest10[2];
    angles.w = 0.0f;
    float fovY = m_data08->params40[0];
    Eva::EmVector direction;
    Eva::EmVector position;
    float viewFovY;
    GetStageView(m_data08->target08, &offset, &angles, &fovY, &position, &direction, &viewFovY);
    if (viewFovY > 0.0f && m_camera90) {
        direction = Add(position, direction);
        m_camera90->SetInterest(direction);
        m_camera90->SetPosition(position);
        if (m_oldFovY40 < 0.0f) {
            m_oldFovY40 = m_camera90->GetFovY();
            m_camera90->SetFovY(viewFovY * kDegToRad);
        }
    }
}

inline CameraEvent::~CameraEvent() {}

inline void CameraEvent::vf01() {
    m_positionRate040 = 1.0f;
    m_interestRate044 = 1.0f;
    m_word3a4 = 0;
    CameraBase::vf01();
}

CameraEvent::CameraEvent() : m_mode3a0(1), m_word3a4(0), m_checkGround3a8(0) { CameraEvent::vf01(); }

int CameraEvent::vf25() { return m_mode3a0; }

void CameraEvent::vf03(unsigned __int64 pad) { CameraBase::vf03(pad); }

void CameraEvent::vf26(int) { m_checkGround3a8 = 1; }

void CameraEvent::vf02(float, unsigned __int64, void*) {
    Eva::EmVector interest = m_camera008->GetInterest();
    Eva::EmVector position = m_camera008->GetPosition();
    if (!(g_1415681b8->IsSet(15)) && (!g_14157f168 || !sub_1400b94f0(g_14157f168, 0x8000))) {
        StopAtWall(&interest, &position, GetWallDistance(0));
        m_camera008->SetPosition(position);
    }
    if (IsSamePoint(position, interest, FLT_EPSILON)) {
        position.x += 0.2f;
        m_camera008->SetPosition(position);
    }
    if (g_1415681b8->IsSet(15)) {
        if (g_14157f5b8 && m_checkGround3a8) {
            sub_1402d1160(g_14157f5b8, 0, 0, -1, 0);
            m_checkGround3a8 = 0;
        }
    } else {
        UpdateUnderGround(m_checkGround3a8);
    }
    CopyCamera(m_prevCamera010, m_camera008);
}

// Changes the fog and shadows while the camera is below the ground.
void CameraEvent::UpdateUnderGround(int force) {
    EventCameraRequestOwner* owner = g_14157f5b8;
    if (!owner) return;
    const Eva::EmVector position = m_camera008->GetPosition();
    m_camera008->GetInterest();
    CameraRayHit hit;
    Eva::EmVector stop = Eva::EmMathConst::vZero;
    const Eva::EmVector from = position;
    Eva::EmVector to;
    to.x = position.x;
    to.y = -200.0f;
    to.z = position.z;
    to.w = position.w;
    if (sub_1401441f0(&from, &to, 0x1b, &stop, nullptr, &hit)) GetHitSurface(&hit);
    to.y = 200.0f;
    int under = 0;
    if (sub_1401441f0(&from, &to, 0x1b, &stop, nullptr, &hit) && GetHitSurface(&hit) == 6) under = 1;
    if (force || m_word2f8 != under) {
        if (under) {
            sub_1402d1160(owner, 1, 0, 0xfffdffff, 0);
        } else {
            sub_1402d1160(owner, 0, 0, -1, 0);
        }
    }
    Common::Scene* scene = Common::Scene::GetInstancePtr();
    if (scene) {
        Common::ShadowParam param;
        scene->GetShadowParam(param);
        param.force_scene_min_y = under ^ 1;
        scene->SetShadowParam(param);
    }
    if (under) {
        MassPtcl::MassiveParticlesInterface* particles = MassPtcl::MassiveParticlesInterface::GetInstancePtr();
        if (particles) particles->RequestSkipRender();
    }
    m_word2f8 = under;
}
}}}
