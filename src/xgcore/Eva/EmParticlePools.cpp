#include <string.h>
#include <new>
#include "XG/Heap.h"
#include "Eva/EmMaterialContainer.h"
#include "Eva/EmParticleEngine.h"

// Object pools of the particle engine. GUESS: every name in this file.
namespace XG {
namespace Eva {

EmParticleNode::EmParticleNode()
    : m_source(nullptr), m_data(nullptr), m_state(0), m_emit_time(0.0f), m_time(0), m_life(0), m_life_step(0x10000) {
    m_velocity.Set(0.0f, 0.0f, 0.0f, 0.0f);
    m_position.Set(0.0f, 0.0f, 0.0f, 1.0f);
    m_matrix = EmMathConst::mIdentity;
}

EmParticleNode1::EmParticleNode1() {
    _mm_storeu_ps(&m_local_position.x, EmMathConst::vW.v);
    _mm_storeu_ps(&m_rotation.x, EmMathConst::vZero.v);
    m_emit.x = 0.0f;
    m_emit.y = 0.0f;
    m_emit.z = 0.0f;
    _mm_storeu_ps(&m_shape.x, EmMathConst::vZero.v);
    memset(&m_offsets, 0, sizeof(m_offsets));
}

EmParticleNode2::EmParticleNode2() {
    _mm_storeu_ps(&m_local_position.x, EmMathConst::vW.v);
    _mm_storeu_ps(&m_rotation.x, EmMathConst::vZero.v);
    _mm_storeu_ps(&m_size.x, EmMathConst::vZero.v);
    m_color.Set(1.0f, 1.0f, 1.0f, 1.0f);
    m_color2.Set(1.0f, 1.0f, 1.0f, 1.0f);
    memset(&m_offsets, 0, sizeof(m_offsets));
}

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
    for (EmList<EmParticleEmitter>::Iterator it = source->m_emitters.First(); it != source->m_emitters.Last(); ++it) {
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

EmParticleEmitter* EmParticlePools::CreateEmitter(EmParticleEmitterContext* context, unsigned int* samplers_index) {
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
    for (EmList<EmParticleTexture>::Iterator it = node->m_textures.First(); it != node->m_textures.Last();) {
        m_elements.Delete(*it);
        it = node->m_textures.Erase(it);
    }
    for (EmList<EmParticleAnimation>::Iterator it = node->m_animations.First(); it != node->m_animations.Last();) {
        m_pool4.Delete(*it);
        it = node->m_animations.Erase(it);
    }
    for (EmList<EmParticleInstance>::Iterator it = node->m_instances.First(); it != node->m_instances.Last();) {
        m_pool5.Delete(*it);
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

int EmParticleNode::Initialize(EmParticleCreateContext* context, EmParticleNode* source) {
    if (!context->node) return 0;
    m_source = source;
    m_data = context->node;
    m_flags = context->node->node_flags;
    m_emit_time = 0.0f;
    if (context->unk58 > 0) {
        m_state = STATE_WAITING;
        m_time.bits = -context->unk58;
    } else {
        m_time.bits = 0;
        m_state = source ? STATE_RUNNING : STATE_WAITING;
    }
    m_life = EmParticleFixed(static_cast<short>(m_data->life + context->random.GetInt(m_data->life_random)) << 16);
    if (m_source && m_data->flags == 0x202 && m_source->m_data->flags == 0x100 && m_life.bits == 10 << 16 &&
        m_flags == 0x3b000 && strcmp(m_data->name, "plane") == 0 &&
        strcmp(m_source->m_data->name, "directional") == 0) {
        m_flags = 0x3b002;
    }
    m_life_step.bits = m_life.bits > 0x10000 ? static_cast<int>(0x100000000ll / (m_life.bits - 0x10000)) : 0x10000;
    m_velocity = context->unk40;
    return 1;
}

int EmParticleNode::Emit(const EmParticleUpdateContext* context) {
    int count = 0;
    if (m_data->interval <= 0) {
        if (m_emit_time > 0.0f) {
            const unsigned int amount = m_data->amount + context->random.GetInt(m_data->amount_random);
            m_emit_time -= EmParticleFixed(context->speed).ToFloat() * amount;
        }
        while (m_emit_time <= 0.0f) {
            m_emit_time += 1.0f;
            ++count;
        }
    } else {
        m_emit_time -= EmParticleFixed(context->speed).ToFloat();
        if (m_emit_time <= 0.0f) {
            count = m_data->amount + context->random.GetInt(m_data->amount_random);
            const unsigned int interval = m_data->interval + context->random.GetInt(m_data->interval_random);
            m_emit_time += interval;
            if (m_emit_time < 0.0f) m_emit_time = 0.0f;
        }
    }
    return count;
}

int EmParticleEmitter::Initialize(EmParticleEmitterContext* context, unsigned int* samplers_index) {
    if (!context->node) return 0;
    if (!context->pools) return 0;
    Finalize();
    m_data = context->node;
    m_pools = context->pools;
    m_flags = 0;
    if (m_data->node_flags & EMP_NODE::NODE_FLAG_HIDDEN) m_flags = FLAG_HIDDEN;
    if (!(context->flags & EmParticleEmitterContext::FLAG_CHILD)) m_flags |= FLAG_AUTO_FINISH;
    const short value = m_data->unk2c + context->random.GetInt(m_data->unk2d);
    m_unk38.bits = value << 16;
    return 1;
}

void EmParticleEmitter::Finalize() {
    for (EmList<EmParticleEmitter>::Iterator it = m_children.First(); it != m_children.Last();) {
        EmParticleEmitter* child = *it;
        it = m_children.Erase(it);
        m_pools->DeleteEmitter(child);
    }
    for (EmList<EmParticleNode>::Iterator it = m_nodes.First(); it != m_nodes.Last();) {
        EmParticleNode* node = *it;
        it = m_nodes.Erase(it);
        m_pools->DeleteNode(node);
    }
}

void EmParticleEmitter::Stop() {
    m_flags |= FLAG_STOPPED;
    for (EmList<EmParticleEmitter>::Iterator it = m_children.First(); it != m_children.Last(); ++it) {
        for (EmList<EmParticleNode>::Iterator node = it->m_nodes.First(); node != it->m_nodes.Last(); ++node) {
            node->m_source = nullptr;
        }
        it->Stop();
    }
}

void EmParticleEmitter::Update(const EmParticleUpdateContext* context) {
    if (m_flags & FLAG_AUTO_FINISH) UpdateFinished();
    for (EmList<EmParticleEmitter>::Iterator it = m_children.First(); it != m_children.Last();) {
        if (it->m_flags & FLAG_FINISHED) {
            EmParticleEmitter* child = *it;
            it = m_children.Erase(it);
            m_pools->DeleteEmitter(child);
        } else {
            it->Update(context);
            ++it;
        }
    }
}

void EmParticleEmitter::DebugDraw(EmParticleDrawContext* context, const ParticleDebugConfig* config) {
    for (EmList<EmParticleEmitter>::Iterator it = m_children.First(); it != m_children.Last(); ++it) {
        it->DebugDraw(context, config);
    }
}

int EmParticleEmitter::UpdateFinished() {
    if (!(m_flags & (FLAG_STOPPED | FLAG_UNK10))) return 0;
    if (static_cast<unsigned int>(m_nodes.m_count) > 0) return 0;
    int finished = 1;
    for (EmList<EmParticleEmitter>::Iterator it = m_children.First(); it != m_children.Last(); ++it) {
        if (!it->UpdateFinished()) finished = 0;
        if (!(it->m_flags & FLAG_UNK10)) it->FinishLeaves();
    }
    if (finished) m_flags |= FLAG_FINISHED;
    return finished;
}

void EmParticleEmitter::FinishLeaves() {
    if (m_children.m_count == 0) m_flags |= FLAG_FINISHED;
    for (EmList<EmParticleEmitter>::Iterator it = m_children.First(); it != m_children.Last(); ++it) {
        it->FinishLeaves();
    }
}

void EmParticleEmitter::SetMatrix(const EmMatrix* matrix, int jump) {
    for (EmList<EmParticleNode>::Iterator node = m_nodes.First(); node != m_nodes.Last(); ++node) {
        node->m_instances.Begin()->SetMatrix(*matrix);
    }
    if (jump) {
        for (EmList<EmParticleEmitter>::Iterator it = m_children.First(); it != m_children.Last(); ++it) {
            it->SetMatrix(matrix, jump);
        }
    }
}

void EmParticleEmitter::SetInstanceMatrix(const EmMatrix* matrix, unsigned int instance, int jump) {
    for (EmList<EmParticleNode>::Iterator node = m_nodes.First(); node != m_nodes.Last(); ++node) {
        node->GetInstance(instance)->SetMatrix(*matrix);
    }
    if (jump) {
        for (EmList<EmParticleEmitter>::Iterator it = m_children.First(); it != m_children.Last(); ++it) {
            it->SetInstanceMatrix(matrix, instance, jump);
        }
    }
}

int EmParticleEmitter::SetVisible(const char* name, int visible) {
    if (!name) {
        if (visible) m_flags &= ~FLAG_HIDDEN;
        else m_flags |= FLAG_HIDDEN;
    } else if (strcmp(name, m_data->name) == 0) {
        if (visible) m_flags &= ~FLAG_HIDDEN;
        else m_flags |= FLAG_HIDDEN;
        return 1;
    }
    for (EmList<EmParticleEmitter>::Iterator it = m_children.First(); it != m_children.Last(); ++it) {
        if (it->SetVisible(name, visible)) return 1;
    }
    return 0;
}

int EmParticleEmitter::ResetNodes(const char* name, const EmParticleUpdateContext* context) {
    if (!name) {
        for (EmList<EmParticleNode>::Iterator node = m_nodes.First(); node != m_nodes.Last(); ++node) {
            node->Reset(context);
        }
    } else if (strcmp(name, m_data->name) == 0) {
        for (EmList<EmParticleNode>::Iterator node = m_nodes.First(); node != m_nodes.Last(); ++node) {
            node->Reset(context);
        }
        return 1;
    }
    for (EmList<EmParticleEmitter>::Iterator it = m_children.First(); it != m_children.Last(); ++it) {
        if (it->ResetNodes(name, context)) return 1;
    }
    return 0;
}

unsigned int EmParticleEmitter::AddInstance(EmParticle* particle) {
    unsigned int index = 0;
    for (EmList<EmParticleNode>::Iterator node = m_nodes.First(); node != m_nodes.Last(); ++node) {
        EmParticleInstance* instance = m_pools->CreateInstanceItem();
        instance->m_unk80 = particle;
        index = node->AddInstance(instance);
    }
    for (EmList<EmParticleEmitter>::Iterator it = m_children.First(); it != m_children.Last(); ++it) {
        it->AddInstance(particle);
    }
    return index;
}

}  // namespace Eva
}  // namespace XG
