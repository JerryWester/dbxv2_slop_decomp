#pragma once
// The engine behind IEmParticleEngine. GUESS: every name in this file; layouts
// and behavior are from the engine's own functions.
#include <map>
#include <string>
#include <vector>
#include "Eva/EmHandlePool.h"
#include "Eva/EmMath.h"
#include "Eva/EmRandom.h"
#include "Eva/EmTraceEngine.h"
#include "Eva/IEmParticleEngine.h"
#include "XG/FixedSizeAllocator.h"

namespace XG {
namespace Eva {

// Link of an object that can be in one list at a time.
class EmListNode {
public:
    EmListNode() : m_next(nullptr), m_previous(nullptr) {}
    virtual ~EmListNode() {}

    void LinkToSelf() {
        m_next = this;
        m_previous = this;
    }
    // Links a node in front of this one.
    void InsertPrevious(EmListNode* node) {
        node->m_next = this;
        node->m_previous = m_previous;
        m_previous->m_next = node;
        m_previous = node;
    }
    void Unlink() {
        m_previous->m_next = m_next;
        m_next->m_previous = m_previous;
        m_previous = nullptr;
        m_next = nullptr;
    }

    EmListNode* m_next;      // 0x08
    EmListNode* m_previous;  // 0x10
};

// Circular list of objects that derive from EmListNode; it does not own them.
template <class T>
class EmList {
public:
    EmList() : m_count(0) {
        m_head.LinkToSelf();
    }
    virtual ~EmList() {}

    T* Begin() const { return static_cast<T*>(m_head.m_next); }
    T* End() { return static_cast<T*>(&m_head); }
    static T* Next(T* item) { return static_cast<T*>(item->m_next); }
    // The same with a test of the link, as the loops that change the list have it.
    static T* NextOrNull(T* item) {
        EmListNode* next = item->m_next;
        if (next) return static_cast<T*>(next);
        return nullptr;
    }

    void PushBack(T* item) {
        T* end = End();
        end->InsertPrevious(item);
        ++m_count;
    }
    void Remove(T* item) {
        item->Unlink();
        --m_count;
    }
    void Clear() {
        m_head.LinkToSelf();
        m_count = 0;
    }
    // Exchanges the places of two items; b is behind a.
    static void Swap(EmListNode* a, EmListNode* b) {
        EmListNode* after_b = b->m_next;
        b->Unlink();
        EmListNode* after_a = a->m_next;
        a->Unlink();
        after_a->InsertPrevious(b);
        after_b->InsertPrevious(a);
    }

    EmListNode m_head;  // 0x08
    int m_count;        // 0x20
};

// One textured layer of an EMP_NODE.
struct EMP_TEXTURE;

// Node of a particle file; offsets are from the node itself.
struct EMP_NODE {
    enum { FLAG_NO_TEXTURE = 0x200 };

    const EMP_NODE* GetNext() const {
        if (!next) return nullptr;
        return reinterpret_cast<const EMP_NODE*>(reinterpret_cast<const char*>(this) + next);
    }
    const EMP_NODE* GetChild(short index) const {
        const EMP_NODE* node = nullptr;
        if (child && index < child_count) {
            node = reinterpret_cast<const EMP_NODE*>(reinterpret_cast<const char*>(this) + child);
        }
        return node;
    }
    const EMP_TEXTURE* GetTexture(int index) const {
        if (!textures || index >= texture_count) return nullptr;
        unsigned int offset = reinterpret_cast<const unsigned int*>(reinterpret_cast<const char*>(this) +
                                                                    textures)[index];
        return offset ? reinterpret_cast<const EMP_TEXTURE*>(reinterpret_cast<const char*>(this) + offset) : nullptr;
    }

    unsigned char unk00[0x24];
    unsigned short flags;      // 0x24
    unsigned char unk26[0x6c];
    short child_count;         // 0x92
    unsigned char unk94[4];
    unsigned int next;         // 0x98
    unsigned int child;        // 0x9c
    unsigned char unka0[0x10];
    short material;            // 0xb0
    short texture_count;       // 0xb2
    unsigned int textures;     // 0xb4 table of offsets
};

struct EMP_HEADER {
    enum { FLAG_NO_INSTANCES = 1 };

    const EMP_NODE* GetRoot() const {
        return root ? reinterpret_cast<const EMP_NODE*>(reinterpret_cast<const char*>(this) + root) : nullptr;
    }

