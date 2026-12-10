#include "XG/Heap.h"
#include "Eva/IEmParticleEngineHolder.h"
#include "Eva/EmHandlePool.h"
#include <list>

namespace XG {
namespace Eva {
IEmParticleEngineHolder::IEmParticleEngineHolder() {}
IEmParticleEngineHolder::IEmParticleEngineHolder(const IEmParticleEngineHolder&) {}
IEmParticleEngineHolder::~IEmParticleEngineHolder() {}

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

IEmParticleEngineHolder* IEmParticleEngineHolder::GetInstance() {
    static ParticleEngineHolder instance;
    return &instance;
}

IEmParticleEngineHolder* IEmParticleEngineHolder::Instantiate(const char*, int, const char*) {
    return GetInstance();
}
}  // namespace Eva
}  // namespace XG
