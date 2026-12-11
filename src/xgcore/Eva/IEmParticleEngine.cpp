#include <string>
#include "XG/Heap.h"
#include "Eva/EmRandom.h"
#include "Eva/IEmParticleEngine.h"

namespace XG {
namespace Eva {

namespace {

struct ParticlePoolPrefix {
    unsigned char opaque00[0x18];
    unsigned int capacity;  // +0x18
    unsigned int used;      // +0x1c
    unsigned int peak;      // +0x20
    unsigned char opaque24[0x0c];
};
static_assert(sizeof(ParticlePoolPrefix) == 0x30, "ParticlePoolPrefix size");

}  // namespace

// GUESS: concrete particle engine implementation (0x3a8 bytes, 16-byte aligned).
// Heavy engine methods and ctor/dtor remain external; this TU implements the
// interface lifecycle, factory, getters/setters, debug config, name, stats, and UpdateParticle.
class EmParticleEngine : public IEmParticleEngine {
public:
    EmParticleEngine();
    ~EmParticleEngine() override;

    void vf02() override;
    void vf03() override;
    void vf04() override;
    void vf05() override;
    ParticleObject* CreateParticle(const void* data, EmMaterialContainer* mat,
                                   void* unk, float scale) override;
    void RemoveParticle(ParticleObject* particle) override;
    void vf08() override;
    void StopParticle(ParticleObject* particle) override;
    void vf10() override;
    void UpdateParticle(ParticleObject* particle) override;
    void vf12() override;
    void DrawParticle(ParticleObject* particle, EmDrawContext* ctx) override;
    void DrawAll(EmDrawContext* ctx, int a, int b) override;
    void vf15() override;
    void SetMode(int mode) override;
    void SetFrameRate(float fps) override;
    void SetRandomSeed(unsigned int seed) override;
    unsigned int GetRandomSeed() const override;
    int IsInitialized() const override;
    void RegisterResource(int flag, EmMaterialContainer* mat, const void* data) override;
    void vf22() override;
    void DebugDrawParticle(ParticleObject* particle, EmDrawContext* ctx) override;
    void SetDebugConfig(const ParticleDebugConfig* config) override;
    void GetUsedCounts(ParticleCounts* counts) const override;
    void GetPeakCounts(ParticleCounts* counts) const override;
    void GetCapacities(ParticleCounts* counts) const override;
    const ParticleDebugConfig* GetDebugConfig() const override;
    void SetName(const char* name) override;
    const char* GetName() const override;
    void ResetStats() override;
    const ParticleStats* GetStats() const override;

private:
    unsigned char m_pad08[0x78];          // +0x008..+0x080
    ParticlePoolPrefix m_pool0;           // +0x080 (+0x98 cap, +0x9c used, +0xa0 peak)
    ParticlePoolPrefix m_pool1;           // +0x0b0 (+0xc8 cap, +0xcc used, +0xd0 peak)
    ParticlePoolPrefix m_pool2;           // +0x0e0 (+0xf8 cap, +0xfc used, +0x100 peak)
    ParticlePoolPrefix m_pool4;           // +0x110 (+0x128 cap, +0x12c used, +0x130 peak)
    ParticlePoolPrefix m_pool3;           // +0x140 (+0x158 cap, +0x15c used, +0x160 peak)
    unsigned char m_pad170[0x30];         // +0x170..+0x1a0
    ParticlePoolPrefix m_pool5;           // +0x1a0 (+0x1b8 cap, +0x1bc used, +0x1c0 peak)
    unsigned char m_pad1d0[0xd8];         // +0x1d0..+0x2a8
    EmRandom m_random;                    // +0x2a8..+0x2b8
    float m_frame_step;                   // +0x2b8
    int m_mode;                           // +0x2bc
    int m_initialized;                    // +0x2c0
    unsigned char m_pad2c4[0x6c];         // +0x2c4..+0x330
    std::string m_name;                   // +0x330..+0x350
    ParticleDebugConfig m_debug_config;   // +0x350..+0x388
    ParticleStats m_stats;                // +0x388..+0x398
    unsigned char m_pad398[0x10];         // +0x398..+0x3a8
};
static_assert(sizeof(EmParticleEngine) == 0x3a8, "EmParticleEngine size");

IEmParticleEngine::IEmParticleEngine() {}
IEmParticleEngine::~IEmParticleEngine() {}
void IEmParticleEngine::Uninstantiate() { delete this; }

IEmParticleEngine* IEmParticleEngine::Instantiate(const char* name, int line,
                                                  const char* file, void*) {
    return new (name, line, file) EmParticleEngine();
}

void EmParticleEngine::UpdateParticle(ParticleObject* particle) {
    if (particle != nullptr) {
        particle->UpdateStep(m_frame_step);
    }
}

void EmParticleEngine::SetMode(int mode) {
    m_mode = mode;
}

void EmParticleEngine::SetFrameRate(float fps) {
    m_frame_step = 1.0f / fps;
}

void EmParticleEngine::SetRandomSeed(unsigned int seed) {
    m_random.SetSeed(seed);
}

unsigned int EmParticleEngine::GetRandomSeed() const {
    return m_random.GetSeed();
}

int EmParticleEngine::IsInitialized() const {
    return m_initialized;
}

void EmParticleEngine::SetDebugConfig(const ParticleDebugConfig* config) {
    m_debug_config = *config;
}

void EmParticleEngine::GetUsedCounts(ParticleCounts* counts) const {
    counts->pool0 = m_pool0.used;
    counts->pool1 = m_pool1.used;
    counts->pool2 = m_pool2.used;
    counts->pool3 = m_pool3.used;
    counts->pool4 = m_pool4.used;
    counts->pool5 = m_pool5.used;
}

void EmParticleEngine::GetPeakCounts(ParticleCounts* counts) const {
    counts->pool0 = m_pool0.peak;
    counts->pool1 = m_pool1.peak;
    counts->pool2 = m_pool2.peak;
    counts->pool3 = m_pool3.peak;
    counts->pool4 = m_pool4.peak;
    counts->pool5 = m_pool5.peak;
}

void EmParticleEngine::GetCapacities(ParticleCounts* counts) const {
    counts->pool0 = m_pool0.capacity;
    counts->pool1 = m_pool1.capacity;
    counts->pool2 = m_pool2.capacity;
    counts->pool3 = m_pool3.capacity;
    counts->pool4 = m_pool4.capacity;
    counts->pool5 = m_pool5.capacity;
}

const ParticleDebugConfig* EmParticleEngine::GetDebugConfig() const {
    return &m_debug_config;
}

void EmParticleEngine::SetName(const char* name) {
    m_name = name;
}

const char* EmParticleEngine::GetName() const {
    return m_name.c_str();
}

void EmParticleEngine::ResetStats() {
    m_stats.stat0 = 0;
    m_stats.stat1 = 0;
}

const ParticleStats* EmParticleEngine::GetStats() const {
    return &m_stats;
}

}  // namespace Eva
}  // namespace XG
