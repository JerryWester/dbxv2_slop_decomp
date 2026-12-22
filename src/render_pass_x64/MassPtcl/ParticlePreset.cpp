// XG::MassPtcl::ParticlePresetBase and its presets: construction, the phase
// list, the start callback, and the presets' Initialize overrides and lambdas.
#include "MassPtcl/ParticlePreset.h"
#include <math.h>
#include "Eva/EmMath.h"
#include "Eva/EmSprite.h"
#include "MassPtcl/ParticleManager.h"
#include "XG/Heap.h"

// Retail calls the shared out-of-line string constructor (sub_18005d830)
// and, from the destructor, the out-of-line string and phase vector
// destructors (ICF-folded with _Tidy_deallocate and _Tidy).
extern template std::basic_string<char>::basic_string(const char*);
extern template std::basic_string<char>::~basic_string();
extern template std::vector<XG::MassPtcl::ParticlePresetSequence::Phase>::~vector();

namespace XG {
namespace MassPtcl {

namespace {

inline const Vector4& asVector4(const Eva::EmVector& v) {
    return *reinterpret_cast<const Vector4*>(&v);
}

static float s_grass_rate_scale = 3.0f;

inline Eva::EmVector makeVec(float x, float y, float z, float w) {
    return Eva::EmVector(x, y, z, w);
}

inline Eva::EmVector transformVec(const Eva::EmMatrix& m, const Eva::EmVector& v) {
    __m128 vx = _mm_shuffle_ps(v.v, v.v, 0x00);
    __m128 vy = _mm_shuffle_ps(v.v, v.v, 0x55);
    __m128 vz = _mm_shuffle_ps(v.v, v.v, 0xaa);
    __m128 vw = _mm_shuffle_ps(v.v, v.v, 0xff);
    Eva::EmVector r;
    r.v = _mm_add_ps(_mm_add_ps(_mm_mul_ps(vw, m.r[3]), _mm_mul_ps(vz, m.r[2])),
                     _mm_add_ps(_mm_mul_ps(vy, m.r[1]), _mm_mul_ps(vx, m.r[0])));
    return r;
}

}  // namespace

__declspec(noinline) Eva::EmMatrix MatrixFromQuat(const Eva::EmQuat& q) {
    Eva::EmMatrix m;
    float x2 = q.x + q.x;
    float y2 = q.y + q.y;
    float z2 = q.z + q.z;
    float xx = q.x * x2;
    float yy = q.y * y2;
    float zz = q.z * z2;
    float xy = q.x * y2;
    float xz = q.x * z2;
    float yz = q.y * z2;
    float wx = q.w * x2;
    float wy = q.w * y2;
    float wz = q.w * z2;
    m.m[0][0] = 1.0f - (yy + zz);
    m.m[0][1] = xy - wz;
    m.m[0][2] = xz + wy;
    m.m[0][3] = 0.0f;
    m.m[1][0] = xy + wz;
    m.m[1][1] = 1.0f - (xx + zz);
    m.m[1][2] = yz - wx;
    m.m[1][3] = 0.0f;
    m.m[2][0] = xz - wy;
    m.m[2][1] = yz + wx;
    m.m[2][2] = 1.0f - (xx + yy);
    m.m[2][3] = 0.0f;
    m.m[3][0] = 0.0f;
    m.m[3][1] = 0.0f;
    m.m[3][2] = 0.0f;
    m.m[3][3] = 1.0f;
    return m;
}

ParticlePresetBase::ParticlePresetBase()
    : m_control_param(),
      m_emission_type_name("Sphere"),
      m_render_type_name("Rect"),
      m_repeat(0) {}

void ParticlePresetBase::Initialize() {}

void ParticlePresetBase::Finalize() {}

void ParticlePresetSequence::AddPhase(PhaseFunc func, int flags) {
    m_phases.emplace_back(func, flags);
}

const PresetControlParam& ParticlePresetBase::GetControlParam() {
    return m_control_param;
}

const char* ParticlePresetBase::GetEmissionTypeName() {
    return m_emission_type_name.c_str();
}

const char* ParticlePresetBase::GetRenderTypeName() {
    return m_render_type_name.c_str();
}

int ParticlePresetBase::IsEnd() const {
    if (m_repeat) {
        return 0;
    }
    return m_sequence.IsEnd();
}

int ParticlePresetBase::IsRepeat() const {
    return m_repeat;
}

void ParticlePresetBase::Start(ParticleManager* manager) {
    m_sequence.Start(manager);
}

void ParticlePresetBase::Restart(ParticleManager* manager) {
    m_sequence.Restart(manager);
}

void ParticlePresetSequence::SetStartFunc(StartFunc func) {
    m_start_func = func;
}

void ParticlePresetBase::SetControlParam(const PresetControlParam& param) {
    m_control_param = param;
}

void ParticlePresetBase::Update(ParticleManager* manager, float elapsed) {
    m_sequence.Update(manager, elapsed, m_repeat);
}

PresetConfettiFall::PresetConfettiFall() {}

void PresetConfettiFall::Initialize() {
    m_emission_type_name = "Cylinder";
    m_render_type_name = "Confetti";
    m_sequence.AddPhase(
        [this](ParticleManager* manager, float) -> int {
            manager->ClearParam();
            m_state.emitter = manager->DeployEmitter();
            ParticleEmitter* emitter = manager->GetEmitter(m_state.emitter);
            emitter->SetEmissionNumPerSec(0.0f);
            emitter->SetEmissionRadius(20.0f);
            emitter->SetEmissionArea(asVector4(makeVec(0.0f, 1.0f, 0.0f, m_control_param.y * 2.0f)));
            emitter->SetEmissionDirRange(3.14159f * 0.5f);
            emitter->SetInitialVelocity(asVector4(makeVec(0.0f, -1.0f, 0.0f, 0.0f)));
            emitter->SetLifetimeSec(40.0f);
            emitter->SetColor(Eva::EmColor32(0xffffffff), 1.0f);
            emitter->SetSize(0.1f);
            emitter->SetEmissionPosition(
                asVector4(makeVec(m_control_param.x, m_control_param.y, m_control_param.z, 1.0f)));
            emitter->SetBasePosition(asVector4(makeVec(0.0f, 0.0f, 0.0f, 1.0f)));
            emitter->SetResistance(0.0f);
            manager->SetFlowVelocity(0.4f);
            manager->SetFlowAttenuation(64.0f, 64.0f);
            manager->SetCurlParameter(asVector4(makeVec(0.1f, 0.1f, 0.1f, 0.0f)),
                                      asVector4(makeVec(0.0f, -100.0f, 0.0f, 0.0f)), 4, 16, 1.0f);
            manager->SetGravity(asVector4(makeVec(0.0f, 0.0f, 0.0f, 0.0f)));
            return 1;
        },
        0);
    m_sequence.AddPhase(
        [this](ParticleManager* manager, float) -> int {
            manager->GetEmitter(m_state.emitter)->SetEmissionNumPerSec(245760.0f);
            return 1;
        },
        0);
    m_sequence.AddPhase(
        [this](ParticleManager* manager, float) -> int {
            ParticleEmitter* emitter = manager->GetEmitter(m_state.emitter);
            emitter->SetEmissionNumPerSec(0.0f);
            return 1;
        },
        0);
    m_sequence.AddPhase([](ParticleManager*, float) -> int { return 0; }, 0);
    m_sequence.SetStartFunc([this](ParticleManager* manager) {
        if (m_state.emitter != ~0ull) {
            manager->ReleaseEmitter(m_state.emitter);
            m_state.emitter = ~0ull;
        }
    });
}

PresetEmberParticles::PresetEmberParticles() {}

void PresetEmberParticles::Initialize() {
    m_emission_type_name = "Cylinder";
    m_render_type_name = "Round";
    m_sequence.AddPhase(
        [this](ParticleManager* manager, float) -> int {
            manager->ClearParam();
            m_state.emitter = manager->DeployEmitter();
            ParticleEmitter* emitter = manager->GetEmitter(m_state.emitter);
            emitter->SetEmissionNumPerSec(0.0f);
            emitter->SetEmissionRadius(90.0f);
            emitter->SetEmissionArea(asVector4(makeVec(0.0f, 1.0f, 0.0f, m_control_param.y * 2.0f)));
            emitter->SetEmissionDirRange(3.14159f);
            emitter->SetInitialVelocity(asVector4(makeVec(0.0f, 5.0f, 0.0f, 0.0f)));
            emitter->SetLifetimeSec(20.0f);
            emitter->SetColor(Eva::EmColor32(0xffff7f00), 2.0f);
            emitter->SetSize(0.03f);
            emitter->SetEmissionPosition(
                asVector4(makeVec(m_control_param.x, m_control_param.y, m_control_param.z, 1.0f)));
            emitter->SetBasePosition(asVector4(makeVec(0.0f, 0.0f, 0.0f, 1.0f)));
            emitter->SetResistance(1.5f);
            manager->SetFlowVelocity(1.0f);
            manager->SetFlowAttenuation(0.0f, 1.0f);
            manager->SetCurlParameter(asVector4(makeVec(1.0f, 1.0f, 1.0f, 0.0f)),
                                      asVector4(makeVec(0.0f, -100.0f, 0.0f, 0.0f)), 4, 128, 1.0f);
            manager->SetGravity(asVector4(makeVec(0.0f, 0.0f, 0.0f, 0.0f)));
            return 1;
        },
        ParticlePresetSequence::PHASE_CONTINUE);
    m_sequence.AddPhase(
        [this](ParticleManager* manager, float) -> int {
            manager->GetEmitter(m_state.emitter)->SetEmissionNumPerSec(900000.0f);
            return 1;
        },
        0);
    m_sequence.AddPhase(
        [this](ParticleManager* manager, float) -> int {
            manager->GetEmitter(m_state.emitter)->SetEmissionNumPerSec(1500.0f);
            return 1;
        },
        0);
    m_sequence.AddPhase([](ParticleManager*, float) -> int { return 0; }, 0);
    m_sequence.SetStartFunc([this](ParticleManager* manager) {
        if (m_state.emitter != ~0ull) {
            manager->ReleaseEmitter(m_state.emitter);
            m_state.emitter = ~0ull;
        }
    });
}

PresetEnergyEmission::PresetEnergyEmission() {}

void PresetEnergyEmission::Initialize() {
    m_emission_type_name = "Sphere";
    m_render_type_name = "Line";
    m_sequence.AddPhase(
        [this](ParticleManager* manager, float) -> int {
            manager->ClearParam();
            m_state.emitter = manager->DeployEmitter();
            ParticleEmitter* emitter = manager->GetEmitter(m_state.emitter);
            emitter->SetEmissionNumPerSec(6000.0f);
            emitter->SetEmissionRadius(0.5f);
            emitter->SetEmissionDirRange(3.14159f);
            emitter->SetInitialVelocity(asVector4(makeVec(0.0f, 3.5f, 0.0f, 0.0f)));
            emitter->SetLifetimeSec(3.0f);
            emitter->SetColor(Eva::EmColor32(0xffff00ff), 1.0f);
            emitter->SetSize(0.01f);
            emitter->SetEmissionPosition(asVector4(makeVec(m_control_param.x, m_control_param.y, m_control_param.z, 1.0f)));
            emitter->SetBasePosition(asVector4(makeVec(0.0f, 0.0f, 0.0f, 1.0f)));
            emitter->SetResistance(1.5f);
            manager->SetFlowVelocity(1.5f);
            manager->SetFlowAttenuation(1.5f, 2.0f);
            manager->SetCurlParameter(asVector4(makeVec(0.5f, 0.5f, 0.5f, 0.0f)),
                                      asVector4(makeVec(0.0f, 0.0f, 0.0f, 0.0f)), 4, 16, 1.0f);
            manager->SetGravity(asVector4(makeVec(0.0f, 0.0f, 0.0f, 0.0f)));
            m_state.angle = 0.0f;
            return 1;
        },
        ParticlePresetSequence::PHASE_CONTINUE);
    m_sequence.AddPhase(
        [this](ParticleManager* manager, float elapsed) -> int {
            ParticleEmitter* emitter = manager->GetEmitter(m_state.emitter);
            m_state.angle += elapsed * 3.14f;
            if (m_state.angle > 6.28f) {
                m_state.angle -= 6.28f;
            }
            unsigned int r = static_cast<unsigned int>((sinf(m_state.angle) + 1.0f) * 64.0f) + 127;
            Eva::EmColor32 color(0xff0000ff);
            color.SetR(r < 255 ? r : 255);
            emitter->SetColor(color, 1.0f);
            emitter->SetEmissionPosition(asVector4(makeVec(m_control_param.x, m_control_param.y, m_control_param.z, 1.0f)));
            return 0;
        },
        0);
    m_sequence.SetStartFunc([this](ParticleManager* manager) {
        if (m_state.emitter != ~0ull) {
            manager->ReleaseEmitter(m_state.emitter);
            m_state.emitter = ~0ull;
        }
    });
}

PresetExplosion::PresetExplosion() {}

void PresetExplosion::Initialize() {
    m_emission_type_name = "Sphere";
    m_render_type_name = "Line";
    m_repeat = 1;
    // Advances the timer; true from the frame nearest to the time on.
    auto isElapsed = [](float& timer, float elapsed, float time) -> int {
        timer += elapsed;
        return timer + elapsed * 0.5f >= time;
    };
    m_sequence.AddPhase(
        [this](ParticleManager* manager, float) -> int {
            manager->ClearParam();
            m_state.emitter = manager->DeployEmitter();
            ParticleEmitter* emitter = manager->GetEmitter(m_state.emitter);
            emitter->SetEmissionNumPerSec(0.0f);
            emitter->SetEmissionRadius(0.3f);
            emitter->SetEmissionDirRange(3.14159f);
            emitter->SetInitialVelocity(asVector4(makeVec(0.0f, 30.0f, 0.0f, 0.0f)));
            emitter->SetLifetimeSec(2.0f);
            emitter->SetColor(Eva::EmColor32(0xffffa27c), 1.0f);
            emitter->SetSize(0.01f);
            emitter->SetEmissionPosition(
                asVector4(makeVec(m_control_param.x, m_control_param.y, m_control_param.z, 1.0f)));
            emitter->SetBasePosition(asVector4(makeVec(0.0f, 0.0f, 0.0f, 1.0f)));
            emitter->SetResistance(2.0f);
            manager->SetFlowVelocity(0.0f);
            manager->SetFlowAttenuation(0.0f, 0.0f);
            manager->SetCurlParameter(asVector4(makeVec(1.0f, 1.0f, 1.0f, 0.0f)),
                                      asVector4(makeVec(0.0f, 0.0f, 0.0f, 0.0f)), 4, 128, 1.0f);
            manager->SetGravity(asVector4(makeVec(0.0f, 0.0f, 0.0f, 0.0f)));
            return 1;
        },
        ParticlePresetSequence::PHASE_CONTINUE);
    m_sequence.AddPhase(
        [this](ParticleManager* manager, float) -> int {
            ParticleEmitter* emitter = manager->GetEmitter(m_state.emitter);
            emitter->SetEmissionNumPerSec(10000.0f);
            m_state.timer = 0.0f;
            return 1;
        },
        ParticlePresetSequence::PHASE_CONTINUE);
    m_sequence.AddPhase(
        [this, isElapsed](ParticleManager*, float elapsed) -> int {
            return isElapsed(m_state.timer, elapsed, 0.1f);
        },
        0);
    m_sequence.AddPhase(
        [this](ParticleManager* manager, float) -> int {
            ParticleEmitter* emitter = manager->GetEmitter(m_state.emitter);
            emitter->SetEmissionNumPerSec(0.0f);
            m_state.timer = 0.0f;
            return 1;
        },
        ParticlePresetSequence::PHASE_CONTINUE);
    m_sequence.AddPhase(
        [this, isElapsed](ParticleManager*, float elapsed) -> int {
            return isElapsed(m_state.timer, elapsed, 4.0f);
        },
        ParticlePresetSequence::PHASE_RESTART);
    m_sequence.SetStartFunc([this](ParticleManager* manager) {
        if (m_state.emitter != ~0ull) {
            manager->ReleaseEmitter(m_state.emitter);
            m_state.emitter = ~0ull;
        }
    });
}

PresetFireball::PresetFireball() {}

void PresetFireball::Initialize() {
    m_emission_type_name = "Sphere";
    m_render_type_name = "RoundFade";
    m_sequence.AddPhase(
        [this](ParticleManager* manager, float) -> int {
            manager->ClearParam();
            m_state.emitter = manager->DeployEmitter();
            ParticleEmitter* emitter = manager->GetEmitter(m_state.emitter);
            emitter->SetEmissionNumPerSec(10000.0f);
            emitter->SetEmissionRadius(0.1f);
            emitter->SetEmissionDirRange(0.785f);
            emitter->SetInitialVelocity(asVector4(makeVec(0.0f, 0.0f, 0.0f, 0.0f)));
            emitter->SetLifetimeSec(5.0f);
            emitter->SetColor(Eva::EmColor32(0xffff6400), 1.0f);
            emitter->SetSize(0.015f);
            emitter->SetEmissionPosition(asVector4(makeVec(0.0f, 0.0f, 0.0f, 1.0f)));
            emitter->SetBasePosition(asVector4(makeVec(0.0f, 0.0f, 0.0f, 1.0f)));
            emitter->SetResistance(0.5f);
            manager->SetFlowVelocity(0.1f);
            manager->SetFlowAttenuation(64.0f, 64.0f);
            manager->SetCurlParameter(asVector4(makeVec(0.3f, 0.3f, 0.3f, 0.0f)),
                                      asVector4(makeVec(0.0f, 0.0f, 0.0f, 0.0f)), 4, 8, 1.0f);
            manager->SetGravity(asVector4(makeVec(0.0f, 0.0f, 0.0f, 0.0f)));
            manager->SetRenderParamVS(0, asVector4(makeVec(0.5f, 0.5f, 0.5f, 1.0f)));
            manager->SetRenderParamVS(1, asVector4(makeVec(4.95f, 4.8f, 0.0f, 0.0f)));
            m_state.angle = 0.0f;
            return 1;
        },
        ParticlePresetSequence::PHASE_CONTINUE);
    m_sequence.AddPhase(
        [this](ParticleManager* manager, float elapsed) -> int {
            ParticleEmitter* emitter = manager->GetEmitter(m_state.emitter);
            m_state.angle += elapsed * 0.785f;
            if (m_state.angle > 6.28f) {
                m_state.angle -= 6.28f;
            }
            Eva::EmVector axis(0.0f, 1.0f, 0.0f, 0.0f);
            float half = m_state.angle * 0.5f;
            float s = sinf(half);
            float c = cosf(half);
            Eva::EmQuat q;
            q.x = s * axis.x;
            q.y = s * axis.y;
            q.z = s * axis.z;
            q.w = c;
            Eva::EmMatrix rot = MatrixFromQuat(q);
            emitter->SetInitialVelocity(asVector4(transformVec(rot, makeVec(0.0f, 0.0f, -0.5f, 0.0f))));
            Eva::EmVector pos = transformVec(rot, makeVec(5.0f, 0.0f, 0.0f, 1.0f));
            Eva::EmVector offset(m_control_param.x, m_control_param.y, m_control_param.z, 0.0f);
            pos.v = _mm_add_ps(pos.v, offset.v);
            emitter->SetEmissionPosition(asVector4(pos));
            return 0;
        },
        0);
    m_sequence.SetStartFunc([this](ParticleManager* manager) {
        if (m_state.emitter != ~0ull) {
            manager->ReleaseEmitter(m_state.emitter);
            m_state.emitter = ~0ull;
        }
    });
}

PresetFriction::PresetFriction() {}

void PresetFriction::Initialize() {
    m_emission_type_name = "Sphere";
    m_render_type_name = "Line";
    m_sequence.AddPhase(
        [this](ParticleManager* manager, float) -> int {
            manager->ClearParam();
            m_state.emitter = manager->DeployEmitter();
            ParticleEmitter* emitter = manager->GetEmitter(m_state.emitter);
            emitter->SetEmissionNumPerSec(1000.0f);
            emitter->SetEmissionRadius(0.2f);
            emitter->SetEmissionDirRange(3.14f / 6.0f);
            emitter->SetInitialVelocity(asVector4(makeVec(0.0f, 15.0f, 0.0f, 0.0f)));
            emitter->SetLifetimeSec(0.5f);
            emitter->SetColor(Eva::EmColor32(0xffff7f00), 1.0f);
            emitter->SetSize(0.025f);
            emitter->SetEmissionPosition(asVector4(makeVec(0.0f, 0.0f, 0.0f, 1.0f)));
            emitter->SetBasePosition(asVector4(makeVec(0.0f, 0.0f, 0.0f, 1.0f)));
            emitter->SetResistance(5.0f);
            manager->SetFlowVelocity(0.0f);
            manager->SetFlowAttenuation(0.0f, 0.0f);
            manager->SetCurlParameter(asVector4(makeVec(1.0f, 1.0f, 1.0f, 0.0f)),
                                      asVector4(makeVec(0.0f, -100.0f, 0.0f, 0.0f)), 4, 128, 1.0f);
            manager->SetGravity(asVector4(makeVec(0.0f, -15.0f, 0.0f, 0.0f)));
            m_state.angle = 0.0f;
            return 1;
        },
        ParticlePresetSequence::PHASE_CONTINUE);
    m_sequence.AddPhase(
        [this](ParticleManager* manager, float elapsed) -> int {
            ParticleEmitter* emitter = manager->GetEmitter(m_state.emitter);
            m_state.angle += elapsed * 0.785f;
            if (m_state.angle > 6.28f) {
                m_state.angle -= 6.28f;
            }
            Eva::EmVector axis(0.0f, 1.0f, 0.0f, 0.0f);
            float half = m_state.angle * 0.5f;
            float s = sinf(half);
            float c = cosf(half);
            Eva::EmQuat q;
            q.x = s * axis.x;
            q.y = s * axis.y;
            q.z = s * axis.z;
            q.w = c;
            Eva::EmMatrix rot = MatrixFromQuat(q);
            emitter->SetInitialVelocity(asVector4(transformVec(rot, makeVec(0.0f, 14.0f, -20.0f, 0.0f))));
            Eva::EmVector pos = transformVec(rot, makeVec(5.0f, 0.0f, 0.0f, 1.0f));
            Eva::EmVector offset(m_control_param.x, m_control_param.y, m_control_param.z, 0.0f);
            pos.v = _mm_add_ps(pos.v, offset.v);
            emitter->SetEmissionPosition(asVector4(pos));
            return 0;
        },
        0);
    m_sequence.SetStartFunc([this](ParticleManager* manager) {
        if (m_state.emitter != ~0ull) {
            manager->ReleaseEmitter(m_state.emitter);
            m_state.emitter = ~0ull;
        }
    });
}

void PresetGrassFlow::LorenzAttractor::Update(float elapsed) {
    double dt = elapsed * 0.02;
    double k1x = m_sigma * (m_y - m_x);
    double k1y = m_x * (m_rho - m_z) - m_y;
    double k1z = m_x * m_y - m_beta * m_z;

    double x2 = m_x + k1x * dt * 0.5;
    double y2 = m_y + k1y * dt * 0.5;
    double z2 = m_z + k1z * dt * 0.5;
    double k2x = m_sigma * (y2 - x2);
    double k2y = x2 * (m_rho - z2) - y2;
    double k2z = x2 * y2 - m_beta * z2;

    double x3 = m_x + k2x * dt * 0.5;
    double y3 = m_y + k2y * dt * 0.5;
    double z3 = m_z + k2z * dt * 0.5;
    double k3x = m_sigma * (y3 - x3);
    double k3y = x3 * (m_rho - z3) - y3;
    double k3z = x3 * y3 - m_beta * z3;

    double x4 = m_x + k3x * dt;
    double y4 = m_y + k3y * dt;
    double z4 = m_z + k3z * dt;
    double k4x = m_sigma * (y4 - x4);
    double k4y = x4 * (m_rho - z4) - y4;
    double k4z = x4 * y4 - m_beta * z4;

    m_x += (k1x + k2x * 2.0 + k3x * 2.0 + k4x) * dt / 6.0;
    m_y += (k1y + k2y * 2.0 + k3y * 2.0 + k4y) * dt / 6.0;
    m_z += (k1z + k2z * 2.0 + k3z * 2.0 + k4z) * dt / 6.0;
}

PresetGrassFlow::PresetGrassFlow() {}

void PresetGrassFlow::Initialize() {
    m_emission_type_name = "Cylinder";
    m_render_type_name = "Grass";
    m_lorenz.m_sigma = 10.0;
    m_lorenz.m_rho = 28.0;
    m_lorenz.m_beta = 8.0 / 3.0;
    m_lorenz.m_x = 10.0;
    m_lorenz.m_y = 10.0;
    m_lorenz.m_z = 10.0;
    m_sequence.AddPhase(
        [this](ParticleManager* manager, float) -> int {
            manager->ClearParam();
            m_state.emitter = manager->DeployEmitter();
            ParticleEmitter* emitter = manager->GetEmitter(m_state.emitter);
            emitter->SetEmissionNumPerSec(0.0f);
            emitter->SetEmissionRadius(75.0f);
            emitter->SetEmissionArea(asVector4(makeVec(0.0f, 1.0f, 0.0f, 0.0f)));
            emitter->SetEmissionDirRange(3.14159f / 32.0f);
            emitter->SetInitialVelocity(asVector4(makeVec(0.0f, 1.0f, 0.0f, 0.0f)));
            emitter->SetLifetimeSec(10.0f);
            emitter->SetColor(Eva::EmColor32(0xffffffff), 1.0f);
            emitter->SetSize(0.3f);
            emitter->SetEmissionPosition(
                asVector4(makeVec(m_control_param.x, m_control_param.y, m_control_param.z, 1.0f)));
            emitter->SetBasePosition(asVector4(makeVec(0.0f, 0.0f, 0.0f, 1.0f)));
            emitter->SetResistance(0.5f);
            manager->SetFlowVelocity(0.0f);
            manager->SetFlowAttenuation(64.0f, 64.0f);
            manager->SetCurlParameter(asVector4(makeVec(0.1f, 0.1f, 0.1f, 0.0f)),
                                      asVector4(makeVec(0.0f, -100.0f, 0.0f, 0.0f)), 4, 16, 1.0f);
            manager->SetGravity(asVector4(makeVec(0.0f, 0.0f, 0.0f, 0.0f)));
            return 1;
        },
        ParticlePresetSequence::PHASE_CONTINUE);
    m_sequence.AddPhase(
        [this](ParticleManager* manager, float) -> int {
            ParticleEmitter* emitter = manager->GetEmitter(m_state.emitter);
            emitter->SetEmissionNumPerSec(s_grass_rate_scale * 7680.0f);
            return 1;
        },
        0);
    m_sequence.AddPhase(
        [this](ParticleManager* manager, float) -> int {
            ParticleEmitter* emitter = manager->GetEmitter(m_state.emitter);
            emitter->SetEmissionNumPerSec(s_grass_rate_scale * 128.0f);
            return 1;
        },
        0);
    m_sequence.AddPhase(
        [this](ParticleManager* manager, float elapsed) -> int {
            m_lorenz.Update(elapsed);
            float z = static_cast<float>(m_lorenz.m_z) - 20.0f;
            float y = static_cast<float>(m_lorenz.m_y);
            ParticleEmitter* emitter = manager->GetEmitter(m_state.emitter);
            Eva::EmVector wind(y, 0.0f, z, 0.0f);
            float len1 = sqrtf(wind.y * wind.y + wind.x * wind.x + wind.z * wind.z);
            float t1 = (len1 - 5.0f) / 15.0f;
            if (t1 < 0.0f) t1 = 0.0f;
            if (t1 > 1.0f) t1 = 1.0f;
            emitter->SetEmissionNumPerSec(t1 * 128.0f * s_grass_rate_scale);
            emitter->SetInitialVelocity(asVector4(makeVec(y * 0.25f, 1.0f, z * 0.25f, 0.0f)));
            float len2 = sqrtf(wind.y * wind.y + wind.x * wind.x + wind.z * wind.z);
            float t2 = (len2 - 5.0f) * 0.1f;
            if (t2 < 0.0f) t2 = 0.0f;
            if (t2 > 1.0f) t2 = 1.0f;
            manager->SetGravity(asVector4(makeVec(y * 0.25f, (1.0f - t2) * -0.98f, z * 0.25f, 0.0f)));
            return 0;
        },
        0);
    m_sequence.SetStartFunc([this](ParticleManager* manager) {
        if (m_state.emitter != ~0ull) {
            manager->ReleaseEmitter(m_state.emitter);
            m_state.emitter = ~0ull;
        }
    });
}

PresetSnowfall::PresetSnowfall() {}

void PresetSnowfall::Initialize() {
    m_emission_type_name = "Cylinder";
    m_render_type_name = "Round";
    m_sequence.AddPhase(
        [this](ParticleManager* manager, float) -> int {
            manager->ClearParam();
            m_state.emitter = manager->DeployEmitter();
            ParticleEmitter* emitter = manager->GetEmitter(m_state.emitter);
            emitter->SetEmissionNumPerSec(0.0f);
            emitter->SetEmissionRadius(0.0f);
            emitter->SetEmissionArea(asVector4(makeVec(0.0f, 1.0f, 0.0f, 0.0f)));
            emitter->SetEmissionDirRange(3.14159f * 0.5f);
            emitter->SetInitialVelocity(asVector4(makeVec(0.0f, -4.0f, 0.0f, 0.0f)));
            emitter->SetLifetimeSec(25.0f);
            emitter->SetColor(Eva::EmColor32(0xffffffff), 1.0f);
            emitter->SetSize(0.05f);
            emitter->SetEmissionPosition(asVector4(makeVec(0.0f, 0.0f, 0.0f, 1.0f)));
            emitter->SetBasePosition(asVector4(makeVec(0.0f, 0.0f, 0.0f, 1.0f)));
            emitter->SetResistance(0.0f);
            manager->SetFlowVelocity(1.0f);
            manager->SetFlowAttenuation(64.0f, 64.0f);
            manager->SetCurlParameter(asVector4(makeVec(1.0f, 1.0f, 1.0f, 0.0f)),
                                      asVector4(makeVec(0.0f, -100.0f, 0.0f, 0.0f)), 4, 128, 1.0f);
            manager->SetGravity(asVector4(makeVec(0.0f, 0.0f, 0.0f, 0.0f)));
            return 1;
        },
        ParticlePresetSequence::PHASE_CONTINUE);
    m_sequence.AddPhase(
        [this](ParticleManager* manager, float) -> int {
            ParticleEmitter* emitter = manager->GetEmitter(m_state.emitter);
            emitter->SetEmissionNumPerSec(900000.0f);
            emitter->SetEmissionRadius(150.0f);
            emitter->SetEmissionArea(asVector4(makeVec(0.0f, 1.0f, 0.0f, m_control_param.y)));
            emitter->SetEmissionPosition(
                asVector4(makeVec(m_control_param.x, m_control_param.y * 0.5f, m_control_param.z, 1.0f)));
            return 1;
        },
        0);
    m_sequence.AddPhase(
        [this](ParticleManager* manager, float) -> int {
            ParticleEmitter* emitter = manager->GetEmitter(m_state.emitter);
            emitter->SetEmissionNumPerSec(1000.0f);
            emitter->SetEmissionRadius(120.0f);
            emitter->SetEmissionArea(asVector4(makeVec(0.0f, 1.0f, 0.0f, 0.0f)));
            emitter->SetEmissionPosition(
                asVector4(makeVec(m_control_param.x, m_control_param.y, m_control_param.z, 1.0f)));
            return 1;
        },
        0);
    m_sequence.AddPhase([](ParticleManager*, float) -> int { return 0; }, 0);
    m_sequence.SetStartFunc([this](ParticleManager* manager) {
        if (m_state.emitter != ~0ull) {
            manager->ReleaseEmitter(m_state.emitter);
            m_state.emitter = ~0ull;
        }
    });
}

PresetWelding::PresetWelding() {}

void PresetWelding::Initialize() {
    m_emission_type_name = "Sphere";
    m_render_type_name = "Line";
    m_repeat = 1;
    // Advances the timer; true from the frame nearest to the time on.
    auto isElapsed = [](float& timer, float elapsed, float time) -> int {
        timer += elapsed;
        return timer + elapsed * 0.5f >= time;
    };
    m_sequence.AddPhase(
        [this](ParticleManager* manager, float) -> int {
            manager->ClearParam();
            m_state.emitter = manager->DeployEmitter();
            ParticleEmitter* emitter = manager->GetEmitter(m_state.emitter);
            emitter->SetEmissionNumPerSec(60.0f);
            emitter->SetEmissionRadius(0.1f);
            emitter->SetEmissionDirRange(1.57f);
            emitter->SetInitialVelocity(asVector4(makeVec(0.0f, 15.0f, 0.0f, 0.0f)));
            emitter->SetLifetimeSec(0.7f);
            emitter->SetColor(Eva::EmColor32(0xffff7f00), 1.0f);
            emitter->SetSize(0.025f);
            emitter->SetEmissionPosition(
                asVector4(makeVec(m_control_param.x, m_control_param.y, m_control_param.z, 1.0f)));
            emitter->SetBasePosition(asVector4(makeVec(0.0f, 0.0f, 0.0f, 1.0f)));
            emitter->SetResistance(5.0f);
            manager->SetFlowVelocity(0.0f);
            manager->SetFlowAttenuation(0.0f, 0.0f);
            manager->SetCurlParameter(asVector4(makeVec(1.0f, 1.0f, 1.0f, 0.0f)),
                                      asVector4(makeVec(0.0f, -100.0f, 0.0f, 0.0f)), 4, 128, 1.0f);
            manager->SetGravity(asVector4(makeVec(0.0f, -15.0f, 0.0f, 0.0f)));
            return 1;
        },
        ParticlePresetSequence::PHASE_CONTINUE);
    m_sequence.AddPhase(
        [this](ParticleManager* manager, float) -> int {
            ParticleEmitter* emitter = manager->GetEmitter(m_state.emitter);
            emitter->SetEmissionNumPerSec(1000.0f);
            m_state.timer = 0.0f;
            return 1;
        },
        ParticlePresetSequence::PHASE_CONTINUE);
    m_sequence.AddPhase(
        [this, isElapsed](ParticleManager*, float elapsed) -> int {
            return isElapsed(m_state.timer, elapsed, 1.0f);
        },
        0);
    m_sequence.AddPhase(
        [this](ParticleManager* manager, float) -> int {
            ParticleEmitter* emitter = manager->GetEmitter(m_state.emitter);
            emitter->SetEmissionNumPerSec(0.0f);
            m_state.timer = 0.0f;
            return 1;
        },
        ParticlePresetSequence::PHASE_CONTINUE);
    m_sequence.AddPhase(
        [this, isElapsed](ParticleManager*, float elapsed) -> int {
            return isElapsed(m_state.timer, elapsed, 1.0f);
        },
        ParticlePresetSequence::PHASE_RESTART);
    m_sequence.SetStartFunc([this](ParticleManager* manager) {
        if (m_state.emitter != ~0ull) {
            manager->ReleaseEmitter(m_state.emitter);
            m_state.emitter = ~0ull;
        }
    });
}

}  // namespace MassPtcl
}  // namespace XG
