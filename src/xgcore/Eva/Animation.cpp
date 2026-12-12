#include "XG/Heap.h"
#include "Eva/Animation.h"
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
// GUESS: interpolates two rotations.
void sub_180037e80(EmVector* out, const EmVector* from, const EmVector* to, float weight);
// GUESS: expands half floats.
void sub_180037a10(float* out, const unsigned short* in, unsigned int count);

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
                sub_180037e80(&data->rotate, &a, &b, param->weight);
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
                    sub_180037e80(&data->rotate, &a, &b.rotate, param->weight);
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
                    sub_180037e80(&data->rotate, &a, &target, param->weight);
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

// Evaluators ----------------------------------------------------------------

struct EanSkeletonParam {
    const EAN_ANIMATION* animation;  // 0x00
    float frame;                     // 0x08
    unsigned int node_num;           // 0x0c
    unsigned int* node_flags;        // 0x10
    Transform* data;                 // 0x18
    const void* mirror;              // 0x20  null unless the pose is mirrored
};

struct EanValueParam {
    const EAN_ANIMATION* animation;  // 0x00
    float frame;                     // 0x08
    unsigned int component_num;      // 0x0c
    unsigned int node_num;           // 0x10
    unsigned int* node_flags;        // 0x18
    void* data;                      // 0x20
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

// First frame, last frame and in-between evaluators for each value format.
void sub_1800a1640(const EanSkeletonParam* param);
void sub_1800a1900(const EanSkeletonParam* param);
void sub_1800a1b00(const EanSkeletonParam* param);
void sub_1800a1ce0(const EanSkeletonParam* param);
void sub_1800a21f0(const EanSkeletonParam* param);
void sub_1800a26c0(const EanSkeletonParam* param);
void sub_1800a2b50(const EanSkeletonParam* param);
void sub_1800a2e60(const EanSkeletonParam* param);
void sub_1800a3080(const EanSkeletonParam* param);
void sub_1800a32a0(const EanSkeletonParam* param);
void sub_1800a3840(const EanSkeletonParam* param);
void sub_1800a3d40(const EanSkeletonParam* param);
void sub_1800a4200(const EanSkeletonParam* param);
void sub_1800a4930(const EanSkeletonParam* param);
void sub_1800a4f10(const EanSkeletonParam* param);
void sub_1800a5490(const EanSkeletonParam* param);
void sub_1800a5ed0(const EanSkeletonParam* param);
void sub_1800a6800(const EanSkeletonParam* param);
void sub_1800a70b0(const EanValueParam* param);
void sub_1800a7230(const EanValueParam* param);
void sub_1800a7380(const EanValueParam* param);
void sub_1800a74b0(const EanValueParam* param);
void sub_1800a7650(const EanValueParam* param);
void sub_1800a77c0(const EanValueParam* param);
void sub_1800a7900(const EanValueParam* param);
void sub_1800a7be0(const EanValueParam* param);
void sub_1800a7ee0(const EanValueParam* param);

// The second half of each table mirrors the pose.
void sub_1800a0bb0(const EanSkeletonParam* param) {
    const unsigned int frame = (unsigned int)param->frame;
    if (frame == 0) {
        const EanSkeletonFuncTable table = {{sub_1800a1640, sub_1800a1900, sub_1800a1b00, sub_1800a1ce0, sub_1800a21f0, sub_1800a26c0}};
        table.func[param->animation->value_format + (param->mirror ? 3 : 0)](param);
    } else if (frame >= param->animation->frame_count - 1) {
        const EanSkeletonFuncTable table = {{sub_1800a2b50, sub_1800a2e60, sub_1800a3080, sub_1800a32a0, sub_1800a3840, sub_1800a3d40}};
        table.func[param->animation->value_format + (param->mirror ? 3 : 0)](param);
    } else {
        const EanSkeletonFuncTable table = {{sub_1800a4200, sub_1800a4930, sub_1800a4f10, sub_1800a5490, sub_1800a5ed0, sub_1800a6800}};
        table.func[param->animation->value_format + (param->mirror ? 3 : 0)](param);
    }
}

void sub_1800a0d20(const EanValueParam* param) {
    const unsigned int frame = (unsigned int)param->frame;
    if (frame == 0) {
        const EanValueFuncTable table = {{sub_1800a70b0, sub_1800a7230, sub_1800a7380}};
        table.func[param->animation->value_format](param);
    } else if (frame >= param->animation->frame_count - 1) {
        const EanValueFuncTable table = {{sub_1800a74b0, sub_1800a7650, sub_1800a77c0}};
        table.func[param->animation->value_format](param);
    } else {
        const EanValueFuncTable table = {{sub_1800a7900, sub_1800a7be0, sub_1800a7ee0}};
        table.func[param->animation->value_format](param);
    }
}

static inline void evaluateValues(const EAN_ANIMATION* animation, float frame, unsigned int component_num,
                                  unsigned int node_num, unsigned int* node_flags, void* data) {
    EanValueParam param = {animation, frame, component_num, node_num, node_flags, data};
    sub_1800a0d20(&param);
}

static inline void evaluateSkeleton(const EAN_ANIMATION* animation, float frame, unsigned int node_num,
                                    unsigned int* node_flags, Transform* data, const void* mirror) {
    EanSkeletonParam param = {animation, frame, node_num, node_flags, data, mirror};
    sub_1800a0bb0(&param);
}

int AnimationSequencer::Calculate() {
    if (!m_animation) return 0;
    if (m_type) {
        if (!m_header) return 0;
        evaluateValues(m_animation, m_frame, m_header->component_count, m_node_map->m_head->GetNodeNum(),
                       m_node_flags, m_data);
        return 1;
    }
    const void* mirror = nullptr;
    if (m_mirror) {
        if (!m_header) return 0;
        const EAN_SKELETON* skeleton = eanOffset<EAN_SKELETON>(m_header, m_header->skeleton_offset);
        if (!skeleton) return 0;
        mirror = eanOffset<char>(skeleton, skeleton->mirror_offset);
        if (!mirror) return 0;
    }
    evaluateSkeleton(m_animation, m_frame, m_node_map->m_head->GetNodeNum(), m_node_flags,
                     static_cast<Transform*>(m_data), mirror);
    return 1;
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

void getEanValueByte(EmVector* out, const EAN_TRACK* track, unsigned int index) {
    const unsigned char* values = eanOffset<unsigned char>(track, track->value_offset);
    const unsigned char* key = &values[index * 4];
    out->x = key[0];
    out->y = key[1];
    out->z = key[2];
    out->w = key[3];
}

void getEanValueHalf(EmVector* out, const EAN_TRACK* track, unsigned int index) {
    const unsigned short* values = eanOffset<unsigned short>(track, track->value_offset);
    sub_180037a10(&out->x, &values[index * 4], 4);
}

void getEanValueFloat(EmVector* out, const EAN_TRACK* track, unsigned int index) {
    const EmVector* values = eanOffset<EmVector>(track, track->value_offset);
    *out = values[index];
}

void lerpEanValueByte(EmVector* out, const EAN_TRACK* track, unsigned int index, float weight) {
    const unsigned char* values = eanOffset<unsigned char>(track, track->value_offset);
    const unsigned char* key = &values[index * 4];
    out->x = (key[4] - key[0]) * weight + key[0];
    out->y = (key[5] - key[1]) * weight + key[1];
    out->z = (key[6] - key[2]) * weight + key[2];
    out->w = (key[7] - key[3]) * weight + key[3];
}

void lerpEanValueHalf(EmVector* out, const EAN_TRACK* track, unsigned int index, float weight) {
    const unsigned short* values = eanOffset<unsigned short>(track, track->value_offset);
    EmVector keys[2];
    sub_180037a10(&keys[0].x, &values[index * 4], 8);
    out->v = _mm_add_ps(_mm_mul_ps(_mm_sub_ps(keys[1].v, keys[0].v), _mm_set1_ps(weight)), keys[0].v);
}

void lerpEanValueFloat(EmVector* out, const EAN_TRACK* track, unsigned int index, float weight) {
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
            const EanGetValueFunc get[] = {getEanValueByte, getEanValueHalf, getEanValueFloat};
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
                const EanGetValueFunc get[] = {getEanValueByte, getEanValueHalf, getEanValueFloat};
                get[m_animation->value_format](&out, track, key.index);
            } else {
                const EanLerpValueFunc lerp[] = {lerpEanValueByte, lerpEanValueHalf, lerpEanValueFloat};
                lerp[m_animation->value_format](&out, track, key.index, (m_frame - key.frame) / key.length);
            }
            break;
        }
    }
    return 1;
}

}  // namespace Eva
}  // namespace XG
