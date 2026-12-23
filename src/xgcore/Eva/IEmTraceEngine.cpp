#include <math.h>
#include "XG/Heap.h"
#include "Eva/EmMaterial.h"
#include "Eva/EmMaterialContainer.h"
#include "Eva/EmSampler.h"
#include "Eva/EmTexture.h"
#include "Eva/EmTextureContainer.h"
#include "Eva/EmTraceEngine.h"
#include "Eva/EmVertexDeclaration.h"

namespace XG {
namespace Eva {

void MatrixRotationAxis(EmMatrix* out, const EmVector* axis, float s, float c);

const float kRadian = 0.017453292f;

IEmTraceEngine::IEmTraceEngine(const IEmTraceEngine&) {}
IEmTraceEngine::~IEmTraceEngine() {}

IEmTraceEngine* IEmTraceEngine::Instantiate(const char*, int, const char*) {
    return GetInstance();
}

IEmTraceEngine* IEmTraceEngine::GetInstance() {
    static EmTraceEngine s_instance;
    return &s_instance;
}

// Does not set the resource map and its allocators: the only instance is a
// static, which starts as zero, and Initialize makes them.
EmTraceEngine::EmTraceEngine() throw()
    : m_frame_step(1.0f / 60.0f), m_unk37c(1), m_initialized(0), m_cs(0) {
    m_debug_flags = 0;
    // In the order of the element types 2 to 7.
    m_element_functions[0] = &EmTraceEngine::applyVelocity;
    m_element_functions[1] = &EmTraceEngine::applyAcceleration;
    m_element_functions[2] = &EmTraceEngine::applyPointVelocity;
    m_element_functions[3] = &EmTraceEngine::applyPointAcceleration;
    m_element_functions[4] = &EmTraceEngine::applyWave;
    m_element_functions[5] = &EmTraceEngine::applyVortex;
}

EmTraceEngine::~EmTraceEngine() {
    Finalize();
}

void EmTraceEngine::StopTrace(TraceObject* trace) {
    if (!trace) return;
    EmTrace* obj = static_cast<EmTrace*>(trace);
    for (int i = 0; i < obj->m_data->emitter_count; ++i) {
        obj->m_emitters[i].m_active = 0;
    }
}

void EmTraceEngine::SetFrameRate(float fps) {
    m_frame_step = 1.0f / fps;
}

int EmTraceEngine::IsInitialized() const {
    return m_initialized;
}

void EmTraceEngine::SetDebugDrawFlags(unsigned int flags) {
    m_debug_flags = flags;
}

void EmTraceEngine::EnableDebugDrawFlags(unsigned int flags, int enable) {
    if (enable) {
        m_debug_flags |= flags;
    } else {
        m_debug_flags &= ~flags;
    }
}

void EmTraceEngine::GetUsedCounts(TraceCounts* counts) const {
    counts->pool0 = m_traces.m_used;
    counts->pool1 = m_emitters.m_used;
    counts->pool2 = m_nodes.m_used;
    counts->pool3 = m_elements.m_used;
}

void EmTraceEngine::GetPeakCounts(TraceCounts* counts) const {
    counts->pool0 = m_traces.m_peak;
    counts->pool1 = m_emitters.m_peak;
    counts->pool2 = m_nodes.m_peak;
    counts->pool3 = m_elements.m_peak;
}

void EmTraceEngine::GetCapacities(TraceCounts* counts) const {
    counts->pool0 = m_traces.m_capacity;
    counts->pool1 = m_emitters.m_capacity;
    counts->pool2 = m_nodes.m_capacity;
    counts->pool3 = m_elements.m_capacity;
}

unsigned int EmTraceEngine::GetDebugDrawFlags() const {
    return m_debug_flags;
}

void EmTraceEngine::Initialize(const EmTraceEngineDesc* desc) {
    m_traces.Initialize(desc->trace_max);
    m_emitters.Initialize(desc->emitter_max);
    m_nodes.Initialize(desc->node_max);
    m_elements.Initialize(desc->element_max);
    m_samplers.Initialize(desc->emitter_max);
    m_samplers_allocator = XG_NEW_ALIGNED(16) FixedSizeAllocator(
        FixedSizeAllocatorDesc(0x10, static_cast<size_t>(desc->emitter_max) + 1, 4), FixedSizeAllocatorPoolBuf());
    m_resource_allocator = XG_NEW_ALIGNED(16) FixedSizeAllocator(
        FixedSizeAllocatorDesc(0x50, static_cast<size_t>(desc->trace_max) + 2, 4), FixedSizeAllocatorPoolBuf());
    m_resources = XG_NEW_ALIGNED(16) EmTraceResourceMap(
        EmTraceResourceMap::key_compare(), EmTraceResourceMap::allocator_type(m_resource_allocator));
    m_unk37c = desc->unk10;
    m_initialized = 1;
}

void EmTraceEngine::Finalize() throw() {
    clearResources();
    if (m_resources) {
        delete m_resources;
        m_resources = nullptr;
    }
    if (m_resource_allocator) {
        delete m_resource_allocator;
        m_resource_allocator = nullptr;
    }
    if (m_samplers_allocator) {
        delete m_samplers_allocator;
        m_samplers_allocator = nullptr;
    }
    m_traces.Release();
    m_emitters.Release();
    m_nodes.Release();
    m_elements.Release();
    m_samplers.Release();
    m_initialized = 0;
}

namespace {

const EmTraceTime kEndless = 0x7fffffff;

inline float halfToFloat(unsigned short half) {
    union {
        int bits;
        float value;
    };
    int h = half;
    if ((h & 0x7fff) == 0) {
        bits = h << 16;
    } else {
        bits = ((((h & 0xffff8000) << 3) | (h & 0x3ff)) << 13) | ((((h >> 10) & 0x1f) + 0x70) << 23);
    }
    return value;
}

inline EmVector& operator+=(EmVector& a, const EmVector& b) {
    a.v = _mm_add_ps(a.v, b.v);
    return a;
}

inline EmVector& operator*=(EmVector& a, float s) {
    a.v = _mm_mul_ps(a.v, _mm_set1_ps(s));
    return a;
}

inline EmVector scale(const EmVector& v, float s) {
    EmVector r;
    r.v = _mm_mul_ps(v.v, _mm_set1_ps(s));
    return r;
}

inline EmVector operator*(const EmVector& a, float s) {
    EmVector r;
    r.v = _mm_mul_ps(a.v, _mm_set1_ps(s));
    return r;
}

inline EmVector rotate(EmVector v, const EmMatrix& m) {
    EmVector r;
    r.v = _mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(v.x), m.r[0]), _mm_mul_ps(_mm_set1_ps(v.y), m.r[1])),
                     _mm_mul_ps(_mm_set1_ps(v.z), m.r[2]));
    return r;
}

