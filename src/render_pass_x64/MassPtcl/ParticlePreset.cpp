// XG::MassPtcl::ParticlePresetBase and its presets: construction, the phase
// list and the start callback. The presets' Initialize overrides and the
// phase/start lambdas they register are not decompiled yet.
#include "MassPtcl/ParticlePreset.h"
#include "XG/Heap.h"

// Retail calls the shared out-of-line string constructor (sub_18005d830)
// and, from the destructor, the out-of-line string and phase vector
// destructors (ICF-folded with _Tidy_deallocate and _Tidy).
extern template std::basic_string<char>::basic_string(const char*);
extern template std::basic_string<char>::~basic_string();
extern template std::vector<XG::MassPtcl::ParticlePresetSequence::Phase>::~vector();

namespace XG {
namespace MassPtcl {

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

PresetConfettiFall::PresetConfettiFall() {
    m_emitter = ~0ull;
}

PresetEmberParticles::PresetEmberParticles() {
    m_emitter = ~0ull;
}

PresetEnergyEmission::PresetEnergyEmission() {
    m_angle = 0.0f;
    m_emitter = ~0ull;
}

PresetExplosion::PresetExplosion() {
    m_angle = 0.0f;
    m_emitter = ~0ull;
}

PresetFireball::PresetFireball() {
    m_angle = 0.0f;
    m_emitter = ~0ull;
}

PresetFriction::PresetFriction() {
    m_angle = 0.0f;
    m_emitter = ~0ull;
}

PresetGrassFlow::PresetGrassFlow() {
    m_emitter = ~0ull;
}

PresetSnowfall::PresetSnowfall() {
    m_emitter = ~0ull;
}

PresetWelding::PresetWelding() {
    m_angle = 0.0f;
    m_emitter = ~0ull;
}

}  // namespace MassPtcl
}  // namespace XG
