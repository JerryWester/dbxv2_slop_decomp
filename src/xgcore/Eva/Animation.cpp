#include "XG/Heap.h"
#include "Eva/Animation.h"
#include <cfloat>
#include <cstdint>
#include <math.h>
#include <string.h>

// A pose is allocated in one block behind its Animation object.
struct AnimationStorage {
    unsigned __int64 size;
};

inline void* operator new(unsigned __int64, AnimationStorage storage) noexcept {
    return xgHeapAlloc(storage.size, 16);
}
inline void operator delete(void* p, AnimationStorage) noexcept { xgHeapFree(p); }

namespace XG {
namespace Eva {

// Blend kernels (anonymous in the binary).
struct AnimationMergeParam {
    Animation* dst;          // 0x00
    const Animation* a;      // 0x08
    const Animation* b;      // 0x10
    float weight;            // 0x18
    unsigned int param;      // 0x1c
};

void animationLerp(const AnimationMergeParam* param);
void animationOverwrite(const AnimationMergeParam* param);
void animationAdd(const AnimationMergeParam* param);
unsigned __int64 sub_1800a0890(int type, const NodeHead& head, unsigned __int64 reserved);
AnimationSequencer* sub_1800a1590(const EAN_HEADER* header);

EmQuat* QuatMultiply(EmQuat* lhs, const EmQuat* rhs);
// GUESS: names.
void QuatSlerp(EmVector* out, const EmVector* from, const EmVector* to, float weight);  // sub_180037e80
void QuatToEuler(const EmQuat* q, float* x, float* y, float* z);                        // sub_180037bf0, radians
void QuatFromEuler(EmQuat* out, float x, float y, float z);
// Expands half floats, sub_180037a10.
void HalfToFloat(float* out, const unsigned short* in, unsigned int count);

// Vectors stored per node for each animation type; type 0 stores a Transform.
static inline unsigned int nodeVectorNum(int type) {
    const unsigned int vector_num[] = {3, 3, 4, 8};
    return vector_num[type];
}

static inline std::uintptr_t alignAddress(std::uintptr_t address, std::uintptr_t alignment) {
    return (address + alignment - 1) & ~(alignment - 1);
}

// ---- Animation ----

void Animation::SetParam(unsigned int param) { m_param = param; }

unsigned int Animation::GetNodeNum() const { return m_node_map->m_head->GetNodeNum(); }

const char* Animation::GetNodeName(unsigned int index) const { return m_node_map->m_head->GetNodeName(index); }

int Animation::FindNodeIndex(const char* name) const { return m_node_map->m_head->FindNodeIndex(name); }

int Animation::GetBaseNodeIndex() const { return m_node_map->m_head->GetBaseNodeIndex(); }

void Animation::SetBaseNodeIndex(int index) { m_node_map->m_head->SetBaseNodeIndex(index); }

const unsigned int& Animation::GetNodeFlag(unsigned int index) const { return m_node_flags[index]; }

int Animation::Lerp(const MergeSpec& spec) {
    const Animation* a = spec.a;
    const Animation* b = spec.b;
    float weight = spec.weight;
    unsigned int flags = spec.param;
    if (weight <= 0.0f) return Copy(a);
    if (weight >= 1.0f) return Copy(b);
    if (a && a->m_type == m_type && b && b->m_type == m_type && m_type == 0) {
        AnimationMergeParam param = {this, a, b, weight, flags};
        animationLerp(&param);
        return 1;
    }
    return 0;
}

int Animation::Lerp(const Animation* a, const Animation* b, float weight) { return Lerp(MergeSpec(a, b, weight, 0)); }

int Animation::Lerp(const Animation* src, float weight) { return Lerp(this, src, weight); }

int Animation::Overwrite(const MergeSpec& spec) {
    const Animation* a = spec.a;
    const Animation* b = spec.b;
    float weight = spec.weight;
    unsigned int flags = spec.param;
    if (weight <= 0.0f) return Copy(a);
    if (a && a->m_type == m_type && b && b->m_type == m_type && m_type == 0) {
        AnimationMergeParam param = {this, a, b, weight, flags};
        animationOverwrite(&param);
        return 1;
    }
    return 0;
}

int Animation::Overwrite(const Animation* a, const Animation* b, float weight) {
    return Overwrite(MergeSpec(a, b, weight, 0));
}

int Animation::Overwrite(const Animation* src, float weight) { return Overwrite(this, src, weight); }

int Animation::Add(const MergeSpec& spec) {
    const Animation* a = spec.a;
    const Animation* b = spec.b;
    float weight = spec.weight;
    unsigned int flags = spec.param;
    if (weight <= 0.0f) return Copy(a);
    if (a && a->m_type == m_type && b && b->m_type == m_type && m_type == 0) {
        AnimationMergeParam param = {this, a, b, weight, flags};
        animationAdd(&param);
        return 1;
    }
    return 0;
}

int Animation::Add(const Animation* a, const Animation* b, float weight) { return Add(MergeSpec(a, b, weight, 0)); }

int Animation::Add(const Animation* src, float weight) { return Add(this, src, weight); }

int Animation::Copy(const Animation* src) {
    if (this == src) return 1;
    if (!src || src->m_type != m_type) return 0;

    const unsigned __int64 node_size = nodeVectorNum(m_type) * sizeof(EmVector);
    const NodeHead* src_head = src->m_node_map->m_head;
    const INodeMap* map = sub_1800adbb0(m_node_map, *src_head);
    const unsigned int node_num = m_node_map->m_head->GetNodeNum();
    const unsigned int* src_flags = src->m_node_flags;
    const char* src_data = static_cast<const char*>(src->m_data);
    if (map->IsThrough()) {
        memcpy(m_node_flags, src_flags, sizeof(unsigned int) * node_num);
        memcpy(m_data, src_data, node_num * node_size);
    } else {
        char* data = static_cast<char*>(m_data);
        for (unsigned int i = 0; i < node_num; ++i, data += node_size) {
            const int index = map->Map(i);
            m_node_flags[i] = src_flags[index];
            memcpy(data, src_data + index * node_size, node_size);
        }
    }
    return 1;
}

Animation::Animation(int type, const NodeHead& head, unsigned __int64 reserved)
    : m_type(type), m_param(0), m_node_map(nullptr), m_node_flags(nullptr), m_data(nullptr) {
    std::uintptr_t address = reinterpret_cast<std::uintptr_t>(this);
    address += reserved ? reserved : sizeof(Animation);

    address = alignAddress(address, alignof(NodeMapManager));
    m_node_map = ::new (reinterpret_cast<void*>(address)) NodeMapManager(head);
    address += sub_1800add10(head);

    // Entry -1 of both arrays stands for the parent of a root node.
    const unsigned int node_num = m_node_map->m_head->GetNodeNum();
    address = alignAddress(address, alignof(unsigned int));
    m_node_flags = reinterpret_cast<unsigned int*>(address);
    const unsigned int count = node_num + 1;
    memset(m_node_flags, 0, sizeof(unsigned int) * count);
    ++m_node_flags;
    address += sizeof(unsigned int) * count;

    const unsigned int vector_num = nodeVectorNum(type);
    if (vector_num) {
        address = alignAddress(address, 16);
        m_data = reinterpret_cast<void*>(address);
        const unsigned __int64 node_size = vector_num * sizeof(EmVector);
        const unsigned __int64 size = node_size * count;
        if (type) {
            memset(m_data, 0, size);
        } else {
            Transform* transforms = static_cast<Transform*>(m_data);
            for (unsigned int i = 0; i < node_num + 1; ++i) {
                const Transform identity = {
                    EmMathConst::vW, reinterpret_cast<const EmVector&>(EmMathConst::qIdentity), EmMathConst::vOne};
                transforms[i] = identity;
            }
        }
        m_data = static_cast<char*>(m_data) + node_size;
        address += size;
    }
}

Animation::~Animation() {
    if (m_node_map) sub_1800a0510(m_node_map);
}

unsigned __int64 sub_1800a0890(int type, const NodeHead& head, unsigned __int64 reserved) {
    unsigned __int64 size = reserved ? reserved : sizeof(Animation);
    size = alignAddress(size, alignof(NodeMapManager)) + sub_1800add10(head);
    const unsigned int count = head.GetNodeNum() + 1;
    size = alignAddress(size, alignof(unsigned int)) + sizeof(unsigned int) * count;
    const unsigned int vector_num = nodeVectorNum(type);
    if (vector_num) size = alignAddress(size, 16) + vector_num * sizeof(EmVector) * count;
    return alignAddress(size, 16);
}

Animation* CreateAnimation(int type, const NodeHead& head) {
    return new (AnimationStorage{sub_1800a0890(type, head, 0)}) Animation(type, head, 0);
}

// Each kernel walks the nodes of dst and reads the matching nodes of a and b. A channel that only one
// of them animates falls back to the bind pose where a kernel needs both values.

void animationLerp(const AnimationMergeParam* param) {
    NodeMapManager* dst_map = param->dst->m_node_map;
    const NodeHead& a_head = *param->a->m_node_map->m_head;
    const NodeHead& b_head = *param->b->m_node_map->m_head;
    const INodeMap* a_map = sub_1800adbb0(dst_map, a_head);
    const INodeMap* b_map = sub_1800adbb0(dst_map, b_head);
    const unsigned int* a_flags = param->a->m_node_flags;
    const unsigned int* b_flags = param->b->m_node_flags;
    const Transform* a_bind = a_head.GetBindTransforms();
    const Transform* b_bind = b_head.GetBindTransforms();
    const Transform* a_data = static_cast<const Transform*>(param->a->m_data);
    const Transform* b_data = static_cast<const Transform*>(param->b->m_data);
    unsigned int* flags = param->dst->m_node_flags;
    Transform* data = static_cast<Transform*>(param->dst->m_data);
    const unsigned int node_num = param->dst->m_node_map->m_head->GetNodeNum();
    for (unsigned int i = 0; i < node_num; ++i, ++flags, ++data) {
        const int a_index = a_map->Map(i);
        const int b_index = b_map->Map(i);
        if (a_index >= 0 && b_index >= 0) {
            const unsigned int a_flag = a_flags[a_index];
            const unsigned int b_flag = b_flags[b_index];
            const unsigned int flag = b_flag | a_flag;
            const Transform& a_rest = a_bind[a_index];
            const Transform& b_rest = b_bind[b_index];
            const Transform& a_pose = a_data[a_index];
            const Transform& b_pose = b_data[b_index];
            if (flag & 1) {
                const EmVector& a = ((a_flag & 1) ? a_pose.translate : a_rest.translate);
                const EmVector& b = ((b_flag & 1) ? b_pose.translate : b_rest.translate);
                data->translate.v = _mm_add_ps(_mm_mul_ps(_mm_sub_ps(b.v, a.v), _mm_set1_ps(param->weight)), a.v);
            }
            if (flag & 2) {
                const EmVector& a = ((a_flag & 2) ? a_pose.rotate : a_rest.rotate);
                const EmVector& b = ((b_flag & 2) ? b_pose.rotate : b_rest.rotate);
                QuatSlerp(&data->rotate, &a, &b, param->weight);
            }
            if (flag & 4) {
                const EmVector& a = ((a_flag & 4) ? a_pose.scale : a_rest.scale);
                const EmVector& b = ((b_flag & 4) ? b_pose.scale : b_rest.scale);
                data->scale.v = _mm_add_ps(_mm_mul_ps(_mm_sub_ps(b.v, a.v), _mm_set1_ps(param->weight)), a.v);
            }
            *flags = flag;
        } else if (!(param->param & Animation::MergeSpec::PRESERVE_NODE_FLAG)) {
            *flags = 0;
        }
    }
}

void animationOverwrite(const AnimationMergeParam* param) {
    NodeMapManager* dst_map = param->dst->m_node_map;
    const NodeHead& a_head = *param->a->m_node_map->m_head;
    const NodeHead& b_head = *param->b->m_node_map->m_head;
    const INodeMap* a_map = sub_1800adbb0(dst_map, a_head);
    const INodeMap* b_map = sub_1800adbb0(dst_map, b_head);
    const unsigned int* a_flags = param->a->m_node_flags;
    const unsigned int* b_flags = param->b->m_node_flags;
    const Transform* a_bind = a_head.GetBindTransforms();
    const Transform* a_data = static_cast<const Transform*>(param->a->m_data);
    const Transform* b_data = static_cast<const Transform*>(param->b->m_data);
    unsigned int* flags = param->dst->m_node_flags;
    Transform* data = static_cast<Transform*>(param->dst->m_data);
    const unsigned int node_num = param->dst->m_node_map->m_head->GetNodeNum();
    for (unsigned int i = 0; i < node_num; ++i, ++flags, ++data) {
        const int a_index = a_map->Map(i);
        const int b_index = b_map->Map(i);
        if (a_index >= 0 && b_index >= 0) {
            const unsigned int a_flag = a_flags[a_index];
            const unsigned int b_flag = b_flags[b_index];
            const unsigned int flag = b_flag | a_flag;
            const Transform& a_rest = a_bind[a_index];
            const Transform& a_pose = a_data[a_index];
            const Transform& b = b_data[b_index];
            if (flag & 1) {
                const EmVector& a = ((a_flag & 1) ? a_pose.translate : a_rest.translate);
                if (b_flag & 1)
                    data->translate.v =
                        _mm_add_ps(_mm_mul_ps(_mm_sub_ps(b.translate.v, a.v), _mm_set1_ps(param->weight)), a.v);
                else
                    data->translate = a;
            }
            if (flag & 2) {
                const EmVector& a = ((a_flag & 2) ? a_pose.rotate : a_rest.rotate);
                if (b_flag & 2)
                    QuatSlerp(&data->rotate, &a, &b.rotate, param->weight);
                else
                    data->rotate = a;
            }
            if (flag & 4) {
                const EmVector& a = ((a_flag & 4) ? a_pose.scale : a_rest.scale);
                if (b_flag & 4)
                    data->scale.v =
                        _mm_add_ps(_mm_mul_ps(_mm_sub_ps(b.scale.v, a.v), _mm_set1_ps(param->weight)), a.v);
                else
                    data->scale = a;
            }
            *flags = flag;
        } else if (!(param->param & Animation::MergeSpec::PRESERVE_NODE_FLAG)) {
            *flags = 0;
        }
    }
}

void animationAdd(const AnimationMergeParam* param) {
    NodeMapManager* dst_map = param->dst->m_node_map;
    const NodeHead& a_head = *param->a->m_node_map->m_head;
    const NodeHead& b_head = *param->b->m_node_map->m_head;
    const INodeMap* a_map = sub_1800adbb0(dst_map, a_head);
    const INodeMap* b_map = sub_1800adbb0(dst_map, b_head);
    const unsigned int* a_flags = param->a->m_node_flags;
    const unsigned int* b_flags = param->b->m_node_flags;
    const Transform* a_bind = a_head.GetBindTransforms();
    const Transform* a_data = static_cast<const Transform*>(param->a->m_data);
    const Transform* b_data = static_cast<const Transform*>(param->b->m_data);
    unsigned int* flags = param->dst->m_node_flags;
    Transform* data = static_cast<Transform*>(param->dst->m_data);
    const unsigned int node_num = param->dst->m_node_map->m_head->GetNodeNum();
    for (unsigned int i = 0; i < node_num; ++i, ++flags, ++data) {
        const int a_index = a_map->Map(i);
        const int b_index = b_map->Map(i);
        if (a_index >= 0 && b_index >= 0) {
            const unsigned int a_flag = a_flags[a_index];
            const unsigned int b_flag = b_flags[b_index];
            const unsigned int flag = b_flag | a_flag;
            const Transform& a_rest = a_bind[a_index];
            const Transform& a_pose = a_data[a_index];
            const Transform& b = b_data[b_index];
            if (flag & 1) {
                const EmVector a = ((a_flag & 1) ? a_pose.translate : a_rest.translate);
                if (b_flag & 1)
                    data->translate.v = _mm_add_ps(a.v, _mm_mul_ps(_mm_set1_ps(param->weight), b.translate.v));
                else
                    data->translate = a;
            }
            if (flag & 2) {
                const EmVector& a = ((a_flag & 2) ? a_pose.rotate : a_rest.rotate);
                if (b_flag & 2) {
                    EmVector rotation = b.rotate;
                    EmVector target = *reinterpret_cast<EmVector*>(QuatMultiply(
                        reinterpret_cast<EmQuat*>(&rotation), reinterpret_cast<const EmQuat*>(&a)));
                    QuatSlerp(&data->rotate, &a, &target, param->weight);
                } else {
                    data->rotate = a;
                }
            }
            if (flag & 4) {
                const EmVector a = ((a_flag & 4) ? a_pose.scale : a_rest.scale);
                if (b_flag & 4)
                    data->scale.v = _mm_add_ps(a.v, _mm_mul_ps(_mm_set1_ps(param->weight), b.scale.v));
                else
                    data->scale = a;
            }
            *flags = flag;
        } else if (!(param->param & Animation::MergeSpec::PRESERVE_NODE_FLAG)) {
            *flags = 0;
        }
    }
}

// ---- AnimationSequencer ----

template <class T>
static inline const T* eanOffset(const void* base, unsigned int offset) {
    return offset ? reinterpret_cast<const T*>(static_cast<const char*>(base) + offset) : nullptr;
}

template <class T>
static inline const T* eanTableEntry(const void* base, unsigned int count, unsigned int table_offset,
                                     unsigned int index) {
    if (index >= count) return nullptr;
    const unsigned int* table = eanOffset<unsigned int>(base, table_offset);
    if (!table) return nullptr;
    return eanOffset<T>(base, table[index]);
}

static inline const EAN_ANIMATION* eanAnimation(const EAN_HEADER* header, unsigned int index) {
    if (!header) return nullptr;
    return eanTableEntry<EAN_ANIMATION>(header, header->animation_count, header->animation_offset, index);
}

// The skeleton embedded in an EAN file (same layout as in an ESK file).
struct EAN_SKELETON {
    unsigned short node_count;      // 0x00
    short base_node_index;          // 0x02
    unsigned int nodes_offset;      // 0x04
    unsigned int names_offset;      // 0x08
    unsigned int bind_offset;       // 0x0c
    unsigned int matrices_offset;   // 0x10
    unsigned int solvers_offset;    // 0x14
    unsigned int mirror_offset;     // 0x18
    unsigned int crc32;             // 0x1c
    unsigned int adler32;           // 0x20
};

// GUESS: name. Node names and bind pose read straight from an EAN file.
class EanNodeHead : public NodeHead {
public:
    explicit EanNodeHead(const EAN_SKELETON* skeleton)
        : m_skeleton(skeleton), m_base_node_index(skeleton->base_node_index) {}
    virtual ~EanNodeHead() = default;
    // The caller owns this placement storage.
    static void operator delete(void*) {}
    void Release() override { delete this; }