inline EmVector transform(const EmVector& v, const EmMatrix& m) {
    EmVector r;
    r.v = _mm_add_ps(_mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(v.x), m.r[0]),
                                           _mm_mul_ps(_mm_set1_ps(v.y), m.r[1])),
                                _mm_mul_ps(_mm_set1_ps(v.z), m.r[2])),
                     m.r[3]);
    return r;
}

inline float minimum(float a, float b) {
    return a < b ? a : b;
}

inline float clamp(float v, float low, float high) {
    if (v < low) return low;
    return minimum(v, high);
}

inline float lengthSquared(const EmVector& v) {
    return v.x * v.x + v.y * v.y + v.z * v.z;
}

inline float length(const EmVector& v) {
    return sqrtf(lengthSquared(v));
}

inline void normalize(EmVector& v) {
    float l = length(v);
    if (l != 0.0f) v.v = _mm_mul_ps(v.v, _mm_set1_ps(1.0f / l));
}

inline EmVector cross(const EmVector& a, const EmVector& b) {
    return EmVector(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x, a.w);
}

inline bool isEqual(const EmVector& a, const EmVector& b) {
    return a.x == b.x && a.y == b.y && a.z == b.z && a.w == b.w;
}

// The direction at the joint of two segments, weighted by their lengths.
inline EmVector blendDirections(const EmVector& a, const EmVector& b) {
    float la = length(a);
    return scale(b - a, la / (la + length(b))) + a;
}

// time modulo a length in whole frames.
inline EmTraceTime wrapTime(EmTraceTime time, int length) {
    return time - (static_cast<short>(static_cast<short>(static_cast<short>(time >> 16) / length) *
                                      static_cast<short>(length)) << 16);
}

}  // namespace

TraceObject* EmTraceEngine::CreateTrace(const void* data, EmMaterialContainer* material, void* owner, float scale,
                                        int mirrored) {
    const EMT_HEADER* header = static_cast<const EMT_HEADER*>(data);
    ITraceOwner* trace_owner = static_cast<ITraceOwner*>(owner);
    if (!trace_owner || !header || header->emitter_count < 0) return nullptr;

    EmTrace* trace;
    {
        EmScopedLock lock(m_cs);
        trace = m_traces.Allocate();
        if (!trace) return trace;
        trace->m_scale = scale > 0.0f ? static_cast<EmTraceTime>(scale * 65536.0f) : 0x10000;
        trace->m_data = header;
        trace->m_owner = trace_owner;
        trace->m_mirrored = mirrored;

        EmTraceResourceMap::iterator it = m_resources->find(EmTraceResourceKey(header, material));
        if (it != m_resources->end()) {
            EmTraceSamplersList::iterator samplers = it->second.samplers->begin();
            EmMaterialContainer* materials = it->second.materials;
            short type = it->second.type;
            trace->m_emitters = m_emitters.Allocate(header->emitter_count);
            if (trace->m_emitters) {
                int i = 0;
                for (; i < header->emitter_count; ++i) {
                    const EMT_EMITTER* desc = header->GetEmitter(i);
                    EmTraceEmitter* emitter = &trace->m_emitters[i];
                    emitter->m_duration = desc->duration << 16;
                    if (scale > 0.0f) {
                        emitter->m_duration =
                            static_cast<EmTraceTime>(EmTraceTimeToFloat(emitter->m_duration) * scale * 65536.0f);
                    }
                    emitter->m_duration = desc->duration < 0 ? kEndless : emitter->m_duration;
                    short capacity;
                    if (emitter->m_duration != kEndless && (desc->flags & EmTraceEmitter::FLAG_HOLD_AGE)) {
                        short duration = static_cast<short>(emitter->m_duration >> 16);
                        capacity = duration > desc->node.life ? duration : desc->node.life;
                    } else {
                        short duration = static_cast<short>(emitter->m_duration >> 16);
                        capacity = duration < desc->node.life ? duration : desc->node.life;
                    }
                    capacity = (capacity + 3) & ~1;
                    emitter->m_data = desc;
                    emitter->m_flags = desc->flags;
                    emitter->m_active = 1;
                    emitter->m_head = -1;
                    emitter->m_count = 0;
                    emitter->m_capacity = capacity;
                    MatrixFromEuler(&emitter->m_matrix, desc->rotation[0], desc->rotation[1], desc->rotation[2]);
                    if (mirrored && desc->mirror_node_name[0]) {
                        emitter->m_node = trace_owner->FindNode(desc->mirror_node_name);
                        if (desc->inversion & EMT_EMITTER::INVERT_X) emitter->m_scale.x = -1.0f;
                        if (desc->inversion & EMT_EMITTER::INVERT_Y) emitter->m_scale.y = -1.0f;
                        if (desc->inversion & EMT_EMITTER::INVERT_Z) emitter->m_scale.z = -1.0f;
                        emitter->m_flags |= EmTraceEmitter::FLAG_MIRRORED;
                    } else {
                        emitter->m_node = trace_owner->FindNode(desc->node_name);
                    }
                    if (emitter->m_node < 0) {
                        emitter->m_active = 0;
                    } else {
                        if (!allocateNodes(emitter)) break;
                        if (!m_unk37c && desc->start <= 0) {
                            advance(emitter, trace);
                            initializeNode(emitter, trace, nullptr);
                        }
                        emitter->m_samplers = *samplers;
                        emitter->m_materials = materials;
                        emitter->m_unk88 = type;
                        ++samplers;
                    }
                }
                if (i >= header->emitter_count) return trace;
            }
        }
    }
    RemoveTrace(trace);
    return nullptr;
}

