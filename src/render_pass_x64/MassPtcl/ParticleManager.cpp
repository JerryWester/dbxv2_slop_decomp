// XG::MassPtcl::ParticleManager and ParticleEmitter.
#include "MassPtcl/ParticleManager.h"
#include "XG/Heap.h"
#include <xmmintrin.h>

namespace XG {
namespace MassPtcl {

static inline Vector4 makeVector4(float x, float y, float z, float w) {
    Vector4 v = {x, y, z, w};
    return v;
}

ParticleEmitter::ParticleEmitter(unsigned int seed)
    : m_random(seed),
      m_seed(seed),
      m_timer(0.0f),
      m_emission_num(0),
      m_emission_seed(0),
      m_emission_num_per_sec(0.0f) {
    _mm_storeu_ps(&m_position.base.x, _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f));
    _mm_storeu_ps(&m_position.emission.x, _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f));
    m_emission_radius = 0.0f;
    _mm_storeu_ps(&m_emission_area.x, _mm_setzero_ps());
    m_emission_dir_range = 0.0f;
    _mm_storeu_ps(&m_initial_velocity.x, _mm_setzero_ps());
    m_lifetime_sec = 0.0f;
    m_color = Eva::EmColor32(0xffffffff);
    m_glare_color_coeff = 0.0f;
    m_size = 1.0f;
    m_resistance = 0.0f;
}

// Works out how many particles to emit this frame.
void ParticleEmitter::Update(float elapsed) {
    if (elapsed > 0.0f) {
        m_emission_seed = m_random.GetInt();
        float fps = 1.0f / elapsed;
        m_timer -= elapsed;
        if (m_timer > 0.0f) {
            m_emission_num = 0;
        } else if (!(m_emission_num_per_sec > 0.0f)) {
            m_timer = 0.0f;
            m_emission_num = 0;
        } else {
            float interval = 1.0f / m_emission_num_per_sec;
            if (interval > elapsed) {
                m_timer = interval;
                m_emission_num = 1;
            } else {
                m_timer = 0.0f;
                m_emission_num = (unsigned int)((m_emission_num_per_sec + fps * 0.5f) / fps);
            }
        }
    }
}

ParticleManager::ParticleManager()
    : m_elapsed_time(0.0f),
      m_flow_velocity(0.0f),
      m_flow_attenuation_start(0.0f),
      m_flow_attenuation_end(0.0f),
      m_gravity(makeVector4(0.0f, 0.0f, 0.0f, 0.0f)),
      m_curl_scale(makeVector4(1.0f, 1.0f, 1.0f, 0.0f)),
      m_curl_offset(makeVector4(0.0f, 0.0f, 0.0f, 0.0f)),
      m_curl_octaves(0),
      m_curl_wavelength(0),
      m_curl_persistence(0.0f),
      m_render_param_vs{makeVector4(0.0f, 0.0f, 0.0f, 0.0f), makeVector4(0.0f, 0.0f, 0.0f, 0.0f)},
      m_free_handle_num(0),
      m_next_handle_index(0),
      m_monitor(0),
      m_emitter_allocator(XG_NEW FixedSizeAllocator(FixedSizeAllocatorDesc(sizeof(ParticleEmitter), EMITTER_NUM_MAX, 8),
                                                    FixedSizeAllocatorPoolBuf())),
      // Map nodes, plus the head node and one spare.
      m_node_allocator(XG_NEW FixedSizeAllocator(
          FixedSizeAllocatorDesc(sizeof(std::_Tree_node<EmitterMap::value_type, void*>), EMITTER_NUM_MAX + 2, 8),
          FixedSizeAllocatorPoolBuf())),
      m_emitters(std::less<unsigned __int64>(), EmitterMap::allocator_type(m_node_allocator.get())) {}

ParticleManager::~ParticleManager() {}

unsigned __int64 ParticleManager::DeployEmitter() {
    MonitorLock lock(m_monitor);
    unsigned __int64 handle = allocEmitterHandle();
    EmitterPtr emitter(new (m_emitter_allocator->Allocate()) ParticleEmitter(m_random.GetInt()),
                       ParticleEmitterDeleter(m_emitter_allocator.get()));
    m_emitters.emplace(handle, std::move(emitter));
    return handle;
}

std::pair<ParticleManager::EmitterMap::iterator, ParticleManager::EmitterMap::iterator>
ParticleManager::EnumerateEmitters() {
    MonitorLock lock(m_monitor);
    return std::make_pair(m_emitters.begin(), m_emitters.end());
}

ParticleEmitter* ParticleManager::GetEmitter(unsigned __int64 handle) {
    MonitorLock lock(m_monitor);
    EmitterMap::iterator it = m_emitters.find(handle);
    return it == m_emitters.end() ? nullptr : it->second.get();
}

unsigned int ParticleManager::GetEmitterNum() const {
    MonitorLock lock(const_cast<Monitor&>(m_monitor));
    return (unsigned int)m_emitters.size();
}

void ParticleManager::ReleaseAllEmitters() {
    MonitorLock lock(m_monitor);
    m_emitters.clear();
    releaseAllEmitterHandles();
}

void ParticleManager::ReleaseEmitter(unsigned __int64 handle) {
    MonitorLock lock(m_monitor);
    if (m_emitters.erase(handle)) releaseEmitterHandle(handle);
}

void ParticleManager::ResetState() {
    m_elapsed_time = 0.0f;
    EmitterMap::iterator end = m_emitters.end();
    for (EmitterMap::iterator it = m_emitters.begin(); it != end; ++it) {
        if (it->second) it->second->ResetState();
    }
}

