#include "Eva/Animation.h"
#include <math.h>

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

void animationLerp(AnimationMergeParam* param);       // sub_18009fbb0
void animationOverwrite(AnimationMergeParam* param);  // sub_18009fe30
void animationAdd(AnimationMergeParam* param);
AnimationSequencer* createAnimationSequencer(const EAN_HEADER* header);  // sub_1800a1590

// ---- Animation ----

void Animation::SetParam(unsigned int param) { m_param = param; }

unsigned int Animation::GetNodeNum() const { return m_node_map->m_head->GetNodeNum(); }

const char* Animation::GetNodeName(unsigned int index) const { return m_node_map->m_head->GetNodeName(index); }

int Animation::FindNodeIndex(const char* name) const { return m_node_map->m_head->FindNodeIndex(name); }

int Animation::GetBaseNodeIndex() const { return m_node_map->m_head->GetBaseNodeIndex(); }

void Animation::SetBaseNodeIndex(int index) { m_node_map->m_head->SetBaseNodeIndex(index); }

const unsigned int& Animation::GetNodeFlag(unsigned int index) const { return m_node_flags[index]; }

static __forceinline int lerpAnimation(Animation* self, const Animation::MergeSpec& spec) {
    const Animation* a = spec.a;
    const Animation* b = spec.b;
    float weight = spec.weight;
    unsigned int flags = spec.param;
    if (weight <= 0.0f) return self->Copy(a);
    if (weight >= 1.0f) return self->Copy(b);
    if (a && a->m_type == self->m_type && b && b->m_type == self->m_type && self->m_type == 0) {
        AnimationMergeParam param = {self, a, b, weight, flags};
        animationLerp(&param);
        return 1;
    }
    return 0;
}

int Animation::Lerp(const MergeSpec& spec) { return lerpAnimation(this, spec); }

int Animation::Lerp(const Animation* a, const Animation* b, float weight) { return Lerp(MergeSpec(a, b, weight, 0)); }

int Animation::Lerp(const Animation* src, float weight) { return Lerp(this, src, weight); }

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

int AnimationSequencer::IsMirrored() const { return m_mirror; }

int AnimationSequencer::IsLooped() const { return m_loop; }

float AnimationSequencer::GetFrame() const { return m_frame; }

void AnimationSequencer::AddFrame(float delta) { SetFrame(m_frame + delta); }

AnimationSequencer* CreateAnimationSequencer(const EAN_HEADER* header) { return createAnimationSequencer(header); }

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

}  // namespace Eva
}  // namespace XG