void EmTraceEngine::RemoveTrace(TraceObject* object) {
    if (!object) return;
    EmTrace* trace = static_cast<EmTrace*>(object);
    EmScopedLock lock(m_cs);
    for (int i = 0; i < trace->m_data->emitter_count; ++i) {
        EmTraceEmitter* emitter = &trace->m_emitters[i];
        m_nodes.Free(emitter->m_nodes);
        m_elements.Free(emitter->m_elements);
    }
    m_emitters.Free(trace->m_emitters);
    m_traces.Free(trace);
}

void EmTraceEngine::UpdateTrace(TraceObject* object, const EmCamera* camera) {
    if (!object) return;
    EmTrace* trace = static_cast<EmTrace*>(object);
    if (trace->m_owner && !trace->m_owner->IsAlive()) {
        StopTrace(trace);
        trace->m_owner = nullptr;
    }

    EmVector eye = EmMathConst::vW;
    if (camera) eye = transform(camera->m_position, trace->m_inverse);

    EmTraceContext context;
    context.step = EmTraceTimeToFloat(trace->m_step);
    context.seconds = EmTraceTimeToFloat(trace->m_step) * m_frame_step;
    context.origin = trace->m_matrix.Row(3);
    EmMatrix base;
    trace->GetBaseMatrix(&base);

    for (int i = 0; i < trace->m_data->emitter_count; ++i) {
        EmTraceEmitter* emitter = &trace->m_emitters[i];
        if (emitter->m_node < 0) continue;
        emitter->m_time += trace->m_step;
        const short start = emitter->m_data->start;
        if (static_cast<short>(emitter->m_time >> 16) < start) continue;
        EmTraceTime end = emitter->m_duration;
        if (end < kEndless) end += start << 16;
        if (emitter->m_time > end) emitter->m_active = 0;

        int first = 0;
        if (emitter->m_active) {
            advance(emitter, trace);
            initializeNode(emitter, trace, camera);
            first = 1;
        }

        EmVector offset = EmMathConst::vZero;
        EmTraceNode* newest = emitter->GetNode(0);
        if (newest && camera) {
            offset = eye - newest->position;
            normalize(offset);
            offset = scale(offset, emitter->m_data->camera_offset);
        }

        int last = emitter->m_count - 1;
        float ratio = last > 0 ? 1.0f / emitter->m_count : 0.0f;
        context.base = base;
        if (emitter->m_flags & EmTraceEmitter::FLAG_MIRRORED) {
            context.base.r[0] = _mm_mul_ps(context.base.r[0], _mm_set1_ps(-1.0f));
            context.base.r[1] = _mm_mul_ps(context.base.r[1], _mm_set1_ps(1.0f));
            context.base.r[2] = _mm_mul_ps(context.base.r[2], _mm_set1_ps(1.0f));
        }
        trace->GetNodeMatrix(&context.node, emitter->m_node);

        for (int j = last; j >= first; --j) {
            EmTraceNode* node = emitter->GetNode(j);
            int step = trace->m_step;
            if (!updateAge(node, &step, emitter)) {
                --emitter->m_count;
                continue;
            }
            const EMT_EMITTER* data = emitter->m_data;
            int times[3] = {};
            times[0] = node->age;
            times[1] = static_cast<int>((static_cast<__int64>(trace->m_scale) * emitter->m_time) >> 16) -
                       (data->start << 16);
            times[2] = static_cast<int>((j + 1) * ratio * data->node.life * 65536.0f);
            animate(node->colors, &data->node.animation, times);
            times[0] = node->time;
            for (EmTraceElement* element = node->elements; element; element = element->next) {
                if (!emitter->m_active && (element->animation->flags & EMT_ANIMATION::FLAG_LIVE_ONLY)) continue;
                animate(element->values, element->animation, times);
                context.element = element;
                (this->*m_element_functions[static_cast<signed char>(element->animation->type - 2)])(node, &context);
            }
            node->position += scale(node->velocity, context.seconds);
            if (emitter->m_flags & EmTraceEmitter::FLAG_CAMERA_FACING) faceCamera(emitter, j, camera);
            node->edges[0] = node->position - scale(node->direction, node->params.x) + offset;
            node->edges[0].w = 1.0f;
            node->edges[1] = node->position + scale(node->direction, node->params.x) + offset;
            node->edges[1].w = 1.0f;
        }

        mergeNewest(emitter);
        last = emitter->m_count - 1;
        if (last <= 0) continue;
        if (emitter->m_flags & EmTraceEmitter::FLAG_SHARED_COLOR) {
            for (int j = 0; j < emitter->m_count; ++j) {
                EmTraceNode* node = emitter->GetNode(j);
                node->colors[1] = node->colors[0];
            }
        }
        for (int j = 1; j < last; ++j) calcTangent(emitter, j);
        calcEndTangents(emitter);
        if (emitter->m_data->shape & 2) {
            for (int j = 0; j < last; ++j) calcSides(emitter->GetNode(j));
        }
        int step = trace->m_step;
        updateUv(emitter, &step);
    }
}

