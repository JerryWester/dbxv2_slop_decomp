#pragma once
#include "XG/Api.h"
#include "Eva/Skeleton.h"

namespace XG {
namespace Eva {

struct EAN_HEADER {
    unsigned char unk00[0x11];
    unsigned char unk11;            // 0x11
    unsigned short animation_count; // 0x12
    unsigned int skeleton_offset;   // 0x14
    unsigned int animation_offset;  // 0x18  table of offsets to EAN_ANIMATION
    unsigned int name_offset;       // 0x1c  table of offsets to names
};

struct EAN_ANIMATION {
    unsigned short param;           // 0x00
    unsigned char unk02;
    unsigned char interpolation;    // 0x03
    unsigned int frame_count;       // 0x04
    unsigned int node_count;        // 0x08
    unsigned int node_offset;       // 0x0c
};

// Per-node pose buffer that can be blended with others of the same type.
class XGCORE_API Animation {
public:
    struct XGCORE_API MergeSpec {
        MergeSpec() : a(nullptr), b(nullptr), weight(0.0f), param(0) {}
        MergeSpec(const Animation* a_, const Animation* b_, float weight_, unsigned int param_)
            : param(param_), weight(weight_), a(a_), b(b_) {}

        const Animation* a;    // 0x00
        const Animation* b;    // 0x08
        float weight;          // 0x10
        unsigned int param;    // 0x14
    };

    virtual ~Animation();

    void SetParam(unsigned int param);
    unsigned int GetNodeNum() const;
    const char* GetNodeName(unsigned int index) const;
    int FindNodeIndex(const char* name) const;
    int GetBaseNodeIndex() const;
    void SetBaseNodeIndex(int index);
    const unsigned int& GetNodeFlag(unsigned int index) const;

    int Copy(const Animation* src);
    int Lerp(const MergeSpec& spec);
    int Lerp(const Animation* src, float weight);
    int Lerp(const Animation* a, const Animation* b, float weight);
    int Overwrite(const MergeSpec& spec);
    int Overwrite(const Animation* src, float weight);
    int Overwrite(const Animation* a, const Animation* b, float weight);
    int Add(const MergeSpec& spec);
    int Add(const Animation* src, float weight);
    int Add(const Animation* a, const Animation* b, float weight);

    int m_type;                       // 0x08
    unsigned int m_param;             // 0x0c
    NodeMapManager* m_node_map;       // 0x10
    unsigned int* m_node_flags;       // 0x18
    void* m_data;                     // 0x20
};

class XGCORE_API AnimationSequencer : public Animation {
public:
    virtual ~AnimationSequencer();

    void SetId(unsigned int id);
    void SetFrame(float frame);
    void AddFrame(float delta);
    float GetFrame() const;
    int IsLooped() const;
    int IsMirrored() const;
    const char* GetAnimationName(unsigned int index) const;
    unsigned int GetAnimationFrameNum(unsigned int index) const;
    int Calculate();

    const EAN_HEADER* m_header;           // 0x28
    unsigned int m_unk30;
    unsigned int m_id;                    // 0x34
    const EAN_ANIMATION* m_animation;     // 0x38
    float m_end_frame;                    // 0x40
    float m_frame;                        // 0x44
    int m_loop;                           // 0x48
    int m_mirror;                         // 0x4c
};

XGCORE_API AnimationSequencer* CreateAnimationSequencer(const EAN_HEADER* header);

}  // namespace Eva
}  // namespace XG
