#include <string.h>
#include "XG/Heap.h"
#include "Eva/EmDrawContext.h"
#include "Eva/EmMaterialContainer.h"
#include "Eva/EmObject.h"
#include "Eva/EmParticleEngine.h"

namespace XG {
namespace Eva {

IEmParticleEngine::IEmParticleEngine() {}
IEmParticleEngine::~IEmParticleEngine() {}
void IEmParticleEngine::Uninstantiate() { delete this; }

IEmParticleEngine* IEmParticleEngine::Instantiate(const char* name, int line,
                                                  const char* file, void*) {
    return new (name, line, file) EmParticleEngine();
}

namespace {

inline EmVector transform(EmVector v, const EmMatrix& m) {
    EmVector r;
    r.v = _mm_add_ps(_mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(v.x), m.r[0]),
                                           _mm_mul_ps(_mm_set1_ps(v.y), m.r[1])),
                                _mm_mul_ps(_mm_set1_ps(v.z), m.r[2])),
                     m.r[3]);
    return r;
}

}  // namespace

const EMP_NODE* EmParticleNodeIterator::Next() {
    if (m_current == m_start && m_start) {
        m_current = m_start->GetFirstChild();
        return m_current;
    }
    if (m_current) m_current = m_current->GetNext();
    return m_current;
}

const EMP_NODE* EmParticleSiblingIterator::Next() {
    if (m_current == m_start && m_start) {
        m_start = nullptr;
        return m_current;
    }
    if (m_current) m_current = m_current->GetNext();
    return m_current;
}

EmParticleEngine::EmParticleEngine()
    : m_frame_step(1.0f / 60.0f), m_mode(0), m_initialized(0), m_cs(0), m_samplers_used(0), m_resources(nullptr),
      m_resource_allocator(nullptr), m_unk398(nullptr), m_unk3a0(nullptr) {
    m_debug_config.m_flags = 0x16;
    m_debug_config.m_data[0] = 0xffffffff;
    m_debug_config.m_data[1] = 0xffffffff;
    m_debug_config.m_data[2] = 0xffef908a;
    m_debug_config.m_data[3] = 0xff68c8f2;
    m_debug_config.m_data[4] = 0xffa53d92;
    m_debug_config.m_data[5] = 0xff8a3b2c;
    m_debug_config.m_data[6] = 0xfff5a101;
    m_debug_config.m_data[7] = 0xff3169b3;
    m_debug_config.m_data[8] = 0xff07af7b;
    m_debug_config.m_data[9] = 0xfffff100;
    m_debug_config.m_data[10] = 0xffec6110;
    m_debug_config.m_data[11] = 0xfff5a101;
    m_debug_config.m_data[12] = 0xff1080c8;
    m_stats.stat0 = 0;
    m_stats.stat1 = 0;
}

EmParticleEngine::~EmParticleEngine() {
    Finalize();
}

int EmParticleEngine::Initialize(const ParticleCounts* counts, void* memory) {
    if (!counts->pool0 || !counts->pool1 || !counts->pool2 || !counts->pool3) return 0;
    m_pools.Initialize(counts, memory);
    m_samplers.Create(counts->pool3);
    m_resource_allocator = XG_NEW_ALIGNED(16) FixedSizeAllocator(
        FixedSizeAllocatorDesc(0x40, static_cast<size_t>(counts->pool3) + 2, 4), FixedSizeAllocatorPoolBuf());
    m_resources = XG_NEW_ALIGNED(16) EmParticleResourceMap(
        EmParticleResourceMap::key_compare(), EmParticleResourceMap::allocator_type(m_resource_allocator));
    m_initialized = 1;
    return 1;
}

void EmParticleEngine::Finalize() {
    EmScopedLock lock(m_cs);
    UnregisterResources();
    if (m_resources) {
        delete m_resources;
        m_resources = nullptr;
    }
    if (m_resource_allocator) {
        delete m_resource_allocator;
        m_resource_allocator = nullptr;
    }
    m_samplers.Release();
    m_particles.Clear();
    m_instances.Clear();
    m_draw_list.Clear();
    m_sources.clear();
    m_pools.Release();
    m_initialized = 0;
}

void EmParticleEngine::Clear() {
    EmScopedLock lock(m_cs);
    m_particles.Clear();
    m_instances.Clear();
    m_draw_list.Clear();
    m_sources.clear();
    m_pools.Reset();
}

void EmParticleEngine::ClearSources() {
    m_cs.Enter();
    m_sources.clear();
    m_cs.Leave();
}

