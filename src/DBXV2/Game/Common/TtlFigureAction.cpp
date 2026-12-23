#include "Game/Common/TtlFigureAction.h"
#include <cfloat>
#include <cmath>
#include <string>
#include "Eva/Skeleton.h"
#include "Game/Battle/Mob.h"
#include "Game/Common/TtlSoundUtil.h"
#include "Game/Event/TtlBattleCommon.h"
#include "Game/Vfx/TtlVfxUtil.h"
#include "XG/Heap.h"

int sub_140290000(const char* code);  // character code to id

// The target keeps the allocation helper as a separate function (0x14003de60).
extern template void* std::_Allocate<std::_New_alignof<XG::Game::Common::TtlFigureAction::SingleProc>,
                                     std::_Default_allocate_traits, 0>(size_t);
extern template std::basic_string<char>::basic_string(const char*);  // 0x14013c5c0

namespace XG {
namespace Game {
namespace Sound {

void SetCuePlaybackFlag(int bank, int flag);  // 0x1403636d0

}  // namespace Sound

namespace Vfx {

extern TtlVfxUtil* g_14158f3a8;

}  // namespace Vfx

namespace Battle {

// The members of Mob that are read here; they are private there.
struct FigureMobView {
    unsigned char m_unk0000[0x12a0];
    int m_frame;         // +0x12a0, 16.16 frame of the action
    unsigned char m_unk12a4[0x20];
    int m_end_frame;     // +0x12c4, 16.16
    unsigned char m_unk12c8[0x9e8];
    float m_yaw;         // +0x1cb0
};

inline const FigureMobView* GetView(const Mob* mob) { return reinterpret_cast<const FigureMobView*>(mob); }

}  // namespace Battle

namespace Event {

// Keeps the figures' places on the stage. GUESS.
struct TtlPlaceView {
    void Func89CFE0(int mob);                               // 0x14089cfe0
    void Func89D0A0(int mob, const Eva::EmVector& offset);  // 0x14089d0a0
};
extern TtlPlaceView* g_14158f3b0;

void Func89D3E0(int unk0, int updates);                 // 0x14089d3e0
void Func89FB50(int updates, float unk1);               // 0x14089fb50
void Func89FEF0(int mob, const Eva::EmVector& offset);  // 0x14089fef0
int IsFigure(int mob);                                  // 0x14090a4f0
void Func8A4840(int unk0, int unk1, int unk2);          // 0x1408a4840

}  // namespace Event

namespace Common {

static_assert(sizeof(TtlFigureAction::SingleProc) == 0x90, "vector element size");
static_assert(sizeof(TtlFigureAction) == 0x20, "allocation size");
static_assert(sizeof(TtlFigureAction::Table) == 0x330, "guard variable follows the table");

TtlFigureAction* TtlFigureAction::s_instance;

void TtlFigureAction::Create() {
    if (s_instance != nullptr) {
        delete s_instance;
        s_instance = nullptr;
    }
    s_instance = new (nullptr, -1, nullptr) TtlFigureAction();
}

void TtlFigureAction::Destroy() {
    if (s_instance != nullptr) {
        delete s_instance;
        s_instance = nullptr;
    }
}

float TtlFigureAction::SingleProc::EaseOutBounce(float t) {
    if (t < 1.0f / 2.75f) {
        return 7.5625f * t * t;
    } else if (t < 2.0f / 2.75f) {
        t -= 1.5f / 2.75f;
        return 7.5625f * t * t + 0.75f;
    } else if (t < 2.5f / 2.75f) {
        t -= 2.25f / 2.75f;
        return 7.5625f * t * t + 0.9375f;
    }
    t -= 2.625f / 2.75f;
    return 7.5625f * t * t + 0.984375f;
}

const TtlFigureAction::Table& TtlFigureAction::SingleProc::GetTable() {
    return Table::Get();
}

TtlFigureAction* TtlFigureAction::GetInstance() {
    if (s_instance == nullptr) s_instance = new (nullptr, -1, nullptr) TtlFigureAction();
    return s_instance;
}

// Makes one procedure for each character that can be a figure.
void TtlFigureAction::Setup() {
    m_procs.clear();
    const int figures[] = {1, 2, 3, 4, 5, 7, 8, 9, 10, 11};
    for (const int& figure : figures) {
        m_procs.emplace_back();
        m_procs.back().m_figure = figure;
    }
}

namespace {

const float TWO_PI = 6.2831853f;
const float DEG_TO_RAD = 0.017453292f;

inline Eva::EmVector GetHeight(float height) {
    Eva::EmVector r;
    r.x = 0.0f;
    r.y = height;
    r.z = 0.0f;
    r.w = 1.0f;
    return r;
}

inline __m128 Mix(__m128 a, __m128 b, float t) {
    return _mm_add_ps(_mm_mul_ps(_mm_sub_ps(b, a), _mm_set1_ps(t)), a);
}

// Which part of its time a movement has used, 0 to 1.
inline float GetProgress(unsigned int frame, unsigned int frames) {
    const float length = static_cast<float>(frames);
    const float t = static_cast<float>(frame) / (length > FLT_EPSILON ? length : FLT_EPSILON);
    const float low = t < 1.0f ? t : 1.0f;
    return low > 0.0f ? low : 0.0f;
}

// Leans in a circle: a number of turns, with an angle in degrees that shrinks.
inline Eva::EmVector GetWobble(float t, int turns, float angle) {
    const int count = turns > 1 ? turns : 1;
    const float limited = angle < -15.0f ? -15.0f : (angle < 15.0f ? angle : 15.0f);
    const float phase = static_cast<float>(count) * TWO_PI * t;
    return Eva::EmVector(cosf(phase) * (limited * DEG_TO_RAD * (1.0f - t)), 0.0f,
                         sinf(phase) * (limited * DEG_TO_RAD * (1.0f - t)), 1.0f);
}

}  // namespace

// Falls to its place from a height and wobbles after it touched the ground.
void TtlFigureAction::SingleProc::StateLand() {
    const int curve = GetTable().m_unk280;
    const unsigned int frame = GetPrevCount();
    const float t = Ease(frame, m_param.m_frames, curve);
    {
        Eva::EmVector position;
        Eva::EmVector rotation = GetHeight(GetTable().m_unk27c);  // the height first
        {
            const __m128 height = rotation.v;
            const __m128 none = _mm_loadu_ps(&Eva::EmMathConst::vW.x);
            position.v = Mix(height, none, t);
            rotation.v = Mix(none, none, t);
        }
        const float ground = GetTable().m_unk290;
        if (GetStep() == 0 && !(position.y > ground)) {
            SetStep(1);
            m_landed = GetPrevCount();
        }
        if (GetStep() == 1) {
            const int rest_curve = GetTable().m_unk284;
            const int landed = m_landed;
            const unsigned int rest_frame = GetPrevCount() - landed;
            const float rest = Ease(rest_frame, m_param.m_frames - landed, rest_curve);
            const int turns = GetTable().m_unk288;
            rotation = GetWobble(rest, turns, GetTable().m_unk28c);
        }
        Apply(position, rotation);
    }
    if (static_cast<unsigned int>(GetPrevCount()) >= m_param.m_frames) SetState(&SingleProc::StateReset);
}

void TtlFigureAction::SingleProc::StateEnd() {
    m_active = 0;
    SetState(nullptr);
}

void TtlFigureAction::SingleProc::StateHopUp() {
    const int curve = GetTable().m_unk260;
    const float t = Ease(GetPrevCount(), m_param.m_frames / 2, curve);
    {
        Eva::EmVector position;
        Eva::EmVector rotation = GetHeight(GetTable().m_unk25c);  // the height first
        {
            const __m128 height = rotation.v;
            const __m128 none = _mm_loadu_ps(&Eva::EmMathConst::vW.x);
            position.v = Mix(none, height, t);
            rotation.v = Mix(none, none, t);
        }
        Apply(position, rotation);
    }
    if (static_cast<unsigned int>(GetPrevCount()) > m_param.m_frames / 2) SetState(&SingleProc::StateHopDown);
}

void TtlFigureAction::SingleProc::StateHopDown() {
    const int curve = GetTable().m_unk264;
    const unsigned int frame = GetPrevCount();
    const float t = Ease(frame, m_param.m_frames / 2, curve);
    {
        Eva::EmVector position;
        Eva::EmVector rotation = GetHeight(GetTable().m_unk25c);  // the height first
        {
            const __m128 height = rotation.v;
            const __m128 none = _mm_loadu_ps(&Eva::EmMathConst::vW.x);
            position.v = Mix(height, none, t);
            rotation.v = Mix(none, none, t);
        }
        const float ground = GetTable().m_unk274;
        if (GetStep() == 0 && !(position.y > ground)) {
            SetStep(1);
            m_landed = GetPrevCount();
        }
        if (GetStep() == 1) {
            const int rest_curve = GetTable().m_unk268;
            const int landed = m_landed;
            const unsigned int rest_frame = GetPrevCount() - landed;
            const float rest = Ease(rest_frame, m_param.m_frames / 2 - landed, rest_curve);
            const int turns = GetTable().m_unk26c;
            rotation = GetWobble(rest, turns, GetTable().m_unk270);
        }
        Apply(position, rotation);
    }
    if (static_cast<unsigned int>(GetPrevCount()) >= m_param.m_frames / 2) SetState(&SingleProc::StateReset);
}

void TtlFigureAction::SingleProc::StateShake() {
    const float t = GetProgress(GetPrevCount(), m_param.m_frames);
    Apply(Eva::EmMathConst::vZero, GetWobble(t, 5, 15.0f));
    if (static_cast<unsigned int>(GetPrevCount()) >= m_param.m_frames) SetState(&SingleProc::StateReset);
}

// Puts the figure back to where it stands.
void TtlFigureAction::SingleProc::StateReset() {
    if (Event::TtlBattleSystem* system = Event::g_1415681c0) {
        if (Battle::Mob* mob = system->GetMob(m_figure)) {
            Battle::MobSetVec6580(mob, &Eva::EmMathConst::vZero);
            Event::Func89FEF0(m_figure, Eva::EmMathConst::vW);
            const int vfx = Event::g_141581440->GetFigure(m_figure)->GetVfx();
            Vfx::g_14158f3a8->SetRotation(vfx + 1, 0.0f, 0.0f, 0.0f);
        }
    }
    SetState(&SingleProc::StateEnd);
}

namespace {

inline __m128 MultiplyRow(const __m128& row, __m128 x, __m128 y, __m128 z, __m128 w) {
    __m128 a = _mm_mul_ps(_mm_set1_ps(row.m128_f32[0]), x);
    __m128 b = _mm_mul_ps(_mm_set1_ps(row.m128_f32[1]), y);
    __m128 c = _mm_mul_ps(_mm_set1_ps(row.m128_f32[2]), z);
    __m128 d = _mm_mul_ps(_mm_set1_ps(row.m128_f32[3]), w);
    return _mm_add_ps(_mm_add_ps(d, c), _mm_add_ps(b, a));
}

}  // namespace

// Turns a matrix about the x axis.
void RotateMatrixX(Eva::EmMatrix* out, const Eva::EmMatrix* matrix, float s, float c) {
    const __m128 r0 = _mm_loadu_ps(matrix->m[0]);
    const __m128 r1 = _mm_loadu_ps(matrix->m[1]);
    const __m128 r2 = _mm_loadu_ps(matrix->m[2]);
    const __m128 r3 = _mm_loadu_ps(matrix->m[3]);
    Eva::EmMatrix turn;
    for (int i = 0; i < 4; ++i) turn.r[i] = _mm_loadu_ps(Eva::EmMathConst::mIdentity.m[i]);
    turn.m[1][1] = c;
    turn.m[1][2] = s;
    turn.m[2][1] = -s;
    turn.m[2][2] = c;
    _mm_storeu_ps(out->m[0], MultiplyRow(r0, turn.r[0], turn.r[1], turn.r[2], turn.r[3]));
    _mm_storeu_ps(out->m[1], MultiplyRow(r1, turn.r[0], turn.r[1], turn.r[2], turn.r[3]));
    _mm_storeu_ps(out->m[2], MultiplyRow(r2, turn.r[0], turn.r[1], turn.r[2], turn.r[3]));
    _mm_storeu_ps(out->m[3], MultiplyRow(r3, turn.r[0], turn.r[1], turn.r[2], turn.r[3]));
}

inline void TtlFigureAction::SingleProc::Start(const Param& param) {
    Event::TtlBattleSystem* system = Event::g_1415681c0;
    if (system == nullptr) return;
    Battle::Mob* mob = system->GetMob(m_figure);
    if (mob == nullptr || !mob->GetFpfValue()) return;
    m_param = param;
    m_landed = 0;
    if (!m_active) {
        m_position = Event::GetPlacePosition(Event::g_141581440->GetFigure(m_figure)->GetPlace());
        m_rotation = Eva::EmVector(0.0f, Battle::GetView(mob)->m_yaw, 0.0f, 1.0f);
    }
    Battle::MobSetVec6580(mob, &m_rotation);
    m_active = 1;
    switch (m_param.m_kind) {
        case KIND_HOP:
            if (m_param.m_frames == 0) {
                const unsigned int frames = GetTable().m_unk258;
                m_param.m_frames = frames > 1 ? frames : 1;
            }
            if (m_param.m_frames & 1) ++m_param.m_frames;
            SetState(&SingleProc::StateHopUp);
            break;
        case KIND_LAND:
            if (m_param.m_frames == 0) {
                const unsigned int frames = GetTable().m_unk278;
                m_param.m_frames = frames > 1 ? frames : 1;
            }
            SetState(&SingleProc::StateLand);
            break;
        case KIND_SHAKE:
            if (m_param.m_frames == 0) m_param.m_frames = 90;
            SetState(&SingleProc::StateShake);
            break;
        default:
            StateReset();
            break;
    }
}

void TtlFigureAction::Play(int figure, const Param& param) {
    for (SingleProc& proc : m_procs) {
        if (figure == proc.m_figure) proc.Start(param);
    }
}

void TtlFigureAction::Play(int figure, int kind) {
    Param param;
    param.m_kind = kind;
    Play(figure, param);
}

float TtlFigureAction::SingleProc::Ease(unsigned int frame, unsigned int frames, int curve) {
    float t = GetProgress(frame, frames);
    switch (curve) {
        case CURVE_IN_BACK:
            return t * t * (2.70158f * t - 1.70158f);
        case CURVE_OUT_BACK: {
            const float rest = t - 1.0f;
            return rest * rest * (2.70158f * rest + 1.70158f) + 1.0f;
        }
        case CURVE_IN_OUT_BACK:
            t *= 2.0f;
            if (t < 1.0f) return 0.5f * (t * t * (3.5949095f * t - 2.5949095f));
            t -= 2.0f;
            return 0.5f * (t * t * (3.5949095f * t + 2.5949095f) + 2.0f);
        case CURVE_IN_BOUNCE:
            return 1.0f - EaseOutBounce(1.0f - t);
        case CURVE_OUT_BOUNCE:
            return EaseOutBounce(t);
        case CURVE_IN_OUT_BOUNCE: {
            // The first half is not the mirrored second one, as the usual formula has it.
            const float twice = t * 2.0f;
            float result;
            if (t < 0.5f) {
                result = (1.0f - EaseOutBounce(twice * 2.0f - 1.0f)) * 0.5f;
            } else {
                result = (EaseOutBounce(twice - 1.0f) + 1.0f) * 0.5f;
            }
            return result;
        }
        case CURVE_IN_EXPO:
            if (t == 0.0f) return 0.0f;
            return powf(2.0f, 10.0f * (t - 1.0f)) - 0.001f;
        case CURVE_OUT_EXPO:
            if (t == 1.0f) return 1.0f;
            return 1.0f - powf(2.0f, -10.0f * t);
        case CURVE_IN_OUT_EXPO:
            t *= 2.0f;
            return t < 1.0f ? 0.5f * powf(2.0f, 10.0f * (t - 1.0f))
                            : 1.0f - 0.5f * powf(2.0f, -10.0f * (t - 1.0f));
        case CURVE_IN_QUINT:
            return t * t * t * t * t;
        case CURVE_OUT_QUINT: {
            const float rest = t - 1.0f;
            return rest * rest * rest * rest * rest + 1.0f;
        }
        case CURVE_IN_OUT_QUINT: {
            float result;
            if (t < 0.5f) {
                result = 16.0f * t * t * t * t * t;
            } else {
                const float rest = 2.0f * t - 2.0f;
                result = (t - 1.0f) * rest * rest * rest * rest + 1.0f;
            }
            return result;
        }
    }
    return t;
}

void TtlFigureAction::Update() {
    for (SingleProc& proc : m_procs) {
        if (proc.IsActive()) proc.Update();
    }
}

}  // namespace Common

namespace Battle {

extern int g_14157f990;  // the first action of a figure

void PlayFigureAction(Mob* mob, int action) {
    if (mob != nullptr && action != -1) mob->PlayAction(action + g_14157f990);
}

int IsFigureActionFinished(Mob* mob, int early) {
    if (mob == nullptr) return 1;
    const int end = GetView(mob)->m_end_frame >> 16;
    const unsigned int frame = (GetView(mob)->m_frame >> 16) + early;
    const unsigned int length = static_cast<unsigned int>(end) > 1 ? end : 1;
    return frame >= length - 1;
}

}  // namespace Battle

namespace Event {

namespace {

const char* const BASE_NODE = "B_C_Base";

// The scales of the base nodes of all figures, and one more value for each.
Eva::EmVector s_scales[TtlBattleSystem::kMobCount];    // 0x14158f7f0
Eva::EmVector s_unk14158f8d0[TtlBattleSystem::kMobCount];

inline Eva::EmVector Multiply(float a, const Eva::EmVector& b) {
    Eva::EmVector r;
    r.v = _mm_set1_ps(a);
    r.v = _mm_mul_ps(r.v, b.v);
    return r;
}

// GUESS: helpers. Retail has both as functions (0x1408a2630, 0x1408a2750) and
// expanded in ScaleFigure (0x1408a2870).
__forceinline int IsLarge(int character) {
    if (character == sub_140290000("CL3") || character == sub_140290000("CL4") ||
        character == sub_140290000("NIL") || character == sub_140290000("G13") ||
        character == sub_140290000("G16") || character == sub_140290000("DBR") ||
        character == sub_140290000("BJK") || character == sub_140290000("SLG") ||
        character == sub_140290000("CO2") || character == sub_140290000("WIS") ||
        character == sub_140290000("TWT") || character == sub_140290000("SD3") ||
        character == sub_140290000("SD4") || character == sub_140290000("SD1")) {
        return 1;
    }
    return 0;
}

__forceinline int IsHuge(int character) {
    if (character == sub_140290000("BRL") || character == sub_140290000("TM1") ||
        character == sub_140290000("ZMD")) {
        return 1;
    }
    return 0;
}

}  // namespace

int IsLargeCharacter(int character) { return IsLarge(character); }

int IsHugeCharacter(int character) { return IsHuge(character); }

void ResetFigureScales() {
    for (Eva::EmVector& scale : s_scales) scale = Eva::EmMathConst::vOne;
    for (Eva::EmVector& value : s_unk14158f8d0) value = Eva::EmMathConst::vZero;
}

void SetFigureValue6570(int mob, float value) {
    if (mob < 0 || mob > 13) return;
    Battle::Mob* figure = g_1415681c0->GetMob(mob);
    if (figure->GetFpfValue()) Battle::MobSetValue6570(figure, value);
}

void ScaleFigure(int mob, float scale, float huge, float large) {
    const int character = g_1415681c0->GetMob(mob)->GetStats().m_model0c;
    if (IsHuge(character)) {
        scale = huge;
    } else if (IsLarge(character)) {
        scale = large;
    }
    if (mob < 0 || mob > 13) return;
    Battle::Mob* figure = g_1415681c0->GetMob(mob);
    if (figure != nullptr && !figure->GetFpfValue()) {
        std::string node(BASE_NODE);
        const Eva::EmVector& base = s_scales[mob];
        const Eva::EmVector value = Multiply(scale, base);
        reinterpret_cast<Battle::TtlMobBody*>(figure->GetBody())->SetNodeScale(node.c_str(), &value);
    }
}

void ScaleLeaders(float scale, float huge, float large) {
    ScaleFigure(0, scale, huge, large);
    ScaleFigure(6, scale, huge, large);
}

// Stores the scale that the model itself gives to its base node.
void KeepFigureScale(int mob) {
    if (mob < 0 || mob > 13) return;
    Battle::Mob* figure = g_1415681c0->GetMob(mob);
    if (figure == nullptr || figure->GetFpfValue()) return;
    if (!reinterpret_cast<Battle::TtlMobBody*>(figure->GetBody())->vf113()) return;
    std::string node(BASE_NODE);
    Battle::TtlMobBody* body = reinterpret_cast<Battle::TtlMobBody*>(figure->GetBody());
    const int index = body->GetSkeleton()->FindNodeIndex(node.c_str());
    body->GetNodeScale(&s_scales[mob], index);
}

TtlEventPlayer::TtlEventPlayer()
    : m_timing(0), m_unk3c(0), m_unk40(0), m_unk44(0), m_last(0) {}

TtlEventPlayer::~TtlEventPlayer() {}

enum { EFFECT_KIND_COUNT = 16 };
enum { VFX_FIGURE = 31 };

// The kind of the first effect.
int GetEffectKind(const TtlEventAction& action) {
    if (action.m_effects.empty()) return EFFECT_KIND_COUNT;
    return action.m_effects.front().m_kind;
}

int GetEffectVfxGroup(int kind) {
    int group = 4;
    switch (kind) {
        case 1:
        case 3:
        case 5:
        case 7:
        case 9:
        case 11:
        case 13:
        case 15:
            group = 0;
            break;
    }
    return group;
}

int GetEffectVfx(int kind) {
    switch (kind) {
        case 0:
        case 2:
        case 4:
        case 6:
        case 8:
        case 10:
        case 12:
        case 14:
            return 30;
        case 1:
        case 3:
        case 5:
        case 7:
        case 9:
        case 11:
        case 13:
        case 15:
            return 1116;
    }
    return 32;
}

int TtlEventPlayer::IsFinished() {
    for (const Part& part : m_parts) {
        if (part.m_state == STATE_READY || part.m_state == STATE_RUN) return 0;
    }
    return 1;
}

// Shows the effect on every figure it changes, with one sound for all.
void TtlEventPlayer::PlayEffects() {
    TtlBattleLogic* logic = g_141581440;
    for (int mob : m_action.m_targets) {
        const int vfx = GetEffectVfx(GetEffectKind(m_action));
        const int group = GetEffectVfxGroup(GetEffectKind(m_action));
        Vfx::TtlVfxUtil* util = Vfx::g_14158f3a8;
        TtlFigure* figure = logic->GetFigure(mob);
        util->SetCharaIndex(mob + VFX_FIGURE, mob);
        util->Play(mob + VFX_FIGURE, 0, group, vfx, 1);
        Eva::EmVector position;
        position = GetPlacePosition(figure->GetPlace());
        util->SetPosition(mob + VFX_FIGURE, position);
        TtlPlaceView* view = g_14158f3b0;
        view->Func89CFE0(figure->GetMob());
        view->Func89D0A0(figure->GetMob(), Eva::EmMathConst::vZero);
    }
    if (!m_action.m_effects.empty()) {
        switch (m_action.m_effects.front().m_kind) {
            case 0:
            case 2:
            case 4:
            case 6:
            case 8:
            case 10:
            case 12:
            case 14:
                Menu::sub_1408a4a70(0x27);
                break;
            case 1:
            case 3:
            case 5:
            case 7:
            case 9:
            case 11:
            case 13:
            case 15:
                Menu::sub_1408a4a70(0x28);
                break;
            default:
                Menu::sub_1408a4a70(0x29);
                break;
        }
    }
}

void TtlEventPlayer::Func8A33D0() {
    if (!m_unk40) m_unk40 = 1;
}

// A part that is done starts the ones that wait for it.
inline void TtlEventPlayer::SetState(unsigned int part, int state) {
    if (m_parts[part].m_state == state) return;
    m_parts[part].m_state = state;
    m_parts[part].m_frame = 0;
    if (state != STATE_DONE) return;
    if (m_unk3c) {
        switch (part) {
            case 0:
                if (m_parts[4].m_state == STATE_READY) SetState(4, STATE_RUN);
                if (m_parts[3].m_state == STATE_READY) SetState(3, STATE_RUN);
                break;
            case 2:
                if (m_parts[5].m_state == STATE_READY) SetState(5, STATE_RUN);
                break;
            case 3:
                if (m_parts[5].m_state == STATE_DONE && m_parts[1].m_state == STATE_READY) SetState(1, STATE_RUN);
                break;
            case 4:
                if (m_parts[2].m_state == STATE_READY) SetState(2, STATE_RUN);
                break;
            case 5:
                if (m_parts[3].m_state == STATE_DONE && m_parts[1].m_state == STATE_READY) SetState(1, STATE_RUN);
                break;
        }
    } else {
        switch (part) {
            case 3:
                if (m_parts[5].m_state == STATE_READY) SetState(5, STATE_RUN);
                break;
            case 4:
                if (m_parts[5].m_state == STATE_READY) SetState(5, STATE_RUN);
                break;
        }
    }
    for (const Part& other : m_parts) {
        if (other.m_state == STATE_READY || other.m_state == STATE_RUN) return;
    }
    if (IsFigure(m_action.m_mob)) {
        if (TtlBattleSystem* system = g_1415681c0) {
            if (Battle::Mob* mob = system->GetMob(m_action.m_mob)) Battle::MobSetValue6560(mob, 0);
        }
    }
}

extern float g_1414c3e68;  // -5

// Moves the view at the first update; returns 1 when that is over.
int Func8A41F0(int frame, const TtlEventAction& action, int timing) {
    const Common::TtlFigureAction::Table& table = Common::TtlFigureAction::SingleProc::GetTable();
    const int end = table.m_unk2e4 + table.m_unk2e8;
    int over = 0;
    if (frame == 0) {
        if (timing == 0 || timing == 8) {
            Func89D3E0(2, table.m_unk2e4);
            Func89FB50(table.m_unk2e4, g_1414c3e68);
        } else {
            Func89D3E0(5, table.m_unk2e4);
            Func89FB50(table.m_unk2e4, g_1414c3e68);
        }
    } else if (frame == end) {
        over = 1;
    }
    return over;
}

// Shows an action if one of its skills has an effect at this time of the turn.
void TtlEventPlayer::Start(const TtlEventAction& action, int timing, int unk2, int unk3, int last) {
    TtlBattleLogic* logic = g_141581440;
    const int mob = action.m_mob;
    const TtlSkillList* skills = logic->GetFigure(mob)->GetSkillList(action.m_kind);
    int used = 0;
    for (const TtlEventAction::Effect& effect : action.m_effects) {
        const TtlSkillId& skill = skills->Get(effect.m_skill);
        if (skill.m_id >= 0 && skill.m_unk04 >= 0 && skill.m_unk0c != -1) {
            used |= logic->Func919790(mob, skill, timing);
        }
    }
    if (used) {
        m_action = action;
        m_unk44 = 0;
        m_timing = timing;
        m_unk3c = unk2;
        m_last = last;
        if (unk2) {
            SetState(0, STATE_RUN);
            if (unk3) {
                SetState(1, STATE_READY);
            } else {
                SetState(1, STATE_NONE);
            }
            SetState(2, STATE_READY);
            SetState(3, STATE_READY);
            SetState(4, STATE_READY);
        } else {
            SetState(0, STATE_NONE);
            SetState(1, STATE_NONE);
            if (m_unk40) {
                SetState(2, STATE_RUN);
                m_unk40 = 0;
            } else {
                SetState(2, STATE_NONE);
            }
            SetState(3, STATE_RUN);
            SetState(4, STATE_RUN);
        }
        SetState(5, STATE_READY);
    } else if (timing == 8 && unk3 && unk2) {
        Func8A41F0(m_parts[1].m_frame, m_action, m_timing);
    }
}

}  // namespace Event

namespace Common {

extern int dat_1414c3e74;  // the part of the battle whose music plays
extern int dat_1414c3e78;  // current bank
extern int dat_1414c3e7c;  // current cue
extern int dat_14158f9f0;  // battle music state
extern int dat_14158f9f4;  // variation of the cue

// Selects the cue and its variation for a part of the battle, 8 for the last one.
void SelectBattleMusic(int part) {
    switch (part) {
        case -1:
            dat_1414c3e74 = part;
            break;
        case 0:
            dat_1414c3e74 = part;
            switch (dat_14158f9f0) {
                case 0: dat_1414c3e7c = 2; break;
                case 1: dat_1414c3e7c = 4; break;
                case 2: dat_1414c3e7c = 8; break;
                case 3: dat_1414c3e7c = 13; break;
                default: dat_1414c3e7c = 0; break;
            }
            break;
        case 1:
            dat_1414c3e74 = part;
            switch (dat_14158f9f0) {
                case 0: dat_1414c3e7c = 3; break;
                case 1: dat_1414c3e7c = 5; break;
                case 2: dat_1414c3e7c = 9; break;
                case 3: dat_1414c3e7c = 14; break;
                default: dat_1414c3e7c = 0; break;
            }
            break;
        case 2:
            dat_1414c3e74 = part;
            switch (dat_14158f9f0) {
                case 0: dat_1414c3e7c = 0; break;
                case 1: dat_1414c3e7c = 1; break;
                case 2: dat_1414c3e7c = 7; break;
                case 3: dat_1414c3e7c = 12; break;
                default: dat_1414c3e7c = 0; break;
            }
            dat_14158f9f4 = 0;
            break;
        case 3:
            dat_1414c3e74 = part;
            switch (dat_14158f9f0) {
                case 0: dat_1414c3e7c = 0; break;
                case 1: dat_1414c3e7c = 1; break;
                case 2: dat_1414c3e7c = 7; break;
                case 3: dat_1414c3e7c = 12; break;
                default: dat_1414c3e7c = 0; break;
            }
            Sound::SetCuePlaybackFlag(dat_1414c3e78, 0);
            dat_14158f9f4 = 0;
            break;
        case 4:
            dat_1414c3e74 = part;
            switch (dat_14158f9f0) {
                case 0: dat_1414c3e7c = 0; break;
                case 1: dat_1414c3e7c = 1; break;
                case 2: dat_1414c3e7c = 7; break;
                case 3: dat_1414c3e7c = 12; break;
                default: dat_1414c3e7c = 0; break;
            }
            Sound::SetCuePlaybackFlag(dat_1414c3e78, 1);
            dat_14158f9f4 = 1;
            break;
        case 5:
            dat_1414c3e74 = part;
            switch (dat_14158f9f0) {
                case 0: dat_1414c3e7c = 0; break;
                case 1: dat_1414c3e7c = 1; break;
                case 2: dat_1414c3e7c = 7; break;
                case 3: dat_1414c3e7c = 12; break;
                default: dat_1414c3e7c = 0; break;
            }
            Sound::SetCuePlaybackFlag(dat_1414c3e78, 2);
            dat_14158f9f4 = 2;
            break;
        case 6:
            dat_1414c3e74 = part;
            switch (dat_14158f9f0) {
                case 0: dat_1414c3e7c = 0; break;
                case 1: dat_1414c3e7c = 1; break;
                case 2: dat_1414c3e7c = 7; break;
                case 3: dat_1414c3e7c = 12; break;
                default: dat_1414c3e7c = 0; break;
            }
            Sound::SetCuePlaybackFlag(dat_1414c3e78, 3);
            dat_14158f9f4 = 3;
            break;
        case 7:
            dat_1414c3e74 = part;
            switch (dat_14158f9f0) {
                case 0: dat_1414c3e7c = 0; break;
                case 1: dat_1414c3e7c = 1; break;
                case 2: dat_1414c3e7c = 7; break;
                case 3: dat_1414c3e7c = 12; break;
                default: dat_1414c3e7c = 0; break;
            }
            Sound::SetCuePlaybackFlag(dat_1414c3e78, 5);
            dat_14158f9f4 = 5;
            break;
        case 8:
            SelectBattleMusic(dat_1414c3e74);
            break;
    }
}

}  // namespace Common

namespace Event {

void ChangeBattleMusic(int part) {
    if (part == -1 || (part >= 3 && part <= 7)) Common::SelectBattleMusic(part);
}

void RestartBattleMusic() { Func8A4840(8, 0, 0); }

}  // namespace Event
}  // namespace Game
}  // namespace XG
