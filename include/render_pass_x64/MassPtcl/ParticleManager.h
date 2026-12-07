#pragma once
// XG::MassPtcl::ParticleManager: the emitters of one massive particles client,
// in a map keyed by handle, with the flow and curl noise parameters the
// simulation shader reads.
#include <map>
#include <memory>
#include <utility>
#include "XG/Api.h"
#include "XG/FixedSizeAllocator.h"
#include "XG/Math.h"
#include "XG/Monitor.h"
#include "Eva/EmRandom.h"
#include "Eva/EmSprite.h"

namespace XG {
namespace MassPtcl {

class RENDERPASS_API ParticleEmitter {
public:
    explicit ParticleEmitter(unsigned int seed);
    ~ParticleEmitter() {}

    void Update(float elapsed);
    void ResetState() {
        m_random.SetSeed(m_seed);
        m_timer = 0.0f;
        m_emission_num = 0;
        m_emission_seed = 0;
    }

    const Vector4& GetBasePosition() const { return m_base_position; }
    void SetBasePosition(const Vector4& position) { m_base_position = position; }
    const Vector4& GetEmissionPosition() const { return m_emission_position; }
    void SetEmissionPosition(const Vector4& position) { m_emission_position = position; }
    float GetEmissionRadius() const { return m_emission_radius; }
    void SetEmissionRadius(float radius) { m_emission_radius = radius; }
    const Vector4& GetEmissionArea() const { return m_emission_area; }
    void SetEmissionArea(const Vector4& area) { m_emission_area = area; }
    float GetEmissionDirRange() const { return m_emission_dir_range; }
    void SetEmissionDirRange(float range) { m_emission_dir_range = range; }
    const Vector4& GetInitialVelocity() const { return m_initial_velocity; }
    void SetInitialVelocity(const Vector4& velocity) { m_initial_velocity = velocity; }
    float GetEmissionNumPerSec() const { return m_emission_num_per_sec; }
    void SetEmissionNumPerSec(float num) {
        m_emission_num_per_sec = num;
        m_timer = 0.0f;
    }
    unsigned int GetEmissionNum() const { return m_emission_num; }
    unsigned int GetEmissionRandomSeed() const { return m_emission_seed; }
    float GetLifetimeSec() const { return m_lifetime_sec; }
    void SetLifetimeSec(float sec) { m_lifetime_sec = sec; }
    const Eva::EmColor32& GetColor() { return m_color; }
    void SetColor(const Eva::EmColor32& color, float glare_coeff) {
        m_color = color;
        m_glare_color_coeff = glare_coeff;
    }
    float GetGlareColorCoeff() const { return m_glare_color_coeff; }
    float GetSize() const { return m_size; }
    void SetSize(float size) { m_size = size; }
    float GetResistance() const { return m_resistance; }
    void SetResistance(float resistance) { m_resistance = resistance; }

private:
    Eva::EmRandom m_random;           // 0x00
    unsigned int m_seed;              // 0x10 the seed ResetState restarts from
    float m_timer;                    // 0x14 time to the next emission
    unsigned int m_emission_num;      // 0x18 particles to emit this frame
    unsigned int m_emission_seed;     // 0x1c
    float m_emission_num_per_sec;     // 0x20
    int m_pad24[3];
    Vector4 m_base_position;          // 0x30
    Vector4 m_emission_position;      // 0x40
    float m_emission_radius;          // 0x50
    int m_pad54[3];
    Vector4 m_emission_area;          // 0x60
    float m_emission_dir_range;       // 0x70
    int m_pad74[3];
    Vector4 m_initial_velocity;       // 0x80
    float m_lifetime_sec;             // 0x90
    Eva::EmColor32 m_color;           // 0x94
    float m_glare_color_coeff;        // 0x98
    float m_size;                     // 0x9c
    float m_resistance;               // 0xa0
    int m_pada4[3];
};

class RENDERPASS_API ParticleManager {
public:
    enum { EMITTER_NUM_MAX = 0x80 };

    // Returns emitters to their pool.
    struct ParticleEmitterDeleter {
        ParticleEmitterDeleter() : m_allocator(nullptr) {}
        explicit ParticleEmitterDeleter(FixedSizeAllocator* allocator) : m_allocator(allocator) {}
        void operator()(ParticleEmitter* emitter) const {
            emitter->~ParticleEmitter();
            m_allocator->Deallocate(emitter);
        }
        FixedSizeAllocator* m_allocator;
    };
    typedef std::unique_ptr<ParticleEmitter, ParticleEmitterDeleter> EmitterPtr;
    typedef std::map<unsigned __int64, EmitterPtr, std::less<unsigned __int64>,
                     FixedSizeSTLAllocator<std::pair<const unsigned __int64, EmitterPtr> > >
        EmitterMap;

