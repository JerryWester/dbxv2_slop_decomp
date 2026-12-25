#include <string.h>
#include "XG/Heap.h"
#include "Eva/EmMaterialContainer.h"
#include "Eva/EmParticleEngine.h"

// One particle of the particle engine: a tree of emitters made from an
// EMP_HEADER. GUESS: every name in this file.
namespace XG {
namespace Eva {

EmParticle::EmParticle()
    : m_flags(0), m_data(nullptr), m_pools(nullptr), m_speed(0x10000), m_jump(0), m_scale(1.0f), m_unk88(1.0f),
      m_instance_count(0), m_instance(0), m_source(nullptr), m_depth(0.0f) {
    m_matrix = EmMathConst::mIdentity;
}

EmParticle::~EmParticle() {}

int EmParticle::Initialize(const EMP_HEADER* data, EmParticlePools* pools, unsigned int seed, float scale,
                           unsigned int first_samplers, EmMaterialContainer* materials) {
    if (!data || !pools) return 0;
    convert(const_cast<EMP_HEADER*>(data));
    m_data = data;
    m_pools = pools;
    EmRandom* random = &m_random.own;
    random->SetSeed(seed);
    m_scale = scale;
    m_instance_count = 0;
    m_instance = 0;
    m_source = nullptr;

    EmParticleEmitterContext context;
    context.batches = &m_batches;
    context.speed = m_speed;
    context.random = m_random;
    context.node = nullptr;
    context.particle = this;
    context.pools = m_pools;
    context.materials = materials;
    unsigned int samplers_index = first_samplers;
    EmParticleSiblingIterator siblings(data);
    EmParticleNodeIterator& nodes = siblings;
    // The game makes only the first call directly (0x18003d3f0).
    for (const EMP_NODE* node = siblings.Next(); node; node = nodes.Next()) {
        context.node = node;
        EmParticleEmitter* emitter = m_pools->CreateEmitter(&context, &samplers_index);
        if (!emitter) return 0;
        m_emitters.PushBack(emitter);
    }
    return 1;
}

int EmParticle::InitializeInstance(EmParticle* source, EmParticlePools* pools, float scale) {
    m_data = nullptr;
    m_pools = pools;
    m_scale = scale;
    m_instance_count = 0;
    m_source = source;
    unsigned int instance = 0;
    for (EmList<EmParticleEmitter>::Iterator it = source->m_emitters.First(); it != source->m_emitters.Last(); ++it) {
        unsigned int added = it->AddInstance(this);
        if (added) instance = added;
    }
    ++source->m_instance_count;
    m_instance = instance;
    return instance != 0;
}

void EmParticle::Release() {
    if (!m_pools) return;
    for (EmList<EmParticleEmitter>::Iterator it = m_emitters.First(); it != m_emitters.Last();) {
        EmParticleEmitter* emitter = *it;
        it = m_emitters.Erase(it);
        m_pools->DeleteEmitter(emitter);
    }
    for (EmList<EmParticleBatch>::Iterator it = m_batches.First(); it != m_batches.Last();) {
        for (EmList<EmParticleBatch>::Iterator element_it = it->m_elements.First();
             element_it != it->m_elements.Last();) {
            EmParticleBatch* element = *element_it;
            element_it = it->m_elements.Erase(element_it);
            m_pools->deleteBatch(element);
        }
        EmParticleBatch* batch = *it;
        it = m_batches.Erase(it);
        m_pools->deleteBatch(batch);
    }
}

void EmParticle::Update(float delta) {
    if (m_emitters.m_count == 0) return;
    EmParticleUpdateContext context;
    context.speed = m_speed;
    context.delta = delta;
    context.step = EmParticleFixed(m_speed).ToFloat() * delta;
    context.random = m_random;
    for (EmList<EmParticleEmitter>::Iterator it = m_emitters.First(); it != m_emitters.Last();) {
        if (it->m_flags & EmParticleEmitter::FLAG_FINISHED) {
            EmParticleEmitter* emitter = *it;
            it = m_emitters.Erase(it);
            m_pools->DeleteEmitter(emitter);
        } else {
            it->Update(&context);
            ++it;
        }
    }
    updateBatches();
}

namespace {
// The version that changed what this makes up for, and the function for it.
struct EmParticleConversion {
    void (*convert)(EMP_HEADER* data);
    unsigned short version;
};
}  // namespace

// Not in the unnamed namespace: its number in the symbol names depends on the
// path of the checkout.
void convertNode(EMP_NODE* node) {
    if (node->flags & EMP_NODE::FLAG_TEXTURE) {
        if (node->unk20_13) {
            node->unk20_15 = 3;
            if (node->unkbc != node->unkc4) node->unkc4 = node->unkbc;
        } else {
            node->unk20_15 = 7;
        }
    }
}

// Calls function for every node below this one, the deepest first.
__declspec(noinline) void forEachChild(EMP_NODE* node, void (*function)(EMP_NODE* node)) {
    if (!node) return;
    for (int i = 0; i < node->child_count; ++i) {
        EMP_NODE* child = const_cast<EMP_NODE*>(node->GetChild(i));
        if (child) {
            forEachChild(child, function);
            function(child);
        }
    }
}

void convertNodes(EMP_HEADER* data) {
    for (EMP_NODE* node = const_cast<EMP_NODE*>(data->GetRoot()); node; node = const_cast<EMP_NODE*>(node->GetNext())) {
        convertNode(node);
        forEachChild(node, convertNode);
    }
}

// Brings data of an older version up to date in place.
void EmParticle::convert(EMP_HEADER* data) {
    const EmParticleConversion conversions[] = {{convertNodes, 0x92c0}};
    unsigned short version = data->version;
    if (version < 0x8000) version = (((version | 0xfff0) << 5) | (data->minor & 0x1f)) << 6;
    version &= 0x7fff;
    for (int i = 0; i < 1; ++i) {
        if (version >= (conversions[i].version & 0x7fff)) break;
        conversions[i].convert(data);
    }
}

void EmParticle::SetMatrix(const EmMatrix* matrix, int jump) {
    EmParticle* const source = m_source;
    if (source) {
        const unsigned int instance = m_instance;
        for (EmList<EmParticleEmitter>::Iterator it = source->m_emitters.First(); it != source->m_emitters.Last();
             ++it) {
            it->SetInstanceMatrix(matrix, instance, jump);
        }
    } else {
        for (EmList<EmParticleEmitter>::Iterator it = m_emitters.First(); it != m_emitters.Last(); ++it) {
            for (EmList<EmParticleNode>::Iterator node = it->m_nodes.First(); node != it->m_nodes.Last(); ++node) {
                EmParticleInstance* instance = node->m_instances.Begin();
                const __m128 moved = _mm_sub_ps(matrix->r[3], instance->m_matrix.r[3]);
                instance->m_position.v = _mm_add_ps(instance->m_position.v, moved);
                instance->m_matrix = *matrix;
            }
            if (jump) {
                for (EmList<EmParticleEmitter>::Iterator child = it->m_children.First(); child != it->m_children.Last();
                     ++child) {
                    child->SetMatrix(matrix, jump);
                }
            }
        }
    }
    m_matrix = *matrix;
    m_jump = jump;
}

void EmParticle::vf02(float value) { m_unk88 = value; }

void EmParticle::SetDelta(float delta) { m_speed.Set(delta); }

void EmParticle::SetRandom(const EmRandom* random) { m_random.SetSource(random); }

void EmParticle::SetFlags(unsigned int flags) { m_flags = flags; }

int EmParticle::IsFinished() const {
    if (m_source) return m_source->IsFinished();
    return m_emitters.m_count == 0;
}

void EmParticle::vf08(void* arg0, int arg1) {
    for (EmList<EmParticleEmitter>::Iterator it = m_emitters.First(); it != m_emitters.Last(); ++it) {
        if (it->SetVisible(static_cast<const char*>(arg0), arg1)) return;
    }
}

void EmParticle::ResetNodes(const char* name) {
    EmParticleUpdateContext context;
    context.random = m_random;
    for (EmList<EmParticleEmitter>::Iterator it = m_emitters.First(); it != m_emitters.Last(); ++it) {
        if (!name) {
            for (EmList<EmParticleNode>::Iterator node = it->m_nodes.First(); node != it->m_nodes.Last(); ++node) {
                node->Reset(&context);
            }
        } else if (strcmp(name, it->m_data->name) == 0) {
            for (EmList<EmParticleNode>::Iterator node = it->m_nodes.First(); node != it->m_nodes.Last(); ++node) {
                node->Reset(&context);
            }
            return;
        }
        for (EmList<EmParticleEmitter>::Iterator child = it->m_children.First(); child != it->m_children.Last();
             ++child) {
            if (child->ResetNodes(name, &context)) return;
        }
    }
}

// Counts the elements again and gives back what has finished.
void EmParticle::updateBatches() {
    for (EmList<EmParticleBatch>::Iterator it = m_batches.First(); it != m_batches.Last();) {
        it->m_element_count = 0;
        EmList<EmParticleBatch>& elements = it->m_elements;
        for (EmList<EmParticleBatch>::Iterator element_it = elements.First(); element_it != elements.Last();) {
            if (element_it->m_emitter->m_flags & EmParticleEmitter::FLAG_FINISHED) {
                EmParticleBatch* element = *element_it;
                element_it = elements.Erase(element_it);
                m_pools->deleteBatch(element);
            } else {
                if (element_it->m_emitter->IsVisible()) {
                    element_it->m_element_count = element_it->m_emitter->GetElementCount();
                    it->m_element_count += element_it->m_element_count * (m_instance_count + 1);
                }
                ++element_it;
            }
        }
        if (it->m_elements.m_count == 0) {
            EmParticleBatch* batch = *it;
            it = m_batches.Erase(it);
            m_pools->deleteBatch(batch);
        } else {
            ++it;
        }
    }
}

void EmParticle::CollectBatch(EmList<EmParticleBatch>* list, EmParticleBatch* batch) {
    const unsigned int order = batch->GetOrder();
    for (EmList<EmParticleBatch>::Iterator it = list->First(); it != list->Last(); ++it) {
        const unsigned int other = it->GetOrder();
        if (other == order) {
            if (!it->IsApart()) {
                addElements(*it, batch);
                return;
            }
        } else if (other < order) {
            continue;
        }
        EmParticleBatch* added = m_pools->CreateDrawBatch(nullptr);
        if (!added) return;
        addElements(added, batch);
        it->InsertPrevious(added);
        ++list->m_count;
        return;
    }
    EmParticleBatch* added = m_pools->CreateDrawBatch(nullptr);
    if (!added) return;
    addElements(added, batch);
    list->PushBack(added);
}

void EmParticle::addElements(EmParticleBatch* to, const EmParticleBatch* batch) {
    EmList<EmParticleBatch>& elements = const_cast<EmParticleBatch*>(batch)->m_elements;
    for (EmList<EmParticleBatch>::Iterator it = elements.First(); it != elements.Last(); ++it) {
        EmParticleBatch* element = m_pools->CreateDrawBatch(it->m_emitter);
        if (!element) return;
        element->m_element_count = it->m_element_count;
        to->m_elements.PushBack(element);
    }
    to->m_element_count += batch->m_element_count;
}

}  // namespace Eva
}  // namespace XG