ParticleObject* EmParticleEngine::CreateParticle(const void* data, EmMaterialContainer* materials,
                                                 void* flags_value, float scale) {
    // The interface declares the flags as a pointer; only the low 32 bits are used.
    const unsigned int flags = static_cast<unsigned int>(reinterpret_cast<size_t>(flags_value));
    const EMP_HEADER* header = static_cast<const EMP_HEADER*>(data);
    if (!header) return nullptr;
    int mode = (header->flags & EMP_HEADER::FLAG_NO_INSTANCES) ? 0 : m_mode;
    if (mode) {
        EmScopedLock lock(m_cs);
        for (std::vector<EmParticleSource>::iterator it = m_sources.begin(); it != m_sources.end(); ++it) {
            if (it->data == header) {
                EmParticle* instance = m_pools.CreateInstance(it->particle, scale);
                if (!instance) return nullptr;
                instance->SetFlags(flags);
                m_instances.PushBack(instance);
                return instance;
            }
        }
    }

    unsigned int first_samplers = 0;
    EmMaterialContainer* resource_materials = nullptr;
    EmParticleResourceMap::iterator resource = m_resources->find(EmParticleResourceKey(header, materials));
    if (resource != m_resources->end()) {
        first_samplers = static_cast<unsigned short>(resource->second.first_samplers);
        resource_materials = resource->second.materials;
    }
    const EmRandom& random = m_random;
    EmParticle* particle = m_pools.CreateParticle(header, random.GetInt(), scale, first_samplers, resource_materials);
    if (!particle) return nullptr;
    particle->SetFlags(flags);
    EmScopedLock lock(m_cs);
    m_particles.PushBack(particle);
    if (mode) {
        EmParticleSource source = {header, particle};
        m_sources.push_back(source);
    }
    return particle;
}

void EmParticleEngine::RemoveParticle(ParticleObject* object) {
    if (!object) return;
    EmParticle* particle = static_cast<EmParticle*>(object);
    if (particle->m_instance > 0) {
        m_cs.Enter();
        m_instances.Remove(particle);
    } else {
        m_cs.Enter();
        if (particle->m_instance_count > 0) {
            for (EmParticle* it = m_instances.Begin(); it != m_instances.End(); it = m_instances.Next(it)) {
                if (particle == it->m_source) it->m_source = nullptr;
            }
        }
        if (m_mode) {
            for (std::vector<EmParticleSource>::iterator it = m_sources.begin(); it != m_sources.end(); ++it) {
                if (it->particle == particle) {
                    m_sources.erase(it);
                    break;
                }
            }
        }
        m_particles.Remove(particle);
    }
    m_cs.Leave();
    m_pools.DeleteParticle(particle);
}

template <class Operation>
void EmParticleEngine::forEach(Operation operation, unsigned int flags, int match) {
    const unsigned int high = flags & 0xffff0000;
    const unsigned int low = flags & 0xffff;
    const unsigned int high_mask = high ? high : 0xffff0000;
    const unsigned int low_mask = low ? low : 0xffff;
    switch (match) {
    case 1:
        for (EmParticle* it = m_particles.Begin(); it != m_particles.End();) {
            EmParticle* particle = it;
            it = m_particles.NextOrNull(it);
            unsigned int particle_high = particle->GetFlags() & 0xffff0000;
            unsigned int particle_low = particle->GetFlags() & 0xffff;
            if (((particle_high ? particle_high : 0xffff0000) & high_mask) &&
                ((particle_low ? particle_low : 0xffff) & low_mask) == low_mask) {
                operation(this, particle);
            }
        }
        break;
    case 0:
        for (EmParticle* it = m_particles.Begin(); it != m_particles.End();) {
            EmParticle* particle = it;
            it = m_particles.NextOrNull(it);
            unsigned int particle_high = particle->GetFlags() & 0xffff0000;
            unsigned int particle_low = particle->GetFlags() & 0xffff;
            if (((particle_high ? particle_high : 0xffff0000) & high_mask) &&
                ((particle_low ? particle_low : 0xffff) & low_mask)) {
                operation(this, particle);
            }
        }
        break;
    }
}

struct EmParticleEngine::RemoveOperation {
    void operator()(IEmParticleEngine* engine, EmParticle* particle) const { engine->RemoveParticle(particle); }
};

struct EmParticleEngine::StopOperation {
    void operator()(IEmParticleEngine* engine, EmParticle* particle) const { engine->StopParticle(particle); }
};

struct EmParticleEngine::UpdateOperation {
    void operator()(IEmParticleEngine* engine, EmParticle* particle) const { engine->UpdateParticle(particle); }
};