    unsigned char unk00[0x0a];
    unsigned char flags;       // 0x0a
    unsigned char unk0b[5];
    unsigned int root;         // 0x10
};

// Walks the children of a node.
class EmParticleNodeIterator {
public:
    explicit EmParticleNodeIterator(const EMP_NODE* node) : m_start(node), m_current(node) {}
    virtual ~EmParticleNodeIterator() {}
    virtual const EMP_NODE* Next();

protected:
    const EMP_NODE* m_start;    // 0x08
    const EMP_NODE* m_current;  // 0x10
};

// Walks a node and the ones after it.
class EmParticleSiblingIterator : public EmParticleNodeIterator {
public:
    explicit EmParticleSiblingIterator(const EMP_NODE* node) : EmParticleNodeIterator(node) {}
    const EMP_NODE* Next() override;
};

// Samplers of one textured layer.
class EmParticleSamplers {
public:
    virtual ~EmParticleSamplers();
    void Create(const EMP_TEXTURE* texture, int index, const EmMaterialContainer* materials,
                const short* material);  // sub_18005de10
};

struct EmParticleSamplersArray {
    EmParticleSamplersArray() : m_items(nullptr), m_count(0) {}
    ~EmParticleSamplersArray() { Release(); }
    int Create(const unsigned int& count);  // sub_18005dfd0
    void Release() {
        if (m_items) {
            delete[] m_items;
            m_items = nullptr;
        }
        m_count = 0;
    }

    EmParticleSamplers** m_items;  // 0x00
    unsigned int m_count;          // 0x08
};

// What drawing a particle works with.
struct EmParticleDrawContext {
    EmParticleDrawContext(EmDrawContext* context_, ParticleStats* stats_)
        : context(context_), view(EmMathConst::mIdentity), stats(stats_), samplers(nullptr) {}

    EmDrawContext* context;            // 0x00
    EmMatrix view;                     // 0x10 view to world
    ParticleStats* stats;              // 0x50
    EmParticleSamplersArray* samplers; // 0x58
};

// Elements that are drawn together.
class EmParticleBatch : public EmListNode {
public:
    // Draws with the material *material names, or replaces it. sub_180058430
    void Draw(EmParticleDrawContext* context, short* material);

    void* m_node;            // 0x18
    int m_element_count;     // 0x20
};

class EmParticleEmitter : public EmListNode {
public:
    virtual void vf01() = 0;
    virtual void vf02() = 0;
    virtual void vf03() = 0;
    virtual void Stop() = 0;  // [4]
    virtual void vf05() = 0;
    virtual void vf06() = 0;
    virtual void DebugDraw(EmParticleDrawContext* context, const ParticleDebugConfig* config) = 0;  // [7]
};

class EmParticlePools;

class EmParticle : public ParticleObject, public EmListNode {
public:
    void Release();  // sub_18003d900
    // Adds the batches of one emitter to a draw list. sub_18003e250
    void CollectBatch(EmList<EmParticleBatch>* list, EmParticleBatch* batch);

    int m_flags;                        // 0x20
    const EMP_HEADER* m_data;           // 0x28
    EmParticlePools* m_pools;           // 0x30
    int m_scale;                        // 0x38
    EmMatrix m_matrix;                  // 0x40
    unsigned char m_unk80[0x0c];
    unsigned int m_instance_count;      // 0x8c instances made from this one
    unsigned int m_instance;            // 0x90 set for an instance
    EmParticle* m_source;               // 0x98 what an instance was made from
    float m_depth;                      // 0xa0
    EmRandom m_random;                  // 0xa8
    const EmRandom* m_random_source;    // 0xb8
    EmList<EmParticleEmitter> m_emitters;  // 0xc0
    EmList<EmParticleBatch> m_batches;     // 0xe8
};

// Fixed-capacity pool with a stack of the free items. The items are destroyed
// but their memory stays.
template <class T>
class EmParticlePool {
public:
    void Release();  // sub_1800132e0

    __forceinline void Delete(T* item) {
        item->~T();
        --m_used;
        m_free[m_used] = item;
    }

    void* m_memory;           // 0x00
    T* m_items;               // 0x08
    T** m_free;               // 0x10
    unsigned int m_capacity;  // 0x18
    unsigned int m_used;      // 0x1c
    unsigned int m_peak;      // 0x20
    void* m_unk28;            // 0x28 not used by any reviewed code
};

class EmParticlePools {
public:
    EmParticlePools();   // sub_1800465e0
    ~EmParticlePools();  // sub_180046730

    void Initialize(const ParticleCounts* counts, void* memory);  // sub_1800467e0
    void Reset();                                                 // sub_180046940
    EmParticle* CreateParticle(const EMP_HEADER* data, unsigned int seed, float scale, unsigned int first_samplers,
                               EmMaterialContainer* materials);         // sub_180046b10
    EmParticle* CreateInstance(EmParticle* source, float scale);        // sub_180046c00
    EmParticleSamplers* CreateSamplers();                               // sub_1800473e0

    __forceinline void Release() {
        m_particles.Release();
        m_emitters.Release();
        m_nodes.Release();
        m_elements.Release();
        m_samplers.Release();
        m_pool4.Release();
        m_pool5.Release();
        m_batches.Release();
        m_draw_batches.Release();
    }
    __forceinline void DeleteParticle(EmParticle* particle) {
        EmScopedLock lock(m_particle_cs);
        particle->Release();
        m_particles.Delete(particle);
    }
    __forceinline void DeleteSamplers(EmParticleSamplers* samplers) {
        EmScopedLock lock(m_samplers_cs);
        m_samplers.Delete(samplers);
    }
    __forceinline void ResetDrawBatches() {
        m_cs.Enter();
        m_draw_batches.m_used = 0;
        m_cs.Leave();
    }

