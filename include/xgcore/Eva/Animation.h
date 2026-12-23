#pragma once
#include "XG/Api.h"
#include "Eva/Skeleton.h"
#include "XG/NonCopyable.h"

namespace XG {
namespace Eva {

struct EAN_HEADER {
    unsigned char unk00[0x10];
    unsigned char type;             // 0x10  Animation::m_type
    unsigned char component_count;  // 0x11  values per node of a non-skeletal animation
    unsigned short animation_count; // 0x12
    unsigned int skeleton_offset;   // 0x14
    unsigned int animation_offset;  // 0x18  table of offsets to EAN_ANIMATION
    unsigned int name_offset;       // 0x1c  table of offsets to names
};

struct EAN_ANIMATION {
    unsigned short param;           // 0x00
    unsigned char frame_format;     // 0x02  key frame numbers: 0 = u8, 1 = u16, 2 = u32
    unsigned char value_format;     // 0x03  key values: 0 = u8, 1 = half, 2 = float
    unsigned int frame_count;       // 0x04
    unsigned int node_count;        // 0x08
    unsigned int node_offset;       // 0x0c  table of offsets to EAN_NODE
};

struct EAN_NODE {
    unsigned short index;           // 0x00
    unsigned short track_count;     // 0x02
    unsigned int track_offset;      // 0x04  table of offsets to EAN_TRACK
};

struct EAN_TRACK {
    unsigned char component;        // 0x00  0 = translation
    unsigned char unk01[3];
    unsigned int key_count;         // 0x04
    unsigned int frame_offset;      // 0x08  key frame numbers
    unsigned int value_offset;      // 0x0c  four values per key
};

// Per-node pose buffer that can be blended with others of the same type.
class XGCORE_API Animation : public NonCopyable<Animation> {
    Animation& operator=(const Animation&) = delete;  // not exported

public:
    struct XGCORE_API MergeSpec {
#ifdef XGCORE_EXPORTS
        static const unsigned int PRESERVE_NODE_FLAG = 1;

        MergeSpec() : a(nullptr), b(nullptr), weight(0.0f), param(0) {}
        MergeSpec(const Animation* a_, const Animation* b_, float weight_, unsigned int param_)
            : param(param_), weight(weight_), a(a_), b(b_) {}
#else
        // DBXV2.exe imports all three.
        static const unsigned int PRESERVE_NODE_FLAG;

        MergeSpec();
        MergeSpec(const Animation* a_, const Animation* b_, float weight_, unsigned int param_);
#endif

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

    void* GetNodeValues();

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

protected:
    // reserved: bytes of the derived object ahead of the pose storage, 0 for a plain Animation.
    Animation(int type, const NodeHead& head, unsigned __int64 reserved);

    friend XGCORE_API Animation* CreateAnimation(int type, const NodeHead& head);
};

class XGCORE_API AnimationSequencer : public Animation {
public:
    virtual ~AnimationSequencer();

    void SetId(unsigned int id);
    void SetFrame(float frame);
    void AddFrame(float delta);
    float GetFrame() const;
    float GetFrameNum() const;
    const EAN_HEADER* GetResource() const;
    unsigned int GetId() const;
    int IsLooped() const;
    void IsLooped(int loop);
    int IsMirrored() const;
    unsigned int GetAnimationNum() const;
    const char* GetAnimationName(unsigned int index) const;
    unsigned int GetAnimationFrameNum(unsigned int index) const;
    int Calculate();
    int CalcNodeEndPosition(unsigned int index, EmVector& out) const;
    int CalcNodeCurrentPosition(unsigned int index, EmVector& out) const;

    const EAN_HEADER* m_header;           // 0x28
    unsigned int m_animation_num;         // 0x30
    unsigned int m_id;                    // 0x34
    const EAN_ANIMATION* m_animation;     // 0x38
    float m_end_frame;                    // 0x40
    float m_frame;                        // 0x44
    int m_loop;                           // 0x48
    int m_mirror;                         // 0x4c

protected:
    explicit AnimationSequencer(const EAN_HEADER* header);

    friend AnimationSequencer* sub_1800a1590(const EAN_HEADER* header);
};

XGCORE_API Animation* CreateAnimation(int type, const NodeHead& head);
XGCORE_API AnimationSequencer* CreateAnimationSequencer(const EAN_HEADER* header);

}  // namespace Eva
}  // namespace XG