namespace {

inline void applyVertexDeclaration(EmDrawContext* context, int index) {
    GE::InputLayout* layout = EmVsDeclContainer::GetInstance()->m_decls[index]->m_layout;
    if (!layout) return;
    layout->AddRef();
    unsigned long long* cmd = context->m_ge_device_context.m_device.m_command_list->Allocate(2, 8);
    cmd[0] = 0x2a0002;
    cmd[1] = reinterpret_cast<unsigned long long>(layout);
}

const int kDefaultTechnique = 50;
const int kTraceVertexDecl = 1;

}  // namespace

void EmTraceEngine::DrawTrace(TraceObject* object, EmDrawContext* context) {
    if (!object || !context) return;
    EmTrace* trace = static_cast<EmTrace*>(object);
    EmMaterialContainer* materials = context->m_state.m_material_container;
    for (int i = 0; i < trace->m_data->emitter_count; ++i) {
        EmTraceEmitter* emitter = &trace->m_emitters[i];
        if (!emitter->IsVisible() || emitter->m_count < 2) continue;
        EmMaterialContainer* emitter_materials = emitter->m_materials;
        if (materials != emitter_materials) {
            context->m_state.m_material_container = emitter_materials;
            materials = emitter_materials;
        }
        EmMaterial* material = nullptr;
        if ((context->m_state.m_flags & EmDrawContext::FLAG_MATERIAL) && materials) {
            const short index = emitter->m_data->material_index;
            if (index >= 0 && index < static_cast<int>(materials->m_impl->m_materials.m_count)) {
                material = index >= 0 ? materials->m_impl->m_materials[index]->m_material : nullptr;
                if (material) {
                    const EmVector* sphere = nullptr;
                    if (!material->m_context_param.m_alpha_blend_type) sphere = &emitter->GetNode(0)->position;
                    if (material->BeginContext(context, sphere, nullptr, -1, nullptr) & 2) continue;
                    material->ApplyMaterial(context, 3);
                }
            } else {
                context->m_shader_context.ApplyMatrixWVP();
                EmTechniqueContainer::GetInstance()->m_techniques[kDefaultTechnique]->ApplyTechnique(context);
                applyVertexDeclaration(context, kTraceVertexDecl);
            }
        }
        setTextures(context, emitter);
        if (emitter->m_data->node.sides > 2) {
            switch (emitter->m_data->shape) {
            default: drawCurvedStrip<0x41>(context, emitter); break;
            case 0x45: drawCurvedStrip<0x45>(context, emitter); break;
            case 0x4d: drawCurvedStrip<0x4d>(context, emitter); break;
            case 0x43: drawCurvedStrip<0x43>(context, emitter); break;
            case 0x47: drawCurvedStrip<0x47>(context, emitter); break;
            case 0x4f: drawCurvedStrip<0x4f>(context, emitter); break;
            case 0xc7: drawCurvedStrip<0xc7>(context, emitter); break;
            case 0xcf: drawCurvedStrip<0xcf>(context, emitter); break;
            }
        } else {
            switch (emitter->m_data->shape) {
            default: drawStrip<0x41>(context, emitter); break;
            case 0x45: drawStrip<0x45>(context, emitter); break;
            case 0x4d: drawStrip<0x4d>(context, emitter); break;
            case 0x43: drawStrip<0x43>(context, emitter); break;
            case 0x47: drawStrip<0x47>(context, emitter); break;
            case 0x4f: drawStrip<0x4f>(context, emitter); break;
            case 0xc7: drawStrip<0xc7>(context, emitter); break;
            case 0xcf: drawStrip<0xcf>(context, emitter); break;
            }
        }
        if ((context->m_state.m_flags & EmDrawContext::FLAG_MATERIAL) && material) material->EndContext(context);
    }
}

void EmTraceEngine::RegisterResource(int type, EmMaterialContainer* material, const void* data) {
    const EMT_HEADER* header = static_cast<const EMT_HEADER*>(data);
    const short short_type = static_cast<short>(type);
    if (!m_resources || !m_samplers_allocator || short_type == 0 || !header) return;
    if (short_type == 1 && !material) return;

    EmTraceResourceKey key(header, short_type != 2 ? material : nullptr);
    EmTraceResourceMap::iterator it = m_resources->find(key);
    if (it != m_resources->end()) {
        if (it->second.samplers) ++it->second.references;
        return;
    }
    m_resources->insert(std::make_pair(key, EmTraceResource()));
    EmTraceResource& resource = m_resources->find(key)->second;
    resource.materials = key.second;
    resource.type = short_type;
    resource.samplers = XG_NEW_ALIGNED(16)
        EmTraceSamplersList(EmTraceSamplersList::allocator_type(m_samplers_allocator));
    createSamplers(&resource, header);
}

void EmTraceEngine::UnregisterResource(EmMaterialContainer* material, const void* data) {
    if (!data || !m_resources) return;
    EmTraceResourceMap::iterator it =
        m_resources->find(EmTraceResourceKey(static_cast<const EMT_HEADER*>(data), material));
    if (it != m_resources->end() && --it->second.references == 0) {
        releaseSamplers(&it->second);
        releaseResource(&it->second);
        m_resources->erase(it);
    }
}

int EmTraceEngine::allocateNodes(EmTraceEmitter* emitter) {
    emitter->m_nodes = m_nodes.Allocate(emitter->m_capacity);
    if (!emitter->m_nodes) return 0;
    int count = emitter->m_data->node.element_count;
    if (count) {
        const unsigned int total = emitter->m_capacity * count;
        emitter->m_elements = m_elements.Allocate(total);
        if (!emitter->m_elements) return 0;
        memset(emitter->m_elements, 0, total * sizeof(EmTraceElement));
        for (unsigned int i = 0; static_cast<int>(i) < emitter->m_capacity; ++i) {
            EmTraceNode* nodes = emitter->m_nodes;
            nodes[i].elements = &emitter->m_elements[i * count];
            for (unsigned int j = 0; j < static_cast<unsigned int>(count);) {
                nodes[i].elements[j].animation = emitter->m_data->node.GetElement(j);
                EmTraceElement* element = &nodes[i].elements[j];
                if (++j < static_cast<unsigned int>(count)) element->next = &nodes[i].elements[j];
            }
        }
    }
    return 1;
}

