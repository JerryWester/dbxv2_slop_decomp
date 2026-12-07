// XG::MassPtcl::ParticleManager and ParticleEmitter.
#include "MassPtcl/ParticleManager.h"
#include "XG/Heap.h"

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
    const Vector4 origin = {0.0f, 0.0f, 0.0f, 1.0f};
    const Vector4 zero = {0.0f, 0.0f, 0.0f, 0.0f};
    m_base_position = origin;
    m_emission_position = origin;
    m_emission_radius = 0.0f;
    m_emission_area = zero;
    m_emission_dir_range = 0.0f;
    m_initial_velocity = zero;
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

}  // namespace MassPtcl
}  // namespace XG