// Puts the batches of a particle in the draw list.
struct EmParticleEngine::CollectOperation {
    void operator()(EmParticleEngine* engine, EmParticle* particle) const {
        for (EmParticleBatch* it = particle->m_batches.Begin(); it != particle->m_batches.End();
             it = particle->m_batches.Next(it)) {
            if (it->m_element_count) particle->CollectBatch(&engine->m_draw_list, it);
        }
    }
};

void EmParticleEngine::RemoveParticles(unsigned int flags, int match) {
    forEach(RemoveOperation(), flags, match);
}

void EmParticleEngine::StopParticle(ParticleObject* object) {
    if (!object) return;
    EmParticle* particle = static_cast<EmParticle*>(object);
    for (EmParticleEmitter* it = particle->m_emitters.Begin(); it != particle->m_emitters.End();
         it = particle->m_emitters.Next(it)) {
        it->Stop();
    }
}

void EmParticleEngine::StopParticles(unsigned int flags, int match) {
    forEach(StopOperation(), flags, match);
}

void EmParticleEngine::UpdateParticle(ParticleObject* particle) {
    if (particle != nullptr) {
        static_cast<EmParticle*>(particle)->Update(m_frame_step);
    }
}

void EmParticleEngine::UpdateParticles(unsigned int flags, int match) {
    forEach(UpdateOperation(), flags, match);
}

inline void EmParticleEngine::endMaterial(EmDrawContext* context, short index) {
    EmMaterialContainer* materials = context->m_state.m_material_container;
    if (materials && index >= 0) {
        EmMaterial* material = materials->m_impl->GetMaterial(index);
        if (material) material->EndContext(context);
    }
}

void EmParticleEngine::DrawParticle(ParticleObject* object, EmDrawContext* ctx) {
    if (!object) return;
    EmParticle* particle = static_cast<EmParticle*>(object);
    if (!ctx) return;
    EmParticleDrawContext context(ctx, &m_stats);
    ctx->m_shader_context.GetWV(context.view);
    EmMatrixInverse(&context.view, &context.view);
    context.samplers = &m_samplers;
    if (particle->m_batches.m_count == 0) return;
    short material = -1;
    for (EmParticleBatch* it = particle->m_batches.Begin(); it != particle->m_batches.End();
         it = particle->m_batches.Next(it)) {
        if (it->m_element_count) it->Draw(&context, &material);
    }
    endMaterial(context.context, material);
}

// Draws the matching particles from back to front.
void EmParticleEngine::DrawAll(EmDrawContext* ctx, int flags, int match) {
    if (!ctx) return;
    m_pools.ResetDrawBatches();
    m_draw_list.Clear();
    ResetStats();
    EmParticleDrawContext context(ctx, &m_stats);
    EmMatrix view;
    ctx->m_shader_context.GetWV(view);
    EmMatrixInverse(&context.view, &view);
    context.samplers = &m_samplers;
    sortParticles(&view);
    forEach(CollectOperation(), flags, match);
    if (m_draw_list.m_count == 0) return;
    short material = -1;
    for (EmParticleBatch* it = m_draw_list.Begin(); it != m_draw_list.End(); it = m_draw_list.Next(it)) {
        it->Draw(&context, &material);
    }
    endMaterial(context.context, material);
}

// Bytes Initialize takes from its memory argument; every pool also keeps a
// pointer for each item. The items of pool5 are not counted.
unsigned int EmParticleEngine::GetMemorySize(const ParticleCounts* counts) const {
    const unsigned int kPointer = sizeof(void*);
    return counts->pool0 * (0x110 + kPointer) + counts->pool1 * (0x90 + kPointer) +
           counts->pool2 * (0x1e0 + kPointer) + counts->pool3 * (0x38 + kPointer) +
           counts->pool3 * (0x60 + kPointer) + counts->pool4 * (0x80 + kPointer) +
           counts->pool1 * 2 * (0x50 + kPointer) * 2;
}

void EmParticleEngine::sortParticles(const EmMatrix* view) {
    for (EmParticle* it = m_particles.Begin(); it != m_particles.End(); it = m_particles.Next(it)) {
        it->m_depth = transform(it->m_matrix.Row(3), *view).z;
    }
    for (EmParticle* a = m_particles.Begin(); a != m_particles.End(); a = m_particles.NextOrNull(a)) {
        for (EmParticle* b = m_particles.NextOrNull(a); b != m_particles.End(); b = m_particles.NextOrNull(b)) {
            if (a->m_depth < b->m_depth) {
                m_particles.Swap(a, b);
                EmParticle* front = a;
                a = b;
                b = front;
            }
        }
    }
}