// Starts a node when the emitter has moved or waited enough; the newest one is
// written again otherwise.
void EmTraceEngine::advance(EmTraceEmitter* emitter, EmTrace* trace) {
    const EMT_EMITTER* data = emitter->m_data;
    if (data->flags & EmTraceEmitter::FLAG_SPAWN_BY_DISTANCE) {
        if (emitter->m_count > 1) {
            EmTraceNode* previous = emitter->GetNode(1);
            EmVector position;
            trace->GetNodePosition(&position, emitter->m_node);
            position = transform(position, trace->m_inverse);
            position = position - previous->matrix.Row(3);
            if (length(position) < halfToFloat(emitter->m_data->distance)) return;
        }
    } else {
        if (emitter->m_count > 1 && emitter->m_time < emitter->m_spawn_time) return;
        if (data->interval >= 0) {
            short frame = static_cast<short>(emitter->m_time >> 16);
            if (data->start > frame) emitter->m_spawn_time = data->start << 16;
            short count = static_cast<short>((frame - data->start) / data->interval + 1);
            emitter->m_spawn_time = static_cast<short>(count * data->interval + data->start) << 16;
        }
    }
    ++emitter->m_head;
    if (emitter->m_head >= emitter->m_capacity) emitter->m_head = 0;
    ++emitter->m_count;
    emitter->m_count = emitter->m_count > emitter->m_capacity ? emitter->m_capacity : emitter->m_count;
}

void EmTraceEngine::initializeNode(EmTraceEmitter* emitter, EmTrace* trace, const EmCamera* camera) {
    if (!emitter || !emitter->m_data || !trace) return;
    EmTraceNode* node = &emitter->m_nodes[emitter->m_head];
    if (!trace->m_owner) return;

    trace->GetNodePosition(&node->position, emitter->m_node);
    node->position = transform(node->position, trace->m_inverse);
    trace->GetNodeMatrix(&node->matrix, emitter->m_node);
    node->matrix *= trace->m_inverse;
    node->matrix.r[0] = _mm_mul_ps(node->matrix.r[0], _mm_set1_ps(emitter->m_scale.x));
    node->matrix.r[1] = _mm_mul_ps(node->matrix.r[1], _mm_set1_ps(emitter->m_scale.y));
    node->matrix.r[2] = _mm_mul_ps(node->matrix.r[2], _mm_set1_ps(emitter->m_scale.z));

    const EMT_EMITTER* data = emitter->m_data;
    EmVector offset(data->position[0], data->position[1], data->position[2], 1.0f);
    offset = rotate(offset, node->matrix);
    EmMatrix matrix = emitter->m_matrix;
    matrix *= node->matrix;
    node->position += offset;
    node->direction.Set(0.0f, 1.0f, 0.0f, 0.0f);
    node->direction = rotate(node->direction, matrix);
    if (emitter->m_flags & EmTraceEmitter::FLAG_CAMERA_FACING) faceCamera(emitter, 0, camera);

    EmVector toward = EmMathConst::vZero;
    if (camera) {
        toward = transform(camera->m_position, trace->m_inverse) - node->position;
        normalize(toward);
        toward = scale(toward, emitter->m_data->camera_offset);
    }
    node->edges[0] = node->position - scale(node->direction, emitter->m_data->node.width) + toward;
    node->edges[0].w = 1.0f;
    node->edges[1] = node->position + scale(node->direction, emitter->m_data->node.width) + toward;
    node->edges[1].w = 1.0f;
    const float* color = emitter->m_data->node.colors[0];
    node->colors[0].Set(color[0] > 0.0f ? color[0] : 0.0f, color[1] > 0.0f ? color[1] : 0.0f,
                        color[2] > 0.0f ? color[2] : 0.0f, color[3] > 0.0f ? color[3] : 0.0f);
    color = emitter->m_data->node.colors[1];
    node->colors[1].Set(color[0] > 0.0f ? color[0] : 0.0f, color[1] > 0.0f ? color[1] : 0.0f,
                        color[2] > 0.0f ? color[2] : 0.0f, color[3] > 0.0f ? color[3] : 0.0f);
    node->params.x = emitter->m_data->node.width;
    node->age = 0;
    node->previous_age = 0;
}

// Drops the newest node when it is almost where the one before it is.
int EmTraceEngine::mergeNewest(EmTraceEmitter* emitter) {
    if (!emitter || emitter->m_count < 2) return 0;
    int merged = 0;
    EmTraceNode* newest = emitter->GetNode(0);
    EmTraceNode* previous = emitter->GetNode(1);
    if (length(newest->position - previous->position) < 0.01f) {
        previous->Copy(*newest);
        if (--emitter->m_head < 0) emitter->m_head = emitter->m_capacity - 1;
        --emitter->m_count;
        emitter->m_spawn_time = emitter->m_time;
        merged = 1;
    }
    return merged;
}

void EmTraceEngine::calcTangent(EmTraceEmitter* emitter, int index) {
    if (emitter->m_count <= 1) return;
    EmTraceNode* nodes[3];
    for (int i = 0; i < 3; ++i) nodes[i] = emitter->GetNode(index - 1 + i);
    for (unsigned int i = 0; i < 2; ++i) {
        EmVector a = nodes[1]->edges[i] - nodes[0]->edges[i];
        EmVector b = nodes[2]->edges[i] - nodes[1]->edges[i];
        nodes[1]->tangents[i] = blendDirections(a, b);
    }
}

