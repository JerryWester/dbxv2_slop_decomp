#include "XG/Heap.h"
#include "Eva/IEmColorFadeEngine.h"
#include "Eva/EmHandlePool.h"
#include <list>
#include <string>

namespace XG {
namespace Eva {
IEmColorFadeEngine::IEmColorFadeEngine() {}
IEmColorFadeEngine::IEmColorFadeEngine(const IEmColorFadeEngine&) {}
IEmColorFadeEngine::~IEmColorFadeEngine() {}
void IEmColorFadeEngine::Uninstantiate() { delete this; }

// GUESS: private implementation and member names. This is an access layout,
// not a reconstruction of pool/callback lifetime. Constructor/destructor and
// all unimplemented services remain external; no opaque member is constructed
// or destroyed by source in this TU.
class ColorFadeEngine : public IEmColorFadeEngine {
public:
    ColorFadeEngine();
    ~ColorFadeEngine() override;
    int Initialize(const ColorFadeCounts* counts) override;
    void Finalize() override;
    ColorFadeEffect* CreateEffect(const ColorFadeEffectDescription* description) override;
    void RemoveEffect(ColorFadeEffect* effect) override;
    void ResetEffects() override;
    void UpdateEffects() override;
    void ResetActiveEffects() override;
    void ApplyFirstActiveEffect(ColorFadeTarget* target) override;
    void RegisterMaterialCallbacks(EmMaterialContainer* container, int flags) override;
    void UnregisterMaterialCallbacks(EmMaterialContainer* container) override;
    unsigned int GetStorageSize(const ColorFadeCounts* counts) const override;
    int IsInitialized() const override;
    void GetUsedCounts(ColorFadeCounts* counts) const override;
    void GetPeakCounts(ColorFadeCounts* counts) const override;
    void GetCapacities(ColorFadeCounts* counts) const override;
    void SetName(const char* name) override;
    const char* GetName() const override;
private:
    struct PoolPrefix {
        void* opaque_pointers[3];
        unsigned int capacity;
        unsigned int used;
        unsigned int peak;
        unsigned char reserved24[12];
    };
    struct CallbackPrefix {
        void* table;
        void* owner;
        int flags;
    };
    std::list<ColorFadeEffect*> m_effects; // +0x08
    PoolPrefix m_first_pool;              // +0x18
    PoolPrefix m_second_pool;             // +0x48
    EmCriticalSection m_first_lock;       // +0x78
    EmCriticalSection m_second_lock;      // +0xa0
    int m_initialized;                   // +0xc8
    // +0xd0: callback vptr, engine back-pointer and flags; unrecovered type.
    CallbackPrefix m_callback_prefix;
    EmCriticalSection m_effect_lock;      // +0xe8
    std::string m_name;                   // +0x110
};
static_assert(sizeof(ColorFadeEngine) == 0x130, "color fade engine allocation");

unsigned int ColorFadeEngine::GetStorageSize(const ColorFadeCounts* counts) const {
    return counts->first * 56u + counts->second * 120u;
}
int ColorFadeEngine::IsInitialized() const { return m_initialized; }
void ColorFadeEngine::GetUsedCounts(ColorFadeCounts* counts) const {
    counts->first = m_first_pool.used;
    counts->second = m_second_pool.used;
}
void ColorFadeEngine::GetPeakCounts(ColorFadeCounts* counts) const {
    counts->first = m_first_pool.peak;
    counts->second = m_second_pool.peak;
}
void ColorFadeEngine::GetCapacities(ColorFadeCounts* counts) const {
    counts->first = m_first_pool.capacity;
    counts->second = m_second_pool.capacity;
}
void ColorFadeEngine::SetName(const char* name) { m_name = name; }
const char* ColorFadeEngine::GetName() const { return m_name.c_str(); }

IEmColorFadeEngine* IEmColorFadeEngine::Instantiate(const char* name, int line,
                                                 const char* file, void*) {
    return new (name, line, file) ColorFadeEngine();
}
}  // namespace Eva
}  // namespace XG
