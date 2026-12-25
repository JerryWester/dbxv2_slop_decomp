#pragma once
#include "XG/Api.h"

namespace XG {
namespace Eva {

class EmDrawContext;
class EmMaterialContainer;
class EmRandom;
struct EmMatrix;

// GUESS: 0x38-byte debug config returned/set by IEmParticleEngine slots 24/28.
// Only m_flags bit 0 is reviewed (ParticleContainer::vf22). The 0x38-byte copy
// is a member-wise copy of one scalar plus a 13-dword array: the retail copy
// switches its source register after the first array dword, and that matches
// only this split (1+13). GUESS: the remaining 13 dwords are unnamed.
struct ParticleDebugConfig {
    ParticleDebugConfig() {}
    ParticleDebugConfig(const ParticleDebugConfig& o) : m_flags(o.m_flags) {
        for (int i = 0; i < 13; ++i) {
            m_data[i] = o.m_data[i];
        }
    }
    ParticleDebugConfig& operator=(const ParticleDebugConfig& o) {
        m_flags = o.m_flags;
        m_data[0] = o.m_data[0];
        for (int i = 1; i < 13; ++i) {
            m_data[i] = o.m_data[i];
        }
        return *this;
    }

    unsigned int m_flags;    // 0x00
    unsigned int m_data[13]; // 0x04..0x38
};

// GUESS: six-pool count report returned by GetUsedCounts/GetPeakCounts/GetCapacities.
struct ParticleCounts {
    unsigned int pool0;
    unsigned int pool1;
    unsigned int pool2;
    unsigned int pool3;
    unsigned int pool4;
    unsigned int pool5;
};

// GUESS: 16-byte particle engine stats block at +0x388.
struct ParticleStats {
    ParticleStats() : stat2(0), stat3(0) {}

    void AddDraw(unsigned int primitives, unsigned int vertices) {
        ++draw_count;
        if (draw_count > max_draw_count) max_draw_count = draw_count;
        primitive_count += primitives;
        if (primitive_count > max_primitive_count) max_primitive_count = primitive_count;
        vertex_count += vertices;
        if (vertex_count > max_vertex_count) max_vertex_count = vertex_count;
    }

    union {
        struct {
            unsigned long long stat0;
            unsigned long long stat1;
        };
        struct {
            unsigned int draw_count;       // 0x00 of the current frame
            unsigned int primitive_count;  // 0x04
            unsigned int vertex_count;     // 0x08
            unsigned int unk0c;
        };
    };
    union {
        struct {
            unsigned long long stat2;
            unsigned long long stat3;
        };
        struct {
            unsigned int max_draw_count;       // 0x10 the greatest values since the start
            unsigned int max_primitive_count;  // 0x14
            unsigned int max_vertex_count;     // 0x18
            unsigned int unk1c;
        };
    };
};

// GUESS: particle instance interface (observed from DBXV2 Game/Vfx/Particle).
class ParticleObject {
public:
    virtual ~ParticleObject() {}                      // [0] +0x00
    // Moves the particle; a jump also moves what it already emitted.
    virtual void SetMatrix(const EmMatrix* matrix, int jump) = 0;  // [1] +0x08
    virtual void vf02(float value) = 0;               // [2] +0x10
    virtual void SetDelta(float delta) = 0;           // [3] +0x18
    // Null selects the numbers of the particle itself.
    virtual void SetRandom(const EmRandom* random) = 0;  // [4] +0x20
    virtual void SetFlags(unsigned int flags) = 0;    // [5] +0x28
    virtual unsigned int GetFlags() const = 0;        // [6] +0x30
    virtual int IsFinished() const = 0;               // [7] +0x38
    virtual void vf08(void* arg0, int arg1) = 0;      // [8] +0x40
    // Resets the nodes of the emitter with this name, or of all without one.
    virtual void ResetNodes(const char* name) = 0;    // [9] +0x48
};

// GUESS: particle engine interface (33 slots; calls observed from DBXV2 Game/Vfx/Particle + ParticleContainer).
class XGCORE_API IEmParticleEngine {
public:
    IEmParticleEngine();

    virtual void Uninstantiate();                                                      // [0]  +0x00
    virtual ~IEmParticleEngine();                                                      // [1]  +0x08
    virtual int Initialize(const ParticleCounts* counts, void* memory) = 0;            // [2]  +0x10
    virtual void Finalize() = 0;                                                       // [3]  +0x18
    virtual void Clear() = 0;                                                          // [4]  +0x20
    virtual void ClearSources() = 0;                                                   // [5]  +0x28
    virtual ParticleObject* CreateParticle(const void* data, EmMaterialContainer* mat,
                                           void* flags, float scale) = 0;              // [6]  +0x30 32-bit flags
    virtual void RemoveParticle(ParticleObject* particle) = 0;                         // [7]  +0x38
    virtual void RemoveParticles(unsigned int flags, int match) = 0;                   // [8]  +0x40
    virtual void StopParticle(ParticleObject* particle) = 0;                           // [9]  +0x48
    virtual void StopParticles(unsigned int flags, int match) = 0;                     // [10] +0x50
    virtual void UpdateParticle(ParticleObject* particle) = 0;                         // [11] +0x58
    virtual void UpdateParticles(unsigned int flags, int match) = 0;                   // [12] +0x60
    virtual void DrawParticle(ParticleObject* particle, EmDrawContext* ctx) = 0;       // [13] +0x68
    virtual void DrawAll(EmDrawContext* ctx, int flags, int match) = 0;                // [14] +0x70
    virtual unsigned int GetMemorySize(const ParticleCounts* counts) const = 0;        // [15] +0x78
    virtual void SetMode(int mode) = 0;                                                // [16] +0x80
    virtual void SetFrameRate(float fps) = 0;                                          // [17] +0x88
    virtual void SetRandomSeed(unsigned int seed) = 0;                                 // [18] +0x90
    virtual unsigned int GetRandomSeed() const = 0;                                    // [19] +0x98
    virtual int IsInitialized() const = 0;                                             // [20] +0xa0
    virtual void RegisterResource(int type, EmMaterialContainer* mat,
                                  const void* data) = 0;                               // [21] +0xa8
    virtual void UnregisterResources() = 0;                                            // [22] +0xb0
    virtual void DebugDrawParticle(ParticleObject* particle, EmDrawContext* ctx) = 0;  // [23] +0xb8
    virtual void SetDebugConfig(const ParticleDebugConfig* config) = 0;                // [24] +0xc0
    virtual void GetUsedCounts(ParticleCounts* counts) const = 0;                      // [25] +0xc8
    virtual void GetPeakCounts(ParticleCounts* counts) const = 0;                      // [26] +0xd0
    virtual void GetCapacities(ParticleCounts* counts) const = 0;                      // [27] +0xd8
    virtual const ParticleDebugConfig* GetDebugConfig() const = 0;                     // [28] +0xe0
    virtual void SetName(const char* name) = 0;                                        // [29] +0xe8
    virtual const char* GetName() const = 0;                                           // [30] +0xf0
    virtual void ResetStats() = 0;                                                     // [31] +0xf8
    virtual const ParticleStats* GetStats() const = 0;                                 // [32] +0x100

    static IEmParticleEngine* Instantiate(const char* name, int line, const char* file, void* unused);
};

}  // namespace Eva
}  // namespace XG