void EmTraceEngine::calcEndTangents(EmTraceEmitter* emitter) {
    if (emitter->m_count <= 1) return;
    if (!emitter->m_active && emitter->m_count == 2) return;
    {
        EmTraceNode* nodes[3] = {};
        for (int i = 0; i < 3; ++i) nodes[i] = emitter->GetNode(i);
        for (unsigned int i = 0; i < 2; ++i) {
            EmVector a = nodes[1]->edges[i] - nodes[0]->edges[i];
            if (nodes[2]) {
                a = blendDirections(a, nodes[1]->edges[i] - nodes[2]->edges[i]);
                if (lengthSquared(a) < 0.01f) a = nodes[1]->edges[i] - nodes[0]->edges[i];
            }
            nodes[0]->tangents[i] = a;
        }
    }
    {
        EmTraceNode* nodes[3] = {};
        for (int i = 0; i < 3; ++i) nodes[i] = emitter->GetNode(emitter->m_count - 3 + i);
        for (unsigned int i = 0; i < 2; ++i) {
            EmVector a = nodes[2]->edges[i] - nodes[1]->edges[i];
            if (nodes[0]) {
                a = blendDirections(a, nodes[0]->edges[i] - nodes[1]->edges[i]);
                if (lengthSquared(a) < 0.01f) a = nodes[2]->edges[i] - nodes[1]->edges[i];
            }
            nodes[2]->tangents[i] = a;
        }
    }
}

void EmTraceEngine::calcSides(EmTraceNode* node) {
    EmVector a = node->edges[0] - node->position;
    EmVector b = node->edges[1] - node->position;
    EmVector normal = cross(a, node->tangents[0]);
    node->sides[0] = a + normal;
    normalize(node->sides[0]);
    node->sides[1] = b + normal;
    normalize(node->sides[1]);
}

__forceinline void EmTraceSamplers::Apply(EmDrawContext* context, unsigned int slot, int with_material) const {
    if (with_material) {
        if (slot < TEXTURE_MAX && EmSamplerMemoryPool::m_pInstance) {
            const unsigned int sampler = material_samplers[slot];
            if (sampler != 0xffffffff)
                EmSamplerMemoryPool::m_pInstance->SetSampler(context, static_cast<GE::ShaderStage>(4), slot, sampler);
        }
    } else {
        if (slot < TEXTURE_MAX && EmSamplerMemoryPool::m_pInstance) {
            const unsigned int sampler = samplers[slot];
            if (sampler != 0xffffffff)
                EmSamplerMemoryPool::m_pInstance->SetSampler(context, static_cast<GE::ShaderStage>(4), slot, sampler);
        }
    }
}

void EmTraceEngine::setTextures(EmDrawContext* context, EmTraceEmitter* emitter) {
    const EmTextureContainer* textures = context->m_state.m_texture_container;
    const int material = (context->m_state.m_flags & EmDrawContext::FLAG_MATERIAL) &&
                         context->m_state.m_material_container ? 1 : 0;
    const EmTraceSamplers* samplers = emitter->m_samplers;
    for (short i = 0; i < emitter->m_data->texture_count; ++i) {
        const EMT_TEXTURE* texture = emitter->m_data->GetTexture(i);
        const unsigned int slot = i;
        const unsigned int index = texture->texture_index;
        if (index < textures->m_textures.m_count) {
            const EmTexture* t = textures->m_textures[index];
            if (t) t->SetTexture(context, slot);
        }
        samplers->Apply(context, slot, material);
    }
}

__declspec(noinline) const EMT_UV_KEY* EmTraceEngine::findUvKey(const EMT_UV_SEQUENCE* sequence, int* time) {
    if (sequence->key_count <= 0) return nullptr;
    if (sequence->length > 0) *time = wrapTime(*time, sequence->length);
    const EMT_UV_KEY* found = sequence->GetKey(0);
    for (int i = 0; i < sequence->key_count; ++i) {
        const EMT_UV_KEY* key = sequence->GetKey(i);
        if (static_cast<short>(*time >> 16) < key->frame) break;
        found = key;
    }
    return found;
}

__declspec(noinline) int EmTraceEngine::updateAge(EmTraceNode* node, const int* step, EmTraceEmitter* emitter) {
    node->previous_age = node->age;
    node->time += *step;
    if (emitter->m_active && (emitter->m_flags & EmTraceEmitter::FLAG_HOLD_AGE)) return 1;
    if (!emitter->m_active && (emitter->m_flags & EmTraceEmitter::FLAG_FADE_TOGETHER)) {
        const EmTraceNode* newest = emitter->GetNode(0);
        if (!newest) {
            node->age = emitter->m_data->node.life << 16;
            return 0;
        }
        if (node->age > newest->age) return 1;
        node->age = newest->age;
    }
    node->age += *step;
    return static_cast<short>(node->age >> 16) < emitter->m_data->node.life;
}

void EmTraceEngine::animate(EmVector* out, const EMT_ANIMATION* animation, const int* times) {
    for (int i = 0; i < animation->track_count; ++i) {
        const EMT_TRACK* track = animation->GetTrack(i);
        int time = times[track->clock];
        if (animation->flags & EMT_ANIMATION::FLAG_LOOP) {
            const int last = track->GetTimes()[track->key_count - 1];
            if (time > last << 16) time = wrapTime(time, last);
        }
        EmTraceKeySpan span = {};
        findKeys(&span, &time, track);
        const float* values = track->GetValues();
        const unsigned short component = track->component & 0xf;
        switch (track->component & 0xf0) {
        case EMT_TRACK::INTERPOLATION_STEP:
            (&out->x)[track->row * 4 + component] = values[span.first];
            break;
        case EMT_TRACK::INTERPOLATION_LINEAR: {
            float t = 0.0f;
            if (span.second_time - span.first_time) {
                t = EmTraceTimeToFloat(times[track->clock] - span.first_time) /
                    EmTraceTimeToFloat(span.second_time - span.first_time);
            }
            (&out->x)[track->row * 4 + component] = (1.0f - t) * values[span.first] + t * values[span.second];
            break;
        }
        }
    }
}

