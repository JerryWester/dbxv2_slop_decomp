#include <new>
#include "XG/Heap.h"
#include "Eva/EmTrace.h"
#include "Eva/EmMaterialContainer.h"
#include "Eva/EmSampler.h"

namespace XG {
namespace Eva {

void EmMatrixInverse(EmMatrix* out, const EmMatrix* in);

EmTraceNode::EmTraceNode()
    : age(0), previous_age(0), position(EmMathConst::vW), direction(EmMathConst::vY), velocity(EmMathConst::vW),
      matrix(EmMathConst::mIdentity), time(0), elements(nullptr) {
    for (unsigned int i = 0; i < 2; ++i) {
        edges[i] = EmMathConst::vW;
        sides[i] = EmMathConst::vW;
        tangents[i] = EmMathConst::vW;
        uvs[i].Set(0.0f, 0.0f, 1.0f, 1.0f);
        colors[i].x = 1.0f;
        colors[i].y = 1.0f;
        colors[i].z = 1.0f;
        colors[i].w = 1.0f;
    }
    params.Set(1.0f, 0.0f, 0.0f, 0.0f);
}

void EmTraceNode::Copy(const EmTraceNode& other) {
    age = other.age;
    previous_age = other.previous_age;
    position = other.position;
    direction = other.direction;
    velocity = other.velocity;
    matrix = other.matrix;
    for (unsigned int i = 0; i < 2; ++i) {
        edges[i] = other.edges[i];
        sides[i] = other.sides[i];
        tangents[i] = other.tangents[i];
        uvs[i] = other.uvs[i];
        colors[i] = other.colors[i];
    }
    params = other.params;
    time = other.time;
}

EmTraceEmitter::EmTraceEmitter() : m_matrix(EmMathConst::mIdentity), m_scale(EmMathConst::vOne) {
    m_time = 0;
    m_spawn_time = 0;
    m_uv_time = 0;
    m_nodes = nullptr;
    m_elements = nullptr;
    m_count = 0;
    m_head = 0;
    m_capacity = 0;
    m_samplers = nullptr;
    m_materials = nullptr;
    m_unk88 = 0;
    m_unk8a = 0;
    m_active = 0;
    m_flags = 0;
    m_duration = 0;
    m_node = 0;
    m_data = nullptr;
}

EmTrace::EmTrace() : m_matrix(EmMathConst::mIdentity), m_inverse(EmMathConst::mIdentity) {
    m_step = 0x10000;
    m_scale = 0x10000;
    m_emitters = nullptr;
    m_data = nullptr;
    m_owner = nullptr;
    m_mirrored = 0;
}

EmTrace::~EmTrace() {}

void EmTrace::SetDelta(float delta) {
    m_step = static_cast<EmTraceTime>(delta * 65536.0f);
}

void EmTrace::vf01(const EmVector& position, int move_nodes) {
    if (move_nodes) {
        for (int i = 0; i < m_data->emitter_count; ++i) {
            EmTraceEmitter* emitter = &m_emitters[i];
            for (int j = 0; j < emitter->m_count; ++j) {
                EmTraceNode* node = emitter->GetNode(j);
                node->position = node->position - (position - m_matrix.Row(3));
            }
        }
    }
    m_matrix.Row(3) = position;
    EmMatrixInverse(&m_inverse, &m_matrix);
}

void EmTrace::SetMatrix(const EmMatrix& matrix) {
    m_matrix = matrix;
    EmMatrixInverse(&m_inverse, &m_matrix);
}

const EmMatrix& EmTrace::GetWorldMatrix() const {
    return m_matrix;
}

int EmTrace::GetDuration() const {
    int duration = 0;
    for (int i = 0; i < m_data->emitter_count; ++i) {
        const EMT_EMITTER* emitter = m_emitters[i].m_data;
        int end = emitter->node.life + emitter->duration + emitter->start;
        duration = duration >= end ? duration : end;
    }
    return duration;
}

void EmTrace::GetBaseMatrix(EmMatrix* out) const {
    if (m_owner) {
        m_owner->GetBaseMatrix(out);
    } else {
        *out = EmMathConst::mIdentity;
    }
}

void EmTrace::GetNodeMatrix(EmMatrix* out, int node) const {
    if (m_owner) {
        m_owner->GetNodeMatrix(out, node);
    } else {
        *out = EmMathConst::mIdentity;
    }
}

void EmTrace::GetNodePosition(EmVector* out, int node) const {
    if (m_owner) {
        m_owner->GetNodePosition(out, node);
    } else {
        *out = EmMathConst::vW;
    }
}

int EmTrace::IsFinished() const {
    for (int i = 0; i < m_data->emitter_count; ++i) {
        if (m_emitters[i].m_active || m_emitters[i].m_count > 0) return 0;
    }
    return 1;
}

void EmTrace::SetOwner(ITraceOwner* owner) {
    m_owner = owner;
    for (int i = 0; i < m_data->emitter_count; ++i) {
        const EMT_EMITTER* data = m_data->GetEmitter(i);
        EmTraceEmitter* emitters = m_emitters;
        if (m_mirrored && data->mirror_node_name[0]) {
            emitters[i].m_node = owner->FindNode(data->mirror_node_name);
            if (data->inversion & EMT_EMITTER::INVERT_X) emitters[i].m_scale.x = -1.0f;
            if (data->inversion & EMT_EMITTER::INVERT_Y) emitters[i].m_scale.y = -1.0f;
            if (data->inversion & EMT_EMITTER::INVERT_Z) emitters[i].m_scale.z = -1.0f;
            emitters[i].m_flags |= EmTraceEmitter::FLAG_MIRRORED;
        } else {
            emitters[i].m_node = owner->FindNode(data->node_name);
        }
        if (emitters[i].m_node < 0) emitters[i].m_active = 0;
    }
}

// Moves the clocks of all emitters forward.
void EmTrace::SkipTime(float frames) {
    for (int i = 0; i < m_data->emitter_count; ++i) {
        m_emitters[i].m_time -= static_cast<EmTraceTime>(-frames * 65536.0f);
    }
}

void EmTrace::SetVisible(int emitter, int visible) {
    if (emitter < 0) {
        for (emitter = 0; emitter < m_data->emitter_count; ++emitter) m_emitters[emitter].SetVisible(visible);
    } else if (emitter < m_data->emitter_count) {
        m_emitters[emitter].SetVisible(visible);
    }
}

namespace {

const unsigned int s_filters[] = {0, 1, 2, 1};
const unsigned int s_addresses[] = {1, 1, 2, 3, 4};

// The caller has checked the upper bound.
inline EmMaterial* getMaterial(EmMaterialContainer* materials, int index) {
    return index >= 0 ? materials->m_impl->m_materials[index]->m_material : nullptr;
}

inline unsigned int getFilter(unsigned char value) {
    if (value >= 4) return 0;
    return s_filters[value];
}

inline unsigned int getAddress(unsigned char value) {
    if (value >= 5) return 1;
    return s_addresses[value];
}

__forceinline void setTexture(GE::SamplerCreationDesc& desc, const EMT_TEXTURE* texture) {
    const unsigned char address = texture->address;
    desc.address_u = getAddress(address >> 4);
    desc.address_v = getAddress(address & 0xf);
    const unsigned char filter = texture->filter;
    desc.filter_min = getFilter(filter >> 4);
    desc.filter_mag = getFilter(filter & 0xf);
    desc.filter_mip = 2;
}

__forceinline void replaceSampler(EmSamplerMemoryPool* pool, unsigned int* handle, const GE::SamplerCreationDesc& desc) {
    if (*handle != 0xffffffff) {
        pool->Remove(*handle);
        *handle = 0xffffffff;
    }
    *handle = pool->CreateAddSampler(desc);
}

}  // namespace

void EmTraceSamplers::Create(const EMT_EMITTER* emitter, EmMaterialContainer* materials) {
    if (!emitter) return;
    EmSamplerMemoryPool* pool = EmSamplerMemoryPool::m_pInstance;
    if (!pool || created) return;

    const short index = emitter->material_index;
    const short count = emitter->texture_count;
    EmMaterial* changed = nullptr;
    for (short i = 0; i < count; ++i) {
        const EMT_TEXTURE* texture = emitter->GetTexture(i);
        if (!texture) continue;
        GE::SamplerCreationDesc desc;
        if (materials && index >= 0 && index < static_cast<int>(materials->m_impl->m_materials.m_count)) {
            changed = getMaterial(materials, index);
            changed->ReflectMaterialOnSamplerDesc(&desc, i);
        }
        setTexture(desc, texture);
        replaceSampler(pool, &material_samplers[i], desc);
        new (&desc) GE::SamplerCreationDesc;
        setTexture(desc, texture);
        replaceSampler(pool, &samplers[i], desc);
    }
    if (changed) {
        material = changed;
        revision = changed->m_context_param.m_revision;
        material_index = index;
    }
    created = 1;
}

}  // namespace Eva
}  // namespace XG