    EmParticlePool<EmParticle> m_particles;            // 0x000
    EmParticlePool<EmListNode> m_emitters;             // 0x030
    EmParticlePool<EmListNode> m_nodes;                // 0x060
    EmParticlePool<EmListNode> m_pool4;                // 0x090
    EmParticlePool<EmListNode> m_elements;             // 0x0c0
    EmParticlePool<EmParticleSamplers> m_samplers;     // 0x0f0
    EmParticlePool<EmListNode> m_pool5;                // 0x120
    EmParticlePool<EmParticleBatch> m_draw_batches;    // 0x150
    EmParticlePool<EmParticleBatch> m_batches;         // 0x180
    EmCriticalSection m_particle_cs;                   // 0x1b0
    EmCriticalSection m_cs;                            // 0x1d8
    EmCriticalSection m_samplers_cs;                   // 0x200
};
static_assert(sizeof(EmParticlePools) == 0x228, "EmParticlePools size");

// Particle data registered for use with a material container.
struct EmParticleResource {
    EmMaterialContainer* materials;  // 0x00
    short type;                      // 0x08
    short first_samplers;            // 0x0a
};

struct EmParticleResourceKey {
    EmParticleResourceKey(const EMP_HEADER* data_, EmMaterialContainer* materials_)
        : data(data_), materials(materials_) {}

    bool operator<(const EmParticleResourceKey& other) const {
        if (data < other.data) return true;
        if (data > other.data) return false;
        if (materials < other.materials) return true;
        return false;
    }

    const EMP_HEADER* data;          // 0x00
    EmMaterialContainer* materials;  // 0x08
};

typedef std::map<EmParticleResourceKey, EmParticleResource, std::less<EmParticleResourceKey>,
                 FixedSizeNodeAllocator<std::pair<const EmParticleResourceKey, EmParticleResource> > >
    EmParticleResourceMap;

// The first particle made from some data, which later ones copy.
struct EmParticleSource {
    const EMP_HEADER* data;
    EmParticle* particle;
};

class EmParticleEngine : public IEmParticleEngine {
public:
    EmParticleEngine();
    ~EmParticleEngine() override;

    int Initialize(const ParticleCounts* counts, void* memory) override;
    void Finalize() override;
    void Clear() override;
    void ClearSources() override;
    ParticleObject* CreateParticle(const void* data, EmMaterialContainer* materials, void* flags_value,
                                   float scale) override;
    void RemoveParticle(ParticleObject* particle) override;
    void RemoveParticles(unsigned int flags, int match) override;
    void StopParticle(ParticleObject* particle) override;
    void StopParticles(unsigned int flags, int match) override;
    void UpdateParticle(ParticleObject* particle) override;
    void UpdateParticles(unsigned int flags, int match) override;
    void DrawParticle(ParticleObject* particle, EmDrawContext* ctx) override;
    void DrawAll(EmDrawContext* ctx, int flags, int match) override;
    unsigned int GetMemorySize(const ParticleCounts* counts) const override;
    void SetMode(int mode) override;
    void SetFrameRate(float fps) override;
    void SetRandomSeed(unsigned int seed) override;
    unsigned int GetRandomSeed() const override;
    int IsInitialized() const override;
    void RegisterResource(int type, EmMaterialContainer* materials, const void* data) override;
    void UnregisterResources() override;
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
    struct RemoveOperation;
    struct StopOperation;
    struct UpdateOperation;
    struct CollectOperation;

    // Calls operation for the particles whose flags match. The two halves of
    // the flags are compared apart and an empty half stands for all bits.
    template <class Operation>
    void forEach(Operation operation, unsigned int flags, int match);
    void sortParticles(const EmMatrix* view);
    void createSamplers(unsigned int* index, EmMaterialContainer* materials, EmParticleNodeIterator* nodes);
    void clearResources();
    static void endMaterial(EmDrawContext* context, short material);

    EmList<EmParticle> m_particles;            // 0x008
    EmList<EmParticle> m_instances;            // 0x030
    EmList<EmParticleBatch> m_draw_list;       // 0x058
    EmParticlePools m_pools;                   // 0x080
    EmRandom m_random;                         // 0x2a8
    float m_frame_step;                        // 0x2b8
    int m_mode;                                // 0x2bc nonzero: copy particles made from the same data
    int m_initialized;                         // 0x2c0
    std::vector<EmParticleSource> m_sources;   // 0x2c8
    EmCriticalSection m_cs;                    // 0x2e0
    EmParticleSamplersArray m_samplers;        // 0x308
    unsigned int m_samplers_used;              // 0x318
    EmParticleResourceMap* m_resources;        // 0x320
    FixedSizeAllocator* m_resource_allocator;  // 0x328
    std::string m_name;                        // 0x330
    ParticleDebugConfig m_debug_config;        // 0x350
    ParticleStats m_stats;                     // 0x388
    void* m_unk398;                            // 0x398
    void* m_unk3a0;                            // 0x3a0
};
static_assert(sizeof(EmParticleEngine) == 0x3a8, "EmParticleEngine size");

}  // namespace Eva
}  // namespace XG