void EmTraceEngine::updateUv(EmTraceEmitter* emitter, const int* step) {
    if (!emitter->m_active && (emitter->m_flags & EmTraceEmitter::FLAG_STOP_UV)) return;
    if (!emitter->m_active || !(emitter->m_flags & EmTraceEmitter::FLAG_HOLD_UV)) emitter->m_uv_time += *step;
    const int count = emitter->m_data->texture_count < 2 ? emitter->m_data->texture_count : 2;
    for (int i = 0; i < count; ++i) {
        const EMT_TEXTURE* texture = emitter->m_data->GetTexture(i);
        float rect[4] = {0.0f, 0.0f, 1.0f, 1.0f};
        switch (texture->uv_mode) {
        case EMT_TEXTURE::UV_FIXED:
            memcpy(rect, texture->rect, sizeof(rect));
            break;
        case EMT_TEXTURE::UV_SCROLL:
            rect[0] = EmTraceTimeToFloat(emitter->m_uv_time) * texture->speed[0];
            rect[1] = EmTraceTimeToFloat(emitter->m_uv_time) * texture->speed[1];
            break;
        case EMT_TEXTURE::UV_SEQUENCE: {
            int time = emitter->m_uv_time;
            const EMT_UV_KEY* key = findUvKey(&texture->sequence, &time);
            if (key) {
                rect[0] = key->u;
                rect[1] = key->v;
                rect[2] = key->width;
                rect[3] = key->height;
            }
            break;
        }
        }
        if (!(emitter->m_flags & EmTraceEmitter::FLAG_UV_PER_NODE)) rect[3] /= emitter->m_count - 1;
        for (int j = 0; j < emitter->m_count; ++j) {
            EmTraceNode* node = emitter->GetNode(j);
            float* uv0 = &node->uvs[0].x + i * 2;
            float* uv1 = &node->uvs[1].x + i * 2;
            uv0[0] = rect[0];
            uv1[0] = rect[0] + rect[2];
            uv0[1] = uv1[1] = j * rect[3] + rect[1];
        }
    }
}

// Turns the cross section of a node so that the strip faces the camera.
void EmTraceEngine::faceCamera(EmTraceEmitter* emitter, int index, const EmCamera* camera) {
    if (!emitter || !camera || emitter->m_count < 2) return;
    EmTraceNode* nodes[3];
    for (int i = 0; i < 3; ++i) nodes[i] = emitter->GetNode(index - 1 + i);
    EmVector view = nodes[1]->position - camera->m_position;
    normalize(view);
    EmVector tangent;
    if (!nodes[0]) {
        tangent = nodes[2]->position - nodes[1]->position;
        if (isEqual(tangent, EmMathConst::vZero)) {
            tangent = nodes[2]->tangents[0];
            normalize(tangent);
        }
    } else if (!nodes[2]) {
        tangent = nodes[1]->position - nodes[0]->position;
        normalize(tangent);
    } else {
        tangent = blendDirections(nodes[1]->position - nodes[0]->position, nodes[2]->position - nodes[1]->position);
        normalize(tangent);
    }
    EmVector side = cross(tangent, view);
    if (isEqual(side, EmMathConst::vZero)) side = cross(camera->m_up, view);
    EmVector direction;
    if (emitter->m_flags & EmTraceEmitter::FLAG_MIRRORED) {
        direction.Set(side.x, side.y, side.z, side.w);
    } else {
        direction.Set(-side.x, -side.y, -side.z, -side.w);
    }
    nodes[1]->direction = direction;
    normalize(nodes[1]->direction);
}

// Binary search for the keys around a time.
__declspec(noinline) void EmTraceEngine::findKeys(EmTraceKeySpan* out, const int* time, const EMT_TRACK* track) {
    int low = 0;
    const short* times = track->GetTimes();
    const int frame = static_cast<short>(*time >> 16);
    const unsigned int count = track->key_count;
    const int last = count - 1;
    if (count < 2 || frame < times[0]) {
        out->first = 0;
        out->second = 0;
    } else if (frame >= times[last]) {
        out->first = last;
        out->second = last;
    } else {
        int high = count;
        out->first = last >> 1;
        int distance = times[out->first] - frame;
        while ((times[out->first + 1] - frame) * distance >= 0 && distance != 0) {
            if (distance < 0) {
                low = out->first + 1;
            } else {
                high = out->first;
            }
            out->first = ((high - low - 1) >> 1) + low;
            distance = times[out->first] - frame;
        }
        out->second = out->first + 1;
    }
    out->first_time = times[out->first] << 16;
    out->second_time = times[out->second] << 16;
}

void EmTraceEngine::applyVelocity(EmTraceNode* node, const EmTraceContext* context) {
    EmVector direction = context->element->values[0];
    EmVector params = context->element->values[1];
    normalize(direction);
    direction = scale(direction, params.x);
    if (context->element->animation->flags & EMT_ANIMATION::FLAG_BASE_SPACE) {
        direction = rotate(direction, context->base);
    } else {
        direction = rotate(direction, node->matrix);
    }
    node->position += scale(direction, context->seconds);
    node->position.w = 1.0f;
}