    unsigned int GetNodeNum() const override;
    const char* GetNodeName(unsigned int index) const override;
    int GetBaseNodeIndex() const override { return m_base_node_index; }
    void SetBaseNodeIndex(int index) override;
    const Transform* GetBindTransforms() const override;
    unsigned int GetCRC32() const override { return m_skeleton->crc32; }
    unsigned int GetAdler32() const override;
    unsigned long long GetAlignment() const override;
    unsigned long long GetSize() const override;
    NodeHead* Clone(void* storage) const override;

private:
    const EAN_SKELETON* m_skeleton;  // 0x08
    int m_base_node_index;           // 0x10
};

unsigned int EanNodeHead::GetNodeNum() const { return m_skeleton->node_count; }

const char* EanNodeHead::GetNodeName(unsigned int index) const {
    return eanTableEntry<char>(m_skeleton, m_skeleton->node_count, m_skeleton->names_offset, index);
}

void EanNodeHead::SetBaseNodeIndex(int index) { m_base_node_index = index; }

const Transform* EanNodeHead::GetBindTransforms() const {
    return eanOffset<Transform>(m_skeleton, m_skeleton->bind_offset);
}

unsigned int EanNodeHead::GetAdler32() const { return m_skeleton->adler32; }

unsigned long long EanNodeHead::GetAlignment() const { return alignof(EanNodeHead); }

unsigned long long EanNodeHead::GetSize() const { return sizeof(EanNodeHead); }

NodeHead* EanNodeHead::Clone(void* storage) const {
    return ::new (storage) EanNodeHead(m_skeleton);
}

AnimationSequencer::AnimationSequencer(const EAN_HEADER* header)
    : Animation(header->type, EanNodeHead(eanOffset<EAN_SKELETON>(header, header->skeleton_offset)),
                sizeof(AnimationSequencer)),
      m_header(header), m_animation_num(header->animation_count), m_id((unsigned int)-1), m_animation(nullptr),
      m_end_frame(0.0f), m_frame(0.0f), m_loop(0), m_mirror(0) {}

AnimationSequencer::~AnimationSequencer() {}

AnimationSequencer* sub_1800a1590(const EAN_HEADER* header) {
    if (!header) return nullptr;
    unsigned __int64 size = 0;
    if (const EAN_SKELETON* skeleton = eanOffset<EAN_SKELETON>(header, header->skeleton_offset)) {
        size = sub_1800a0890(header->type, EanNodeHead(skeleton), sizeof(AnimationSequencer));
        size = alignAddress(size, 16);
    }
    return new (AnimationStorage{size}) AnimationSequencer(header);
}

int AnimationSequencer::IsMirrored() const { return m_mirror; }

int AnimationSequencer::IsLooped() const { return m_loop; }

float AnimationSequencer::GetFrame() const { return m_frame; }

void AnimationSequencer::AddFrame(float delta) { SetFrame(m_frame + delta); }

AnimationSequencer* CreateAnimationSequencer(const EAN_HEADER* header) { return sub_1800a1590(header); }

const char* AnimationSequencer::GetAnimationName(unsigned int index) const {
    const EAN_HEADER* header = m_header;
    if (!header) return nullptr;
    return eanTableEntry<char>(header, header->animation_count, header->name_offset, index);
}

unsigned int AnimationSequencer::GetAnimationFrameNum(unsigned int index) const {
    const EAN_ANIMATION* animation = eanAnimation(m_header, index);
    if (!animation) return 0;
    return animation->frame_count;
}

void AnimationSequencer::SetId(unsigned int id) {
    if (m_id == id) return;
    const EAN_ANIMATION* animation = eanAnimation(m_header, id);
    m_animation = animation;
    if (animation) {
        m_id = id;
        m_end_frame = (float)(animation->frame_count - 1);
        m_param = animation->param;
    } else {
        m_id = (unsigned int)-1;
        m_end_frame = 0.0f;
        m_param = 0;
    }
    m_frame = 0.0f;
}

void AnimationSequencer::SetFrame(float frame) {
    if (frame == m_frame) return;
    float end = m_end_frame;
    if (end > 0.0f) {
        m_frame = frame;
        if (m_loop) {
            m_frame = fmodf(frame, end);
            if (m_frame < 0.0f) m_frame += end;
        } else if (frame < 0.0f) {
            m_frame = 0.0f;
        } else if (frame > end) {
            m_frame = end;
        }
    }
}

// Single-track sampling -------------------------------------------------------

// The key at or before a frame, and the distance to the next key.
struct EanKey {
    unsigned int index;   // 0x00
    unsigned int frame;   // 0x04  in: wanted frame, out: the key's frame
    unsigned int length;  // 0x08  0 for the last key
};

template <class T>
void findEanKey(EanKey* key, const void* data, unsigned int key_count) {
    const T* frames = static_cast<const T*>(data);
    const int frame = key->frame;
    const int count = key_count;
    if (count == 1) {
        key->index = 0;
        key->frame = frames[0];
        key->length = 0;
        return;
    }
    int low = 0;
    int high = count;
    const int last = count - 1;
    int middle = last >> 1;
    int before = (int)frames[middle] - frame;
    int after = (int)frames[middle + 1] - frame;
    while (before * after >= 0) {
        if (before == 0) break;
        if (before < 0)
            low = middle + 1;
        else
            high = middle;
        if (low == high) break;
        middle = low + ((high - low - 1) >> 1);
        before = (int)frames[middle] - frame;
        after = (int)frames[middle + 1] - frame;
    }
    key->index = middle;
    const unsigned int start = frames[middle];
    key->frame = start;
    key->length = middle < last ? frames[middle + 1] - start : 0;
}

// One key of a track, by stored format T: unsigned char (four integers), unsigned short (four
// half floats) and float (an EmVector). The emission order of the byte versions, after the
// evaluators and around findEanKey<T>, shows they are the generic template; the other two are
// ordinary functions ahead of the dispatchers, so explicit specialisations.
template <class T>
void getEanValue(EmVector* out, const EAN_TRACK* track, unsigned int index) {
    const T* values = eanOffset<T>(track, track->value_offset);
    const size_t base = index * 4;
    out->x = values[base + 0];
    out->y = values[base + 1];
    out->z = values[base + 2];
    out->w = values[base + 3];
}

template <>
void getEanValue<unsigned short>(EmVector* out, const EAN_TRACK* track, unsigned int index) {
    const unsigned short* values = eanOffset<unsigned short>(track, track->value_offset);
    HalfToFloat(&out->x, &values[index * 4], 4);
}

template <>
void getEanValue<float>(EmVector* out, const EAN_TRACK* track, unsigned int index) {
    const EmVector* values = eanOffset<EmVector>(track, track->value_offset);
    *out = values[index];
}

template <class T>
void lerpEanValue(EmVector* out, const EAN_TRACK* track, unsigned int index, float weight) {
    const T* values = eanOffset<T>(track, track->value_offset);
    const size_t base = index * 4;
    out->x = (values[base + 4] - values[base + 0]) * weight + values[base + 0];
    out->y = (values[base + 5] - values[base + 1]) * weight + values[base + 1];
    out->z = (values[base + 6] - values[base + 2]) * weight + values[base + 2];
    out->w = (values[base + 7] - values[base + 3]) * weight + values[base + 3];
}

template <>
void lerpEanValue<unsigned short>(EmVector* out, const EAN_TRACK* track, unsigned int index, float weight) {
    const unsigned short* values = eanOffset<unsigned short>(track, track->value_offset);
    EmVector keys[2];
    HalfToFloat(&keys[0].x, &values[index * 4], 8);
    out->v = _mm_add_ps(_mm_mul_ps(_mm_sub_ps(keys[1].v, keys[0].v), _mm_set1_ps(weight)), keys[0].v);
}

template <>
void lerpEanValue<float>(EmVector* out, const EAN_TRACK* track, unsigned int index, float weight) {
    const EmVector* values = eanOffset<EmVector>(track, track->value_offset);
    const EmVector* key = &values[index];
    out->v = _mm_add_ps(_mm_mul_ps(_mm_sub_ps(key[1].v, key[0].v), _mm_set1_ps(weight)), key[0].v);
}

typedef void (*EanFindKeyFunc)(EanKey* key, const void* frames, unsigned int key_count);
typedef void (*EanGetValueFunc)(EmVector* out, const EAN_TRACK* track, unsigned int index);
typedef void (*EanLerpValueFunc)(EmVector* out, const EAN_TRACK* track, unsigned int index, float weight);

static inline const EAN_NODE* eanNode(const EAN_ANIMATION* animation, unsigned int i) {
    return eanTableEntry<EAN_NODE>(animation, animation->node_count, animation->node_offset, i);
}

static inline const EAN_TRACK* eanTrack(const EAN_NODE* node, unsigned int i) {
    return eanTableEntry<EAN_TRACK>(node, node->track_count, node->track_offset, i);
}

// How one node's channels change when the pose is mirrored, and the node that receives them.
struct EanMirror {
    unsigned int translate_x : 5;    // 0x00  nonzero: negate
    unsigned int translate_y : 5;
    unsigned int translate_z : 5;
    unsigned int : 1;
    unsigned int rotate_x : 5;       // 0 = keep, 1 = -angle, 2 = pi - angle, 3 = -pi - angle
    unsigned int rotate_y : 5;
    unsigned int rotate_z : 5;
    unsigned int : 1;
    short node_index;                // 0x04  negative: the node itself
    unsigned short unk06;
};

struct EanSkeletonParam {
    const EAN_ANIMATION* animation;  // 0x00
    float frame;                     // 0x08
    unsigned int node_num;           // 0x0c
    unsigned int* node_flags;        // 0x10
    Transform* data;                 // 0x18
    const EanMirror* mirror;         // 0x20  one per node, null unless the pose is mirrored
};

struct EanValueParam {
    const EAN_ANIMATION* animation;  // 0x00
    float frame;                     // 0x08
    unsigned int component_num;      // 0x0c
    unsigned int node_num;           // 0x10
    unsigned int* node_flags;        // 0x18
    EmVector* data;                  // 0x20
};

typedef void (*EanSkeletonFunc)(const EanSkeletonParam* param);
typedef void (*EanValueFunc)(const EanValueParam* param);

// One evaluator per value format; the skeletal table repeats them for mirrored poses.
struct EanSkeletonFuncTable {
    EanSkeletonFunc func[6];
};

struct EanValueFuncTable {
    EanValueFunc func[3];
};

// Track evaluators ------------------------------------------------------------

static inline bool isSameVector(const EmVector& a, const EmVector& b) {
    return a.x == b.x && a.y == b.y && a.z == b.z && a.w == b.w;
}

template <class T>
void slerpEanValue(EmVector* out, const EAN_TRACK* track, unsigned int index, float weight) {
    const T* values = eanOffset<T>(track, track->value_offset);
    const size_t base = index * 4;
    const float x0 = values[base + 0];
    const float x1 = values[base + 4];
    const float y0 = values[base + 1];
    const float y1 = values[base + 5];
    const float z0 = values[base + 2];
    const float z1 = values[base + 6];
    const float w0 = values[base + 3];
    const float w1 = values[base + 7];
    EmVector keys[2];
    keys[0].x = x0;
    keys[1].x = x1;
    keys[0].y = y0;
    keys[1].y = y1;
    keys[0].z = z0;
    keys[1].z = z1;
    keys[0].w = w0;
    keys[1].w = w1;
    if (isSameVector(keys[0], keys[1]))
        *out = keys[0];
    else
        QuatSlerp(out, &keys[0], &keys[1], weight);
}

template <>
void slerpEanValue<unsigned short>(EmVector* out, const EAN_TRACK* track, unsigned int index, float weight) {
    const unsigned short* values = eanOffset<unsigned short>(track, track->value_offset);
    const unsigned short* key = &values[index * 4];
    if (key[0] == key[4] && key[1] == key[5] && key[2] == key[6] && key[3] == key[7]) {
        HalfToFloat(&out->x, key, 4);
    } else {
        EmVector keys[2];
        HalfToFloat(&keys[0].x, key, 8);
        QuatSlerp(out, &keys[0], &keys[1], weight);
    }
}

template <>
void slerpEanValue<float>(EmVector* out, const EAN_TRACK* track, unsigned int index, float weight) {
    const EmVector* keys = &eanOffset<EmVector>(track, track->value_offset)[index];
    if (isSameVector(keys[0], keys[1]))
        *out = keys[0];
    else
        QuatSlerp(out, &keys[0], &keys[1], weight);
}

enum EanComponent {
    kEanComponent_Translate = 0,
    kEanComponent_Rotate = 1,
    kEanComponent_Scale = 2,
    kEanComponent_Euler = 4,  // a rotation stored as three angles
};

static inline void mirrorAngle(unsigned int mode, float* angle) {
    switch (mode) {
    case 1: *angle = -*angle; break;
    case 2: *angle = 3.1415927f - *angle; break;
    case 3: *angle = -3.1415927f - *angle; break;
    }
}

struct EanFirstKey {
    static unsigned int GetIndex(const EAN_TRACK*) { return 0; }
};

struct EanLastKey {
    static unsigned int GetIndex(const EAN_TRACK* track) { return track->key_count - 1; }
};

// Poses at the first or last key of every track.
template <class Key, class T>
void evaluateEanPose(const EanSkeletonParam* param) {
    memset(param->node_flags, 0, sizeof(unsigned int) * param->node_num);
    const unsigned int node_count = param->animation->node_count;
    for (unsigned int i = 0; i < node_count; ++i) {
        const EAN_NODE* node = eanNode(param->animation, i);
        unsigned int* flags = &param->node_flags[node->index];
        Transform& pose = param->data[node->index];
        const unsigned int track_count = node->track_count;
        for (unsigned int j = 0; j < track_count; ++j) {
            const EAN_TRACK* track = eanTrack(node, j);
            *flags |= 1 << track->component;
            const unsigned int key = Key::GetIndex(track);
            switch (track->component) {
            case kEanComponent_Translate: getEanValue<T>(&pose.translate, track, key); break;
            case kEanComponent_Rotate: getEanValue<T>(&pose.rotate, track, key); break;
            case kEanComponent_Scale: getEanValue<T>(&pose.scale, track, key); break;
            case kEanComponent_Euler: {
                EmVector angles;
                getEanValue<T>(&angles, track, key);
                QuatFromEuler(reinterpret_cast<EmQuat*>(&pose.rotate), angles.x, angles.y, angles.z);
                break;
            }
            }
        }
    }
}

template <class Key, class T>
void evaluateEanPoseMirrored(const EanSkeletonParam* param) {
    memset(param->node_flags, 0, sizeof(unsigned int) * param->node_num);
    const unsigned int node_count = param->animation->node_count;
    for (unsigned int i = 0; i < node_count; ++i) {
        const EAN_NODE* node = eanNode(param->animation, i);
        const EanMirror* mirror = &param->mirror[node->index];
        const unsigned int node_index = mirror->node_index >= 0 ? mirror->node_index : node->index;
        unsigned int* flags = &param->node_flags[node_index];
        Transform& pose = param->data[node_index];
        const unsigned int track_count = node->track_count;
        for (unsigned int j = 0; j < track_count; ++j) {
            const EAN_TRACK* track = eanTrack(node, j);
            *flags |= 1 << track->component;
            const unsigned int key = Key::GetIndex(track);
            switch (track->component) {
            case kEanComponent_Translate:
                getEanValue<T>(&pose.translate, track, key);
                if (mirror->translate_x) pose.translate.x = -pose.translate.x;
                if (mirror->translate_y) pose.translate.y = -pose.translate.y;
                if (mirror->translate_z) pose.translate.z = -pose.translate.z;
                break;
            case kEanComponent_Rotate: {
                getEanValue<T>(&pose.rotate, track, key);
                EmVector angles;
                QuatToEuler(reinterpret_cast<const EmQuat*>(&pose.rotate), &angles.x, &angles.y, &angles.z);
                mirrorAngle(mirror->rotate_x, &angles.x);
                mirrorAngle(mirror->rotate_y, &angles.y);
                mirrorAngle(mirror->rotate_z, &angles.z);
                QuatFromEuler(reinterpret_cast<EmQuat*>(&pose.rotate), angles.x, angles.y, angles.z);
                break;
            }
            case kEanComponent_Scale: getEanValue<T>(&pose.scale, track, key); break;
            case kEanComponent_Euler: {
                EmVector angles;
                getEanValue<T>(&angles, track, key);
                mirrorAngle(mirror->rotate_x, &angles.x);
                mirrorAngle(mirror->rotate_y, &angles.y);
                mirrorAngle(mirror->rotate_z, &angles.z);
                QuatFromEuler(reinterpret_cast<EmQuat*>(&pose.rotate), angles.x, angles.y, angles.z);
                break;
            }
            }
        }
    }
}

static inline EanFindKeyFunc eanFindKeyFunc(const EAN_ANIMATION* animation) {
    const EanFindKeyFunc find[] = {findEanKey<unsigned char>, findEanKey<unsigned short>, findEanKey<unsigned int>};
    return find[animation->frame_format];
}

// Whether a key is the wanted frame, and how far the frame is towards the next key otherwise.
static inline float absFloat(float value) {
    float result = value;
    *reinterpret_cast<unsigned int*>(&result) &= 0x7fffffff;
    return result;
}
static inline bool isSameFrame(float a, float b) { return absFloat(a - b) < FLT_EPSILON; }
static inline bool isOnKey(const EanKey& key, float frame) { return isSameFrame((float)key.frame, frame); }
static inline float keyWeight(const EanKey& key, float frame) { return (frame - key.frame) / key.length; }

template <class T>
static inline void sampleEanValue(EmVector* out, const EAN_TRACK* track, const EanKey& key, float frame) {
    if (isOnKey(key, frame))
        getEanValue<T>(out, track, key.index);
    else
        lerpEanValue<T>(out, track, key.index, keyWeight(key, frame));
}

template <class T>
static inline void sampleEanRotate(EmVector* out, const EAN_TRACK* track, const EanKey& key, float frame) {
    if (isOnKey(key, frame))
        getEanValue<T>(out, track, key.index);
    else
        slerpEanValue<T>(out, track, key.index, keyWeight(key, frame));
}

static inline void lerpEanQuat(EmVector* out, const EmVector& to, float weight) {
    out->v = _mm_add_ps(_mm_mul_ps(_mm_sub_ps(to.v, out->v), _mm_set1_ps(weight)), out->v);
}

// Poses between two keys.
template <class T>
void sampleEanPose(const EanSkeletonParam* param) {
    const EanFindKeyFunc find = eanFindKeyFunc(param->animation);
    const unsigned int frame = (unsigned int)param->frame;
    memset(param->node_flags, 0, sizeof(unsigned int) * param->node_num);
    const unsigned int node_count = param->animation->node_count;
    for (unsigned int i = 0; i < node_count; ++i) {
        const EAN_NODE* node = eanNode(param->animation, i);
        unsigned int* flags = &param->node_flags[node->index];
        Transform& pose = param->data[node->index];
        const unsigned int track_count = node->track_count;
        for (unsigned int j = 0; j < track_count; ++j) {
            const EAN_TRACK* track = eanTrack(node, j);
            *flags |= 1 << track->component;
            EanKey key;
            key.index = (unsigned int)-1;
            key.frame = frame;
            find(&key, eanOffset<char>(track, track->frame_offset), track->key_count);
            const int index = key.index;
            if (index < 0) continue;
            switch (track->component) {
            case kEanComponent_Translate: {
                const float key_frame = (float)key.frame;
                const float time = param->frame;
                if (isSameFrame(key_frame, time))
                    getEanValue<T>(&pose.translate, track, index);
                else
                    lerpEanValue<T>(&pose.translate, track, index, (time - key_frame) / key.length);
                break;
            }
            case kEanComponent_Rotate: {
                const float key_frame = (float)key.frame;
                const float time = param->frame;
                if (isSameFrame(key_frame, time))
                    getEanValue<T>(&pose.rotate, track, index);
                else
                    slerpEanValue<T>(&pose.rotate, track, index, (time - key_frame) / key.length);
                break;
            }
            case kEanComponent_Scale: {
                const float key_frame = (float)key.frame;
                const float time = param->frame;
                if (isSameFrame(key_frame, time))
                    getEanValue<T>(&pose.scale, track, index);
                else
                    lerpEanValue<T>(&pose.scale, track, index, (time - key_frame) / key.length);
                break;
            }
            case kEanComponent_Euler: {
                EmVector angles;
                getEanValue<T>(&angles, track, index);
                QuatFromEuler(reinterpret_cast<EmQuat*>(&pose.rotate), angles.x, angles.y, angles.z);
                const float key_frame = (float)key.frame;
                const float time = param->frame;
                if (!isSameFrame(key_frame, time)) {
                    const unsigned int next_index = index + 1;
                    EmVector next;
                    getEanValue<T>(&angles, track, next_index);
                    QuatFromEuler(reinterpret_cast<EmQuat*>(&next), angles.x, angles.y, angles.z);
                    lerpEanQuat(&pose.rotate, next, (time - key_frame) / key.length);
                }
                break;
            }
            }
        }
    }
}

template <class T>
void sampleEanPoseMirrored(const EanSkeletonParam* param) {
    const EanFindKeyFunc find = eanFindKeyFunc(param->animation);
    const unsigned int frame = (unsigned int)param->frame;
    memset(param->node_flags, 0, sizeof(unsigned int) * param->node_num);
    const unsigned int node_count = param->animation->node_count;
    for (unsigned int i = 0; i < node_count; ++i) {
        const EAN_NODE* node = eanNode(param->animation, i);
        const EanMirror* mirror = &param->mirror[node->index];
        const unsigned int node_index = mirror->node_index >= 0 ? mirror->node_index : node->index;
        unsigned int* flags = &param->node_flags[node_index];
        Transform& pose = param->data[node_index];
        const unsigned int track_count = node->track_count;
        for (unsigned int j = 0; j < track_count; ++j) {
            const EAN_TRACK* track = eanTrack(node, j);
            *flags |= 1 << track->component;
            EanKey key;
            key.index = (unsigned int)-1;
            key.frame = frame;
            find(&key, eanOffset<char>(track, track->frame_offset), track->key_count);
            const int index = key.index;
            if (index < 0) continue;
            switch (track->component) {
            case kEanComponent_Translate: {
                const float key_frame = (float)key.frame;
                const float time = param->frame;
                if (isSameFrame(key_frame, time))
                    getEanValue<T>(&pose.translate, track, index);
                else
                    lerpEanValue<T>(&pose.translate, track, index, (time - key_frame) / key.length);
                if (mirror->translate_x) pose.translate.x = -pose.translate.x;
                if (mirror->translate_y) pose.translate.y = -pose.translate.y;
                if (mirror->translate_z) pose.translate.z = -pose.translate.z;
                break;
            }
            case kEanComponent_Rotate: {
                const float key_frame = (float)key.frame;
                const float time = param->frame;
                if (isSameFrame(key_frame, time))
                    getEanValue<T>(&pose.rotate, track, index);
                else
                    slerpEanValue<T>(&pose.rotate, track, index, (time - key_frame) / key.length);
                EmVector angles;
                QuatToEuler(reinterpret_cast<const EmQuat*>(&pose.rotate), &angles.x, &angles.y, &angles.z);
                mirrorAngle(mirror->rotate_x, &angles.x);
                mirrorAngle(mirror->rotate_y, &angles.y);
                mirrorAngle(mirror->rotate_z, &angles.z);
                QuatFromEuler(reinterpret_cast<EmQuat*>(&pose.rotate), angles.x, angles.y, angles.z);
                break;
            }
            case kEanComponent_Scale: {
                const float key_frame = (float)key.frame;
                const float time = param->frame;
                if (isSameFrame(key_frame, time))
                    getEanValue<T>(&pose.scale, track, index);
                else
                    lerpEanValue<T>(&pose.scale, track, index, (time - key_frame) / key.length);
                break;
            }
            case kEanComponent_Euler: {
                EmVector angles;
                getEanValue<T>(&angles, track, index);
                mirrorAngle(mirror->rotate_x, &angles.x);
                mirrorAngle(mirror->rotate_y, &angles.y);
                mirrorAngle(mirror->rotate_z, &angles.z);
                QuatFromEuler(reinterpret_cast<EmQuat*>(&pose.rotate), angles.x, angles.y, angles.z);
                const float key_frame = (float)key.frame;
                const float time = param->frame;
                if (!isSameFrame(key_frame, time)) {
                    const unsigned int next_index = index + 1;
                    EmVector next;
                    getEanValue<T>(&angles, track, next_index);
                    mirrorAngle(mirror->rotate_x, &angles.x);
                    mirrorAngle(mirror->rotate_y, &angles.y);
                    mirrorAngle(mirror->rotate_z, &angles.z);
                    QuatFromEuler(reinterpret_cast<EmQuat*>(&next), angles.x, angles.y, angles.z);
                    lerpEanQuat(&pose.rotate, next, (time - key_frame) / key.length);
                }
                break;
            }
            }
        }
    }
}

// Plain values, component_num vectors per node.
template <class Key, class T>
void evaluateEanValues(const EanValueParam* param) {
    memset(param->node_flags, 0, sizeof(unsigned int) * param->node_num);
    const unsigned int node_count = param->animation->node_count;
    for (unsigned int i = 0; i < node_count; ++i) {
        const EAN_NODE* node = eanNode(param->animation, i);
        unsigned int* flags = &param->node_flags[node->index];
        EmVector* data = &param->data[node->index * param->component_num];
        const unsigned int track_count = node->track_count;
        for (unsigned int j = 0; j < track_count; ++j) {
            const EAN_TRACK* track = eanTrack(node, j);
            *flags |= 1 << track->component;
            getEanValue<T>(&data[track->component], track, Key::GetIndex(track));
        }
    }
}

template <class T>
void sampleEanValues(const EanValueParam* param) {
    const EanFindKeyFunc find = eanFindKeyFunc(param->animation);
    const unsigned int frame = (unsigned int)param->frame;
    memset(param->node_flags, 0, sizeof(unsigned int) * param->node_num);
    const unsigned int node_count = param->animation->node_count;
    for (unsigned int i = 0; i < node_count; ++i) {
        const EAN_NODE* node = eanNode(param->animation, i);
        unsigned int* flags = &param->node_flags[node->index];
        EmVector* data = &param->data[node->index * param->component_num];
        const unsigned int track_count = node->track_count;
        for (unsigned int j = 0; j < track_count; ++j) {
            const EAN_TRACK* track = eanTrack(node, j);
            *flags |= 1 << track->component;
            EanKey key;
            key.index = (unsigned int)-1;
            key.frame = frame;
            find(&key, eanOffset<char>(track, track->frame_offset), track->key_count);
            if ((int)key.index < 0) continue;
            sampleEanValue<T>(&data[track->component], track, key, param->frame);
        }
    }
}

// The second half of each table mirrors the pose.
void sub_1800a0bb0(const EanSkeletonParam* param) {
    const unsigned int frame = (unsigned int)param->frame;
    if (frame == 0) {
        const EanSkeletonFuncTable table = {{
            evaluateEanPose<EanFirstKey, unsigned char>,
            evaluateEanPose<EanFirstKey, unsigned short>,
            evaluateEanPose<EanFirstKey, float>,
            evaluateEanPoseMirrored<EanFirstKey, unsigned char>,
            evaluateEanPoseMirrored<EanFirstKey, unsigned short>,
            evaluateEanPoseMirrored<EanFirstKey, float>,
        }};
        table.func[param->animation->value_format + (param->mirror ? 3 : 0)](param);
    } else if (frame >= param->animation->frame_count - 1) {
        const EanSkeletonFuncTable table = {{
            evaluateEanPose<EanLastKey, unsigned char>,
            evaluateEanPose<EanLastKey, unsigned short>,
            evaluateEanPose<EanLastKey, float>,
            evaluateEanPoseMirrored<EanLastKey, unsigned char>,
            evaluateEanPoseMirrored<EanLastKey, unsigned short>,
            evaluateEanPoseMirrored<EanLastKey, float>,
        }};
        table.func[param->animation->value_format + (param->mirror ? 3 : 0)](param);
    } else {
        const EanSkeletonFuncTable table = {{
            sampleEanPose<unsigned char>,
            sampleEanPose<unsigned short>,
            sampleEanPose<float>,
            sampleEanPoseMirrored<unsigned char>,
            sampleEanPoseMirrored<unsigned short>,
            sampleEanPoseMirrored<float>,
        }};
        table.func[param->animation->value_format + (param->mirror ? 3 : 0)](param);
    }
}

void sub_1800a0d20(const EanValueParam* param) {
    const unsigned int frame = (unsigned int)param->frame;
    if (frame == 0) {
        const EanValueFuncTable table = {{
            evaluateEanValues<EanFirstKey, unsigned char>,
            evaluateEanValues<EanFirstKey, unsigned short>,
            evaluateEanValues<EanFirstKey, float>,
        }};
        table.func[param->animation->value_format](param);
    } else if (frame >= param->animation->frame_count - 1) {
        const EanValueFuncTable table = {{
            evaluateEanValues<EanLastKey, unsigned char>,
            evaluateEanValues<EanLastKey, unsigned short>,
            evaluateEanValues<EanLastKey, float>,
        }};
        table.func[param->animation->value_format](param);
    } else {
        const EanValueFuncTable table = {{
            sampleEanValues<unsigned char>,
            sampleEanValues<unsigned short>,
            sampleEanValues<float>,
        }};
        table.func[param->animation->value_format](param);
    }
}

static inline void evaluateValues(const EAN_ANIMATION* animation, float frame, unsigned int component_num,
                                  unsigned int node_num, unsigned int* node_flags, EmVector* data) {
    EanValueParam param = {animation, frame, component_num, node_num, node_flags, data};
    sub_1800a0d20(&param);
}

static inline void evaluateSkeleton(const EAN_ANIMATION* animation, float frame, unsigned int node_num,
                                    unsigned int* node_flags, Transform* data, const EanMirror* mirror) {
    EanSkeletonParam param = {animation, frame, node_num, node_flags, data, mirror};
    sub_1800a0bb0(&param);
}

int AnimationSequencer::Calculate() {
    if (!m_animation) return 0;
    if (m_type) {
        if (!m_header) return 0;
        evaluateValues(m_animation, m_frame, m_header->component_count, m_node_map->m_head->GetNodeNum(),
                       m_node_flags, static_cast<EmVector*>(m_data));
        return 1;
    }
    const EanMirror* mirror = nullptr;
    if (m_mirror) {
        if (!m_header) return 0;
        const EAN_SKELETON* skeleton = eanOffset<EAN_SKELETON>(m_header, m_header->skeleton_offset);
        if (!skeleton) return 0;
        mirror = eanOffset<EanMirror>(skeleton, skeleton->mirror_offset);
        if (!mirror) return 0;
    }
    evaluateSkeleton(m_animation, m_frame, m_node_map->m_head->GetNodeNum(), m_node_flags,
                     static_cast<Transform*>(m_data), mirror);
    return 1;
}

// Both position queries use the first track of a node, and only if it is a translation.

int AnimationSequencer::CalcNodeEndPosition(unsigned int index, EmVector& out) const {
    out = EmMathConst::vW;
    const EAN_ANIMATION* animation = m_animation;
    if (!animation || m_type) return 0;
    const unsigned int node_count = animation->node_count;
    for (unsigned int i = 0; i < node_count; ++i) {
        const EAN_NODE* node = eanNode(animation, i);
        if (node->index < index || node->index > index) continue;
        const EAN_TRACK* track = eanTrack(node, 0);
        if (track->component == 0) {
            const EanGetValueFunc get[] = {getEanValue<unsigned char>, getEanValue<unsigned short>,
                getEanValue<float>};
            get[animation->value_format](&out, track, track->key_count - 1);
            break;
        }
    }
    return 1;
}

int AnimationSequencer::CalcNodeCurrentPosition(unsigned int index, EmVector& out) const {
    out = EmMathConst::vW;
    const EAN_ANIMATION* animation = m_animation;
    if (!animation || m_type) return 0;
    const EanFindKeyFunc find[] = {findEanKey<unsigned char>, findEanKey<unsigned short>, findEanKey<unsigned int>};
    const unsigned int node_count = animation->node_count;
    for (unsigned int i = 0; i < node_count; ++i) {
        const EAN_NODE* node = eanNode(animation, i);
        if (node->index < index || node->index > index) continue;
        const EAN_TRACK* track = eanTrack(node, 0);
        if (track->component == 0) {
            const unsigned int frame = (unsigned int)m_frame;
            EanKey key;
            key.index = (unsigned int)-1;
            key.frame = frame;
            find[animation->frame_format](&key, eanOffset<char>(track, track->frame_offset), track->key_count);
            if (key.frame == frame) {
                const EanGetValueFunc get[] = {getEanValue<unsigned char>, getEanValue<unsigned short>,
                    getEanValue<float>};
                get[m_animation->value_format](&out, track, key.index);
            } else {
                const EanLerpValueFunc lerp[] = {lerpEanValue<unsigned char>, lerpEanValue<unsigned short>,
                    lerpEanValue<float>};
                lerp[m_animation->value_format](&out, track, key.index, (m_frame - key.frame) / key.length);
            }
            break;
        }
    }
    return 1;
}

}  // namespace Eva
}  // namespace XG
