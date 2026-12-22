#include <string.h>
#include <new>
#include "XG/Heap.h"
#include "Eva/EmMaterialContainer.h"
#include "Eva/EmParticleEngine.h"

// Object pools of the particle engine. GUESS: every name in this file.
namespace XG {
namespace Eva {

EmParticleNode::EmParticleNode()
    : m_unk18(nullptr), m_unk20(nullptr), m_unk28(nullptr), m_unk30(nullptr), m_unk38(0), m_unk3a(1) {
    m_unk40.Set(0.0f, 0.0f, 0.0f, 0.0f);
    m_unk50.Set(0.0f, 0.0f, 0.0f, 1.0f);
    m_matrix = EmMathConst::mIdentity;
}

EmParticleNode1::EmParticleNode1()
    : m_unk120(EmMathConst::vW), m_unk130(EmMathConst::vZero), m_unk140(0.0f, 0.0f, 0.0f),
      m_unk150(EmMathConst::vZero), m_unk170() {}

EmParticleNode2::EmParticleNode2()
    : m_unk120(EmMathConst::vW), m_unk130(EmMathConst::vZero), m_unk140(EmMathConst::vZero),
      m_unk150(1.0f, 1.0f, 1.0f, 1.0f), m_unk160(1.0f, 1.0f, 1.0f, 1.0f), m_unk170() {}

// EmParticle is the user of this one.
template EmParticleBatch* EmParticlePool<EmParticleBatch>::Create<EmParticleBatch>();

EmParticlePools::EmParticlePools() : m_particle_cs(0), m_cs(0), m_samplers_cs(0) {}

EmParticlePools::~EmParticlePools() {}

void EmParticlePools::Initialize(const ParticleCounts* counts, void* memory) {
    const unsigned int batch_count = counts->pool1 * 2;
    char* particles = nullptr;
    char* emitters = nullptr;
    char* nodes = nullptr;
    char* textures = nullptr;
    char* samplers = nullptr;
    char* animations = nullptr;
    char* instances = nullptr;
    char* draw_batches = nullptr;
    char* batches = nullptr;
    if (memory) {
        particles = static_cast<char*>(memory);
        emitters = particles + m_particles.GetMemorySize(counts->pool0);
        nodes = emitters + m_emitters.GetMemorySize(counts->pool1);
        textures = nodes + m_nodes.GetMemorySize(counts->pool2);
        samplers = nodes + m_elements.GetMemorySize(counts->pool3);
        animations = textures + m_samplers.GetMemorySize(counts->pool3);
        instances = animations + m_pool4.GetMemorySize(counts->pool4);
        draw_batches = instances + m_pool5.GetMemorySize(counts->pool5);
        batches = draw_batches + m_draw_batches.GetMemorySize(batch_count);
    }
    m_particles.Initialize(counts->pool0, particles);
    m_emitters.Initialize(counts->pool1, emitters);
    m_nodes.Initialize(counts->pool2, nodes);
    m_elements.Initialize(counts->pool3, textures);
    m_samplers.Initialize(counts->pool3, samplers);
    m_pool4.Initialize(counts->pool4, animations);
    m_pool5.Initialize(counts->pool5, instances);
    m_draw_batches.Initialize(batch_count, draw_batches);
    m_batches.Initialize(batch_count, batches);
}

void EmParticlePools::Reset() {
    m_particles.clear();
    m_emitters.Clear();
    m_nodes.clear();
    m_elements.Clear();
    m_samplers.clear();
    m_pool4.clear();
    m_pool5.Clear();
    m_draw_batches.Clear();
    m_batches.Clear();
}

EmParticle* EmParticlePools::CreateParticle(const EMP_HEADER* data, unsigned int seed, float scale,
                                            unsigned int first_samplers, EmMaterialContainer* materials) {
    EmParticle* particle;
    {
        EmScopedLock lock(m_particle_cs);
        particle = m_particles.create<EmParticle>();
    }
    if (particle && !particle->Initialize(data, this, seed, scale, first_samplers, materials)) {
        Delete(particle);
        return nullptr;
    }
    return particle;
}

EmParticle* EmParticlePools::CreateInstance(EmParticle* source, float scale) {
    const unsigned int available = m_pool5.m_capacity - m_pool5.m_used;
    unsigned int needed = 0;
    for (EmParticleEmitter* it = source->m_emitters.Begin(); it != source->m_emitters.End();
         it = source->m_emitters.Next(it)) {
        needed += it->CountNodes();
    }
    if (needed >= available) return nullptr;
    EmParticle* particle;
    {
        EmScopedLock lock(m_particle_cs);
        particle = m_particles.create<EmParticle>();
    }
    if (particle && !particle->InitializeInstance(source, this, scale)) {
        Delete(particle);
        return nullptr;
    }
    return particle;
}

EmParticleEmitter* EmParticlePools::CreateEmitter(EmParticleCreateContext* context, unsigned int* samplers_index) {
    if (!context->node) return nullptr;
    m_cs.Enter();
    EmParticleEmitter* emitter;
    switch (context->node->flags) {
    case 0x000: emitter = m_emitters.Create<EmParticleEmitterOf<0x000> >(); break;
    case 0x100: emitter = m_emitters.Create<EmParticleEmitterOf<0x100> >(); break;
    case 0x101: emitter = m_emitters.Create<EmParticleEmitterOf<0x101> >(); break;
    case 0x102: emitter = m_emitters.Create<EmParticleEmitterOf<0x102> >(); break;
    case 0x103: emitter = m_emitters.Create<EmParticleEmitterOf<0x103> >(); break;
    case 0x104: emitter = m_emitters.Create<EmParticleEmitterOf<0x104> >(); break;
    case 0x200: emitter = m_emitters.Create<EmParticleEmitterOf<0x200> >(); break;
    case 0x201: emitter = m_emitters.Create<EmParticleEmitterOf<0x201> >(); break;
    case 0x202: emitter = m_emitters.Create<EmParticleEmitterOf<0x202> >(); break;
    case 0x203: emitter = m_emitters.Create<EmParticleEmitterOf<0x203> >(); break;
    case 0x204: emitter = m_emitters.Create<EmParticleEmitterOf<0x204> >(); break;
    case 0x205: emitter = m_emitters.Create<EmParticleEmitterOf<0x205> >(); break;
    default: emitter = m_emitters.Create<EmParticleEmitter>(); break;
    }
    m_cs.Leave();
    if (emitter && !emitter->Initialize(context, samplers_index)) {
        EmScopedLock lock(m_cs);
        emitter->Finalize();
        m_emitters.Delete(emitter);
        return nullptr;
    }
    return emitter;
}

EmParticleNode* EmParticlePools::CreateNode(EmParticleCreateContext* context, EmParticleNode* source) {
    if (!context->node) return nullptr;
    EmParticleNode* node;
    {
        EmScopedLock lock(m_samplers_cs);
        switch (context->node->flags) {
        case 0x000: node = m_nodes.Create<EmParticleNode000>(); break;
        case 0x100: node = m_nodes.Create<EmParticleNode100>(); break;
        case 0x101: node = m_nodes.Create<EmParticleNode101>(); break;
        case 0x102: node = m_nodes.Create<EmParticleNode102>(); break;
        case 0x103: node = m_nodes.Create<EmParticleNode103>(); break;
        case 0x104: node = m_nodes.Create<EmParticleNode104>(); break;
        case 0x200: node = m_nodes.Create<EmParticleNode200>(); break;
        case 0x201: node = m_nodes.Create<EmParticleNode201>(); break;
        case 0x202: node = m_nodes.Create<EmParticleNode202>(); break;
        case 0x203: node = m_nodes.Create<EmParticleNode203>(); break;
        case 0x204: node = m_nodes.Create<EmParticleNode204>(); break;
        case 0x205: node = m_nodes.Create<EmParticleNode205>(); break;
        default: node = m_nodes.Create<EmParticleNodeDefault>(); break;
        }
        if (node) {
            const EMP_NODE* data = context->node;
            if (data->flags & EMP_NODE::FLAG_TEXTURE) {
                for (int i = 0; i < data->texture_count; ++i) {
                    const EMP_TEXTURE* texture_data = data->GetTexture(i);
                    if (!texture_data) continue;
                    EmParticleTexture* texture = m_elements.create<EmParticleTexture>();
                    if (!texture) goto failed;
                    texture->Initialize(texture_data, &context->random);
                    node->m_textures.PushBack(texture);
                }
            }
            for (int i = 0; i < context->node->animation_count; ++i) {
                const EMP_ANIMATION* animation_data = context->node->GetAnimation(i);
                EmParticleAnimation* animation = m_pool4.create<EmParticleAnimation>();
                if (!animation) goto failed;
                animation->Initialize(animation_data, context);
                node->m_animations.PushBack(animation);
            }
            if (source) {
                for (EmParticleInstance* it = source->m_instances.Begin(); it != source->m_instances.End();
                     it = source->m_instances.Next(it)) {
                    EmParticleInstance* instance = m_pool5.Create<EmParticleInstance>();
                    if (!instance) goto failed;
                    instance->m_matrix = it->m_matrix;
                    instance->m_position = it->m_position;
                    instance->m_velocity = it->m_velocity;
                    instance->m_unk80 = it->m_unk80;
                    node->m_instances.PushBack(instance);
                }
            } else {
                EmParticleInstance* instance = m_pool5.Create<EmParticleInstance>();
                if (!instance) goto failed;
                node->m_instances.PushBack(instance);
            }
        }
    }
    if (node && !node->Initialize(context, source)) {
    failed:
        DeleteNode(node);
        return nullptr;
    }
    return node;
}

EmParticleSamplers* EmParticlePools::CreateSamplers() {
    EmScopedLock lock(m_samplers_cs);
    return m_samplers.create<EmParticleSamplers>();
}

void EmParticlePools::DeleteNode(EmParticleNode* node) {
    if (!node) return;
    EmScopedLock lock(m_samplers_cs);
    for (EmParticleTexture* it = node->m_textures.Begin(); it != node->m_textures.End();) {
        m_elements.Delete(it);
        it = node->m_textures.Erase(it);
    }
    for (EmParticleAnimation* it = node->m_animations.Begin(); it != node->m_animations.End();) {
        m_pool4.Delete(it);
        it = node->m_animations.Erase(it);
    }
    for (EmParticleInstance* it = node->m_instances.Begin(); it != node->m_instances.End();) {
        m_pool5.Delete(it);
        it = node->m_instances.Erase(it);
    }
    node->Finalize();
    m_nodes.Delete(node);
}

void EmParticlePools::DeleteBatch(EmParticleBatch* batch) {
    EmScopedLock lock(m_cs);
    m_batches.Delete(batch);
}

void EmParticleAnimation::Initialize(const EMP_ANIMATION* data, const EmParticleCreateContext* context) {
    if (!data) return;
    m_data = data;
    for (int i = 0; i < data->track_count; ++i) {
        const EMP_TRACK* track = data->GetTrack(i);
        const unsigned char component = track->component;
        m_values[track->parameter][component] = track->GetValues()[0];
        m_random_offsets[track->parameter][component] = context->random.source->GetFlt() * track->random_range;
    }
}

}  // namespace Eva
}  // namespace XG
