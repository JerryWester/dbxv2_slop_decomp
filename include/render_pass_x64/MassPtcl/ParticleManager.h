#pragma once
// XG::MassPtcl::ParticleManager: the emitters of one massive particles client,
// in a map keyed by handle, with the flow and curl noise parameters the
// simulation shader reads.
#include <xmmintrin.h>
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

    const Vector4& GetBasePosition() const;
    void SetBasePosition(const Vector4& position);
    const Vector4& GetEmissionPosition() const;
    void SetEmissionPosition(const Vector4& position);
    float GetEmissionRadius() const;
    void SetEmissionRadius(float radius);
    const Vector4& GetEmissionArea() const;
    void SetEmissionArea(const Vector4& area);
    float GetEmissionDirRange() const;
    void SetEmissionDirRange(float range);
    const Vector4& GetInitialVelocity() const;
    void SetInitialVelocity(const Vector4& velocity);
    float GetEmissionNumPerSec() const;
    void SetEmissionNumPerSec(float num);
    unsigned int GetEmissionNum() const;
    unsigned int GetEmissionRandomSeed() const;
    float GetLifetimeSec() const;
    void SetLifetimeSec(float sec);
    const Eva::EmColor32& GetColor();
    void SetColor(const Eva::EmColor32& color, float glare_coeff);
    float GetGlareColorCoeff() const;
    float GetSize() const;
    void SetSize(float size);
    float GetResistance() const;
    void SetResistance(float resistance);

private:
    Eva::EmRandom m_random;           // 0x00
    unsigned int m_seed;              // 0x10 the seed ResetState restarts from
    float m_timer;                    // 0x14 time to the next emission
    unsigned int m_emission_num;      // 0x18 particles to emit this frame
    unsigned int m_emission_seed;     // 0x1c
    float m_emission_num_per_sec;     // 0x20
    // The vector members are 16-byte aligned: the exported implicit copy
    // operations copy only the members, never the alignment gaps. Both copy
    // the two positions as one 32-byte block (xmm0 then xmm1), so they are
    // one trivially copyable aggregate rather than two members or an array.
    __declspec(align(16)) struct { Vector4 base, emission; } m_position;  // 0x30
    float m_emission_radius;          // 0x50
    __declspec(align(16)) Vector4 m_emission_area;  // 0x60
    float m_emission_dir_range;       // 0x70
    __declspec(align(16)) Vector4 m_initial_velocity;  // 0x80
    float m_lifetime_sec;             // 0x90
    Eva::EmColor32 m_color;           // 0x94
    float m_glare_color_coeff;        // 0x98
    float m_size;                     // 0x9c
    float m_resistance;               // 0xa0
};  // 0xb0 with tail padding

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
    void ClearParam();

    float GetElapsedTime() const;
    float GetFlowVelocity() const;
    void SetFlowVelocity(float velocity);
    float GetFlowAttenuationStart() const;
    float GetFlowAttenuationEnd() const;
    void SetFlowAttenuation(float start, float end);
    const Vector4& GetGravity() const;
    void SetGravity(const Vector4& gravity);
    const Vector4& GetCurlScale() const;
    const Vector4& GetCurlOffset() const;
    unsigned short GetCurlOctaves() const;
    unsigned short GetCurlWavelength() const;
    float GetCurlPersistence() const;
    void SetCurlParameter(const Vector4& scale, const Vector4& offset, unsigned short octaves,
                          unsigned short wavelength, float persistence);
    const Vector4& GetRenderParamVS(unsigned int index) const;
    void SetRenderParamVS(unsigned int index, const Vector4& param);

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
    // What the simulation and render shaders read. GUESS: a member object with
    // its own constructor. The manager's constructor writes the vectors with
    // one shared zero register, which plain vector members do not give.
    struct Param {
        Param()
            : flow_velocity(0.0f),
              flow_attenuation_start(0.0f),
              flow_attenuation_end(0.0f) {
            _mm_storeu_ps(&gravity.x, _mm_setzero_ps());
            _mm_storeu_ps(&curl_scale.x, _mm_set_ps(0.0f, 1.0f, 1.0f, 1.0f));
            _mm_storeu_ps(&curl_offset.x, _mm_setzero_ps());
            curl_octaves = 0;
            curl_wavelength = 0;
            curl_persistence = 0.0f;
            _mm_storeu_ps(&render_param_vs[0].x, _mm_setzero_ps());
            _mm_storeu_ps(&render_param_vs[1].x, _mm_setzero_ps());
        }

        float flow_velocity;                      // 0x020 in the manager
        float flow_attenuation_start;             // 0x024
        float flow_attenuation_end;               // 0x028
        int pad2c;
        __declspec(align(16)) Vector4 gravity;    // 0x030
        Vector4 curl_scale;                       // 0x040
        Vector4 curl_offset;                      // 0x050
        unsigned short curl_octaves;              // 0x060
        unsigned short curl_wavelength;           // 0x062
        float curl_persistence;                   // 0x064
        int pad68[2];
        Vector4 render_param_vs[2];               // 0x070
    };
    Param m_param;                                      // 0x020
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