void ParticleManager::Update(float elapsed) {
    m_elapsed_time = elapsed;
    EmitterMap::iterator end = m_emitters.end();
    for (EmitterMap::iterator it = m_emitters.begin(); it != end; ++it) {
        if (it->second) it->second->Update(m_elapsed_time);
    }
}

const Vector4& ParticleEmitter::GetBasePosition() const {
    return m_position.base;
}

void ParticleEmitter::SetBasePosition(const Vector4& position) {
    m_position.base = position;
}

const Vector4& ParticleEmitter::GetEmissionPosition() const {
    return m_position.emission;
}

void ParticleEmitter::SetEmissionPosition(const Vector4& position) {
    m_position.emission = position;
}

float ParticleEmitter::GetEmissionRadius() const {
    return m_emission_radius;
}

void ParticleEmitter::SetEmissionRadius(float radius) {
    m_emission_radius = radius;
}

const Vector4& ParticleEmitter::GetEmissionArea() const {
    return m_emission_area;
}

void ParticleEmitter::SetEmissionArea(const Vector4& area) {
    m_emission_area = area;
}

float ParticleEmitter::GetEmissionDirRange() const {
    return m_emission_dir_range;
}

void ParticleEmitter::SetEmissionDirRange(float range) {
    m_emission_dir_range = range;
}

const Vector4& ParticleEmitter::GetInitialVelocity() const {
    return m_initial_velocity;
}

void ParticleEmitter::SetInitialVelocity(const Vector4& velocity) {
    m_initial_velocity = velocity;
}

float ParticleEmitter::GetEmissionNumPerSec() const {
    return m_emission_num_per_sec;
}

void ParticleEmitter::SetEmissionNumPerSec(float num) {
    m_emission_num_per_sec = num;
    m_timer = 0.0f;
}

float ParticleEmitter::GetLifetimeSec() const {
    return m_lifetime_sec;
}

void ParticleEmitter::SetLifetimeSec(float sec) {
    m_lifetime_sec = sec;
}

const Eva::EmColor32& ParticleEmitter::GetColor() {
    return m_color;
}

void ParticleEmitter::SetColor(const Eva::EmColor32& color, float glare_coeff) {
    m_color = color;
    m_glare_color_coeff = glare_coeff;
}

float ParticleEmitter::GetGlareColorCoeff() const {
    return m_glare_color_coeff;
}

float ParticleEmitter::GetSize() const {
    return m_size;
}

void ParticleEmitter::SetSize(float size) {
    m_size = size;
}

float ParticleEmitter::GetResistance() const {
    return m_resistance;
}

void ParticleEmitter::SetResistance(float resistance) {
    m_resistance = resistance;
}

void ParticleManager::ClearParam() {
    const Vector4 zero = {0.0f, 0.0f, 0.0f, 0.0f};
    const Vector4 one = {1.0f, 1.0f, 1.0f, 0.0f};
    m_flow_velocity = 0.0f;
    m_flow_attenuation_start = 0.0f;
    m_flow_attenuation_end = 0.0f;
    _mm_storeu_ps(&m_gravity.x, _mm_loadu_ps(&zero.x));
    _mm_storeu_ps(&m_curl_scale.x, _mm_loadu_ps(&one.x));
    _mm_storeu_ps(&m_curl_offset.x, _mm_loadu_ps(&zero.x));
    m_curl_octaves = 0;
    m_curl_wavelength = 0;
    m_curl_persistence = 0.0f;
    _mm_storeu_ps(&m_render_param_vs[0].x, _mm_loadu_ps(&zero.x));
    _mm_storeu_ps(&m_render_param_vs[1].x, _mm_loadu_ps(&zero.x));
}

float ParticleManager::GetElapsedTime() const {
    return m_elapsed_time;
}

float ParticleManager::GetFlowVelocity() const {
    return m_flow_velocity;
}

void ParticleManager::SetFlowVelocity(float velocity) {
    m_flow_velocity = velocity;
}

float ParticleManager::GetFlowAttenuationStart() const {
    return m_flow_attenuation_start;
}

float ParticleManager::GetFlowAttenuationEnd() const {
    return m_flow_attenuation_end;
}

void ParticleManager::SetFlowAttenuation(float start, float end) {
    m_flow_attenuation_start = start;
    m_flow_attenuation_end = end;
}

const Vector4& ParticleManager::GetGravity() const {
    return m_gravity;
}

void ParticleManager::SetGravity(const Vector4& gravity) {
    m_gravity = gravity;
}

const Vector4& ParticleManager::GetCurlScale() const {
    return m_curl_scale;
}

const Vector4& ParticleManager::GetCurlOffset() const {
    return m_curl_offset;
}

float ParticleManager::GetCurlPersistence() const {
    return m_curl_persistence;
}

void ParticleManager::SetCurlParameter(const Vector4& scale, const Vector4& offset, unsigned short octaves,
                          unsigned short wavelength, float persistence) {
    m_curl_scale = scale;
    m_curl_offset = offset;
    m_curl_persistence = persistence;
    m_curl_octaves = octaves;
    m_curl_wavelength = wavelength;
}

const Vector4& ParticleManager::GetRenderParamVS(unsigned int index) const {
    return m_render_param_vs[index];
}

void ParticleManager::SetRenderParamVS(unsigned int index, const Vector4& param) {
    m_render_param_vs[index] = param;
}

unsigned int ParticleEmitter::GetEmissionNum() const {
    return m_emission_num;
}

unsigned int ParticleEmitter::GetEmissionRandomSeed() const {
    return m_emission_seed;
}

unsigned short ParticleManager::GetCurlOctaves() const {
    return m_curl_octaves;
}

unsigned short ParticleManager::GetCurlWavelength() const {
    return m_curl_wavelength;
}

}  // namespace MassPtcl
}  // namespace XG