void EmTraceEngine::applyAcceleration(EmTraceNode* node, const EmTraceContext* context) {
    EmVector direction = context->element->values[0];
    EmVector params = context->element->values[1];
    normalize(direction);
    direction = scale(direction, params.x);
    if (context->element->animation->flags & EMT_ANIMATION::FLAG_BASE_SPACE) {
        direction = rotate(direction, context->base);
    } else {
        direction = rotate(direction, node->matrix);
    }
    node->position += scale(scale(scale(direction, context->seconds), context->seconds), 0.5f);
    node->position.w = 1.0f;
    node->velocity += scale(direction, context->seconds);
    node->velocity.w = 1.0f;
}

namespace {

// Strength toward or away from a point, falling off between two distances.
__forceinline EmVector pointForce(const EmTraceNode* node, const EmTraceContext* context) {
    EmVector center = context->element->values[0];
    EmVector params = context->element->values[1];
    if (context->element->animation->flags & EMT_ANIMATION::FLAG_BASE_SPACE) {
        center = rotate(center, context->base) + (context->base.Row(3) - context->origin);
    } else {
        center = rotate(center, node->matrix) + (node->matrix.Row(3) - context->origin);
    }
    EmVector direction = node->position - center;
    float range = params.z - params.y;
    float rate = 1.0f;
    if (range > 0.0f) rate = 1.0f - (length(direction) - params.y) / range;
    rate = clamp(rate, 0.0f, 1.0f);
    normalize(direction);
    return scale(direction, params.x * rate);
}

}  // namespace

void EmTraceEngine::applyPointVelocity(EmTraceNode* node, const EmTraceContext* context) {
    EmVector direction = pointForce(node, context);
    node->position += scale(direction, context->seconds);
    node->position.w = 1.0f;
}

void EmTraceEngine::applyPointAcceleration(EmTraceNode* node, const EmTraceContext* context) {
    EmVector direction = pointForce(node, context);
    node->position += scale(scale(scale(direction, context->seconds), context->seconds), 0.5f);
    node->position.w = 1.0f;
    node->velocity += scale(direction, context->seconds);
}

void EmTraceEngine::applyWave(EmTraceNode* node, const EmTraceContext* context) {
    EmVector direction = context->element->values[0];
    EmVector params = context->element->values[1];
    if (context->element->animation->flags & EMT_ANIMATION::FLAG_BASE_SPACE) {
        direction = rotate(direction, context->base);
    } else {
        direction = rotate(direction, node->matrix);
    }
    normalize(direction);
    direction = scale(direction, params.x);
    const EmTraceTime time = node->time;
    float now = sinf(EmTraceTimeToFloat(time) * params.y * kRadian);
    float before = sinf((EmTraceTimeToFloat(time) - context->step) * params.y * kRadian);
    node->position += scale(direction, now - before);
    node->position.w = 1.0f;
}

void EmTraceEngine::applyVortex(EmTraceNode* node, const EmTraceContext* context) {
    EmVector center = context->element->values[0];
    EmVector axis = context->element->values[1];
    EmVector params = context->element->values[2];
    if (context->element->animation->flags & EMT_ANIMATION::FLAG_BASE_SPACE) {
        center = rotate(center, context->base) + (context->base.Row(3) - context->origin);
        axis = rotate(axis, context->base);
    } else {
        center = rotate(center, node->matrix) + (node->matrix.Row(3) - context->origin);
        axis = rotate(axis, node->matrix);
    }
    normalize(axis);
    const float angle = params.y * context->step * kRadian;
    const float c = cosf(angle);
    const float s = sinf(angle);
    EmMatrix rotation;
    MatrixRotationAxis(&rotation, &axis, s, c);
    node->position = center + rotate(node->position - center, rotation);
    EmVector pull = node->position -
        scale(axis, node->position.y * axis.y + node->position.x * axis.x + node->position.z * axis.z);
    normalize(pull);
    pull = scale(pull, params.x);
    node->position += scale(pull, context->seconds);
    node->position.w = 1.0f;
}

void EmTraceEngine::clearResources() {
    if (!m_resources) return;
    for (EmTraceResourceMap::iterator it = m_resources->begin(); it != m_resources->end(); ++it) {
        releaseSamplers(&it->second);
        releaseResource(&it->second);
    }
    m_resources->clear();
}

void EmTraceEngine::createSamplers(EmTraceResource* resource, const EMT_HEADER* data) {
    if (!resource->samplers) return;
    for (short i = data->emitter_count - 1; i >= 0; --i) {
        const EMT_EMITTER* emitter = data->GetEmitter(i);
        if (!emitter) continue;
        EmTraceSamplers* samplers = m_samplers.Allocate();
        if (samplers) {
            samplers->Create(emitter, resource->materials);
            resource->samplers->push_front(samplers);
        }
    }
}

__forceinline void EmTraceSamplers::Release() {
    EmSamplerMemoryPool* pool = EmSamplerMemoryPool::m_pInstance;
    if (!pool) return;
    created = 0;
    for (unsigned int i = 0; i < TEXTURE_MAX; ++i) {
        if (material_samplers[i] != 0xffffffff) {
            pool->Remove(material_samplers[i]);
            material_samplers[i] = 0xffffffff;
        }
        if (samplers[i] != 0xffffffff) {
            pool->Remove(samplers[i]);
            samplers[i] = 0xffffffff;
        }
    }
}

EmTraceSamplers::~EmTraceSamplers() {
    Release();
}

void EmTraceEngine::releaseSamplers(EmTraceResource* resource) {
    if (!resource->samplers) return;
    for (EmTraceSamplersList::iterator it = resource->samplers->begin(); it != resource->samplers->end(); ++it) {
        EmTraceSamplers* samplers = *it;
        samplers->Release();
        m_samplers.Free(samplers);
    }
    resource->samplers->clear();
}

void EmTraceEngine::releaseResource(EmTraceResource* resource) {
    if (resource->samplers) {
        delete resource->samplers;
        resource->samplers = nullptr;
    }
    resource->type = 0;
    resource->materials = nullptr;
}

}  // namespace Eva
}  // namespace XG