    ParticleManager();
    ~ParticleManager();

    unsigned __int64 DeployEmitter();
    void ReleaseEmitter(unsigned __int64 handle);
    void ReleaseAllEmitters();
    ParticleEmitter* GetEmitter(unsigned __int64 handle);
    unsigned int GetEmitterNum() const;
    std::pair<EmitterMap::iterator, EmitterMap::iterator> EnumerateEmitters();

    void Update(float elapsed);
    void ResetState();
    void ClearParam() {
        const Vector4 zero = {0.0f, 0.0f, 0.0f, 0.0f};
        const Vector4 one = {1.0f, 1.0f, 1.0f, 0.0f};
        SetFlowVelocity(0.0f);
        SetFlowAttenuation(0.0f, 0.0f);
        SetGravity(zero);
        SetCurlParameter(one, zero, 0, 0, 0.0f);
        SetRenderParamVS(0, zero);
        SetRenderParamVS(1, zero);
    }

    float GetElapsedTime() const { return m_elapsed_time; }
    float GetFlowVelocity() const { return m_flow_velocity; }
    void SetFlowVelocity(float velocity) { m_flow_velocity = velocity; }
    float GetFlowAttenuationStart() const { return m_flow_attenuation_start; }
    float GetFlowAttenuationEnd() const { return m_flow_attenuation_end; }
    void SetFlowAttenuation(float start, float end) {
        m_flow_attenuation_start = start;
        m_flow_attenuation_end = end;
    }
    const Vector4& GetGravity() const { return m_gravity; }
    void SetGravity(const Vector4& gravity) { m_gravity = gravity; }
    const Vector4& GetCurlScale() const { return m_curl_scale; }
    const Vector4& GetCurlOffset() const { return m_curl_offset; }
    unsigned short GetCurlOctaves() const { return m_curl_octaves; }
    unsigned short GetCurlWavelength() const { return m_curl_wavelength; }
    float GetCurlPersistence() const { return m_curl_persistence; }
    void SetCurlParameter(const Vector4& scale, const Vector4& offset, unsigned short octaves,
                          unsigned short wavelength, float persistence) {
        m_curl_scale = scale;
        m_curl_offset = offset;
        m_curl_persistence = persistence;
        m_curl_octaves = octaves;
        m_curl_wavelength = wavelength;
    }
    const Vector4& GetRenderParamVS(unsigned int index) const { return m_render_param_vs[index]; }
    void SetRenderParamVS(unsigned int index, const Vector4& param) { m_render_param_vs[index] = param; }

private:
    unsigned __int64 allocEmitterHandle() {
        if (m_free_handle_num > 0) {
            unsigned int idx = m_free_handle_num - 1;
            unsigned __int64 handle = m_free_handles[idx];
            m_free_handle_num = idx;
            return handle;
        }
        if (m_free_handle_num >= EMITTER_NUM_MAX) return ~0ull;
        return m_next_handle_index++;
    }
    void releaseEmitterHandle(unsigned __int64 handle) {
        if (m_free_handle_num <= EMITTER_NUM_MAX) {
            // Bump the serial in the high half so stale handles miss.
            unsigned __int64 serial = (handle >> 32) + 1;
            m_free_handles[m_free_handle_num] = (serial << 32) | (handle & 0xffffffff);
            ++m_free_handle_num;
        }
    }
    void releaseAllEmitterHandles() {
        m_free_handle_num = 0;
        m_next_handle_index = 0;
    }

    Eva::EmRandom m_random;                             // 0x000
    float m_elapsed_time;                               // 0x010
    int m_pad14[3];
    float m_flow_velocity;                              // 0x020
    float m_flow_attenuation_start;                     // 0x024
    float m_flow_attenuation_end;                       // 0x028
    int m_pad2c;
    Vector4 m_gravity;                                  // 0x030
    Vector4 m_curl_scale;                               // 0x040
    Vector4 m_curl_offset;                              // 0x050
    unsigned short m_curl_octaves;                      // 0x060
    unsigned short m_curl_wavelength;                   // 0x062
    float m_curl_persistence;                           // 0x064
    int m_pad68[2];
    Vector4 m_render_param_vs[2];                       // 0x070
    unsigned __int64 m_free_handles[EMITTER_NUM_MAX];   // 0x090
    unsigned int m_free_handle_num;                     // 0x490
    unsigned int m_next_handle_index;                   // 0x494
    Monitor m_monitor;                                  // 0x498
    std::unique_ptr<FixedSizeAllocator> m_emitter_allocator;  // 0x4c0
    std::unique_ptr<FixedSizeAllocator> m_node_allocator;     // 0x4c8
    EmitterMap m_emitters;                              // 0x4d0
};

}  // namespace MassPtcl
}  // namespace XG
