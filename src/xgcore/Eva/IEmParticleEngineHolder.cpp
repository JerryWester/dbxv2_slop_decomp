#include "XG/Heap.h"
#include "Eva/IEmParticleEngineHolder.h"
#include "Eva/EmHandlePool.h"
#include <list>
#include <string>

namespace XG {
namespace Eva {
class IEmParticleEngine;
}
}

extern template void std::list<XG::Eva::IEmParticleEngine*>::clear() noexcept;
extern template std::list<XG::Eva::IEmParticleEngine*>::~list() noexcept;  // on its own at 0x1800113a0, called at exit in 0x180109090

namespace XG {
namespace Eva {

class IEmParticleEngine {
public:
    virtual void Uninstantiate() = 0;  // [0] +0x00
    virtual void vf01() = 0; virtual void vf02() = 0; virtual void vf03() = 0;
    virtual void vf04() = 0; virtual void vf05() = 0; virtual void vf06() = 0;
    virtual void vf07() = 0; virtual void vf08() = 0; virtual void vf09() = 0;
    virtual void vf10() = 0; virtual void vf11() = 0; virtual void vf12() = 0;
    virtual void vf13() = 0; virtual void vf14() = 0; virtual void vf15() = 0;
    virtual void vf16() = 0; virtual void vf17() = 0; virtual void vf18() = 0;
    virtual void vf19() = 0; virtual void vf20() = 0; virtual void vf21() = 0;
    virtual void vf22() = 0; virtual void vf23() = 0; virtual void vf24() = 0;
    virtual void vf25() = 0; virtual void vf26() = 0; virtual void vf27() = 0;
    virtual void vf28() = 0; virtual void vf29() = 0;
    virtual const char* GetName() = 0;  // [30] +0xf0
};

// Constructor (0x180010d20) and destructor (0x180010d10) are expanded in the
// concrete holder, while its ClearEngines (0x180012750) is called.
inline IEmParticleEngineHolder::IEmParticleEngineHolder() {}
IEmParticleEngineHolder::IEmParticleEngineHolder(const IEmParticleEngineHolder&) {}
inline IEmParticleEngineHolder::~IEmParticleEngineHolder() {}

// GUESS: private implementation/method names. Layout and all eight slot ABIs
// follow the singleton construction and six service methods reviewed in #395.
class ParticleEngineHolder : public IEmParticleEngineHolder {
public:
    ParticleEngineHolder() : m_count(0), m_lock(0) {}
    ~ParticleEngineHolder() override { ClearEngines(); }
    IEmParticleEngine* CreateEngine(const char* name, void* input1, void* input2) override;
    void RemoveEngine(IEmParticleEngine* engine) override;
    void ClearEngines() override;
    unsigned int GetEngineCount() override { return m_count; }
    IEmParticleEngine* GetEngine(unsigned int index) override {
        unsigned int position = 0;
        for (auto it = m_engines.begin(); it != m_engines.end(); ++it, ++position) {
            if (position == index) return *it;
        }
        return nullptr;
    }
    IEmParticleEngine* FindEngine(const char* name) override;
private:
    unsigned int m_count;                       // +0x08
    std::list<IEmParticleEngine*> m_engines;     // +0x10
    EmCriticalSection m_lock;                   // +0x20
};
static_assert(sizeof(ParticleEngineHolder) == 0x48, "holder prefix extent");

void ParticleEngineHolder::RemoveEngine(IEmParticleEngine* engine) {
    EmScopedLock lock(m_lock);
    if (!engine) return;
    for (auto it = m_engines.begin(); it != m_engines.end(); ++it) {
        IEmParticleEngine* cur = *it;
        if (cur == engine) {
            if (cur) cur->Uninstantiate();
            m_engines.erase(it);
            --m_count;
            break;
        }
    }
}

void ParticleEngineHolder::ClearEngines() {
    EmScopedLock lock(m_lock);
    for (auto it = m_engines.begin(); it != m_engines.end(); ++it) {
        if (*it) (*it)->Uninstantiate();
    }
    m_engines.clear();
    m_count = 0;
}

IEmParticleEngine* ParticleEngineHolder::FindEngine(const char* name) {
    if (!name) return nullptr;
    std::string key(name);
    for (auto it = m_engines.begin(); it != m_engines.end(); ++it) {
        if (key == (*it)->GetName()) return *it;
    }
    return nullptr;
}

IEmParticleEngineHolder* IEmParticleEngineHolder::GetInstance() {
    static ParticleEngineHolder instance;
    return &instance;
}

IEmParticleEngineHolder* IEmParticleEngineHolder::Instantiate(const char*, int, const char*) {
    return GetInstance();
}
}  // namespace Eva
}  // namespace XG