void EmParticleEngine::RegisterResource(int type, EmMaterialContainer* materials, const void* data) {
    const EMP_HEADER* header = static_cast<const EMP_HEADER*>(data);
    if (!m_resources || !header || type == 0) return;
    if (type == 1 && !materials) return;
    EmParticleResourceKey key(header, materials);
    if (m_resources->find(key) != m_resources->end()) return;
    EmParticleResource resource;
    resource.first_samplers = -1;
    resource.materials = type == 2 ? nullptr : materials;
    resource.type = static_cast<short>(type);
    if (resource.type == 1) {
        unsigned int index = m_samplers_used;
        resource.first_samplers = static_cast<short>(index);
        EmParticleSiblingIterator nodes(header->GetRoot());
        createSamplers(&index, resource.materials, &nodes);
        m_samplers_used = index;
    }
    m_resources->insert(std::make_pair(EmParticleResourceKey(header, resource.materials), resource));
}

void EmParticleEngine::createSamplers(unsigned int* index, EmMaterialContainer* materials,
                                      EmParticleNodeIterator* nodes) {
    if (!materials) return;
    for (const EMP_NODE* node = nodes->Next(); node; node = nodes->Next()) {
        if (node->flags & EMP_NODE::FLAG_TEXTURE) {
            const short count = node->texture_count;
            for (short i = 0; i < count; ++i) {
                const int layer = i;
                const EMP_TEXTURE* texture = node->GetTexture(layer);
                if (!texture) continue;
                EmParticleSamplers* samplers = m_pools.CreateSamplers();
                const short material = node->material;
                if (material < 0 || material >= static_cast<int>(materials->m_impl->m_materials.m_count)) continue;
                samplers->Create(texture, layer, materials, &node->material);
                m_samplers.m_items[*index] = samplers;
                ++*index;
            }
        }
        EmParticleNodeIterator children(node);
        createSamplers(index, materials, &children);
    }
}

void EmParticleEngine::clearResources() {
    if (!m_resources) return;
    const unsigned int count = m_samplers.m_count;
    for (unsigned int i = 0; i < count; ++i) {
        EmParticleSamplers* samplers = m_samplers.m_items[i];
        if (samplers) m_pools.DeleteSamplers(samplers);
        m_samplers.m_items[i] = nullptr;
    }
    m_resources->clear();
}

void EmParticleEngine::UnregisterResources() {
    clearResources();
}

void EmParticleEngine::DebugDrawParticle(ParticleObject* object, EmDrawContext* ctx) {
    if (!object) return;
    EmParticle* particle = static_cast<EmParticle*>(object);
    if (!ctx) return;
    EmParticleDrawContext context(ctx, &m_stats);
    ctx->m_shader_context.GetWV(context.view);
    EmMatrixInverse(&context.view, &context.view);
    context.samplers = &m_samplers;
    if (!(m_debug_config.m_flags & 1)) return;
    if (particle->m_emitters.m_count == 0) return;
    for (EmParticleEmitter* it = particle->m_emitters.Begin(); it != particle->m_emitters.End();
         it = particle->m_emitters.Next(it)) {
        it->DebugDraw(&context, &m_debug_config);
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
    counts->pool0 = m_pools.m_particles.m_used;
    counts->pool1 = m_pools.m_emitters.m_used;
    counts->pool2 = m_pools.m_nodes.m_used;
    counts->pool3 = m_pools.m_elements.m_used;
    counts->pool4 = m_pools.m_pool4.m_used;
    counts->pool5 = m_pools.m_pool5.m_used;
}

void EmParticleEngine::GetPeakCounts(ParticleCounts* counts) const {
    counts->pool0 = m_pools.m_particles.m_peak;
    counts->pool1 = m_pools.m_emitters.m_peak;
    counts->pool2 = m_pools.m_nodes.m_peak;
    counts->pool3 = m_pools.m_elements.m_peak;
    counts->pool4 = m_pools.m_pool4.m_peak;
    counts->pool5 = m_pools.m_pool5.m_peak;
}

void EmParticleEngine::GetCapacities(ParticleCounts* counts) const {
    counts->pool0 = m_pools.m_particles.m_capacity;
    counts->pool1 = m_pools.m_emitters.m_capacity;
    counts->pool2 = m_pools.m_nodes.m_capacity;
    counts->pool3 = m_pools.m_elements.m_capacity;
    counts->pool4 = m_pools.m_pool4.m_capacity;
    counts->pool5 = m_pools.m_pool5.m_capacity;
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
