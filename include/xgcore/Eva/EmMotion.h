#pragma once
#include "XG/Api.h"
#include "Eva/EmMath.h"

namespace XG {
namespace Eva {

// Skeleton block of an EMO/EMA file. All names are GUESSES.
struct EMO_NODE_HEAD {
    short node_count;            // 0x00
    short node_group_count;      // 0x02
    short solver_count;          // 0x04
    unsigned char unk06[2];
    unsigned int node_offset;    // 0x08
    unsigned int node_name_table_offset;  // 0x0c  node name offsets from this header
    unsigned int node_group_offset;       // 0x10  EmNodeGroup table
    unsigned int node_group_name_table_offset;  // 0x14
    unsigned int name_offset;    // 0x18
    unsigned int palette_offset; // 0x1c  inverse bind matrices, 0 if none
    unsigned int solver_offset;  // 0x20  first EMO_SOLVER_HEAD
    unsigned char unk24[0x12];
    short base_node_index;       // 0x36
    unsigned int crc32;          // 0x38
    unsigned int crc32_2;        // 0x3c

    // GUESS: like EMO_MODEL_GROUP_HEAD::GetName, takes the table the caller looked up.
    const unsigned int* GetNodeNameTable() const {
        return reinterpret_cast<const unsigned int*>(reinterpret_cast<const char*>(this) + node_name_table_offset);
    }
    const char* GetNodeName(int index, const unsigned int* table) const {
        if (!table) table = GetNodeNameTable();
        return reinterpret_cast<const char*>(this) + table[index];
    }
};

// EMA file header. All names are GUESSES.
struct EMA_HEADER {
    char signature[4];                   // 0x00  "#EMA"
    unsigned short byte_order;           // 0x04  0xfffe
    unsigned short motion_table_offset;  // 0x06  u32 offsets of each EmMotionInfo
    unsigned char unk08[4];
    int skeleton_offset;                 // 0x0c  EMO_NODE_HEAD, 0 if none
    unsigned short motion_count;         // 0x10
    unsigned short value_count;          // 0x12  components per value (motion buffer stride - 1)
};

enum EmResult : int;

enum EMA_MOTIONTYPE {
    EMA_MOTIONTYPE_NODE = 0,
    EMA_MOTIONTYPE_CAMERA = 1,
    EMA_MOTIONTYPE_LIGHT = 2,
};

// Length-prefixed name in the EMA string block.
struct EmMotionName {
    unsigned char unk00[10];
    unsigned char length;  // 0x0a
    char str[1];           // 0x0b
};

// One animated property of a motion: the frames of its keys follow the header.
// GUESS: names.
struct EmMotionTrack {
    enum {
        FLAG_AXIS = 0x03,         // which of x, y, z and w
        FLAG_RELATIVE = 0x10,
        FLAG_WIDE_FRAME = 0x20,   // frames are shorts, not bytes
        FLAG_WIDE_INDEX = 0x40,   // the value indices are ints, not shorts
    };

    template <class Frame>
    const Frame* GetFrames() const { return reinterpret_cast<const Frame*>(this + 1); }
    // For every key the index of its value; the top two bits are the number of
    // tangents behind it.
    template <class Index>
    const Index* GetIndices() const {
        return reinterpret_cast<const Index*>(reinterpret_cast<const char*>(this) + index_offset);
    }

    short value_index;            // 0x00  node, or 0
    unsigned char component;      // 0x02
    unsigned char flags;          // 0x03  bits 2-3: interpolation method
    unsigned short key_count;     // 0x04
    unsigned short index_offset;  // 0x06  from this struct
};

// The two keys around a frame. GUESS: names.
struct EmMotionKeyPair {
    int index[2];             // 0x00
    unsigned short frame[2];  // 0x08
};

// One motion in an EMA file.
struct EmMotionInfo {
    unsigned short frame_count;  // 0x00
    unsigned short track_count;  // 0x02
    unsigned char unk04[4];
    unsigned char kind;          // 0x08  1: camera, 2: light
    unsigned char param;         // 0x09  light type for kind 2
    unsigned char flags;         // 0x0a  1: the values are half floats
    unsigned char unk0b;
    unsigned int name_offset;    // 0x0c  EmMotionName, from this struct
    int value_offset;            // 0x10  the values of all tracks, from this struct
    unsigned int track_offsets[1];  // 0x14  EmMotionTrack, from this struct

    const EmMotionName* GetName() const {
        return reinterpret_cast<const EmMotionName*>(reinterpret_cast<const char*>(this) + name_offset);
    }
    template <class Value>
    const Value* GetValues() const {
        return reinterpret_cast<const Value*>(reinterpret_cast<const char*>(this) + value_offset);
    }
    const EmMotionTrack* GetTrack(int index) const {
        return reinterpret_cast<const EmMotionTrack*>(reinterpret_cast<const char*>(this) + track_offsets[index]);
    }
};

// One evaluated value. Which fields are valid is in flags.
struct EmMotionValue {
    unsigned int flags;      // 0x00  bit n: component n set, bit 16+n: n is relative
    int valid;               // 0x04
    unsigned char unk08[8];
    EmVector v0;             // 0x10  camera position / light position
    EmVector v1;             // 0x20  camera interest / light direction
    union {
        EmColor color;       // 0x30  light colour
        struct {
            float roll;      // 0x30  camera roll, degrees
            float fov_y;     // 0x34  camera FOV, degrees
        };
    };
    float f[4];              // 0x40  light attenuation range and cone angles
};

// One interpolated segment of a track, for the current frame.
struct EmFunctionCurve {
    EmVector p0;               // 0x00  value at t0
    EmVector m0;               // 0x10  tangent at t0
    EmVector t0;               // 0x20
    EmVector p1;               // 0x30  value at t1
    EmVector m1;               // 0x40  tangent at t1
    EmVector t1;               // 0x50
    float frame;               // 0x60  only read from the first curve
    short value_index;         // 0x64
    unsigned char component;   // 0x66
    unsigned char flags;       // 0x67  0x10: relative
    unsigned char unk68[8];
};

// GUESS: name. A 16 bit float.
struct EmHalf {
    unsigned short bits;
};

template <class T>
struct EmMotionValueContainer {
    T* data;      // 0x00  16-byte aligned, follows the header
    int count;    // 0x08
    int stride;   // 0x0c  in 16-byte units
    int use_heap; // 0x10  0: placed in caller storage

    // sub_180036d50 for EmMotionValue. LTCG dropped the unused name/line/file
    // arguments at the target's call sites.
    static EmMotionValueContainer* Instantiate(const char* name, int line, const char* file, int count,
                                               int stride, void* heap);
};

// Per-node mirror rule (the table at m_node_names). Each 5-bit field picks
// how one component mirrors; mirror is the partner node, or -1 for none.
struct EmMirrorEntry {
    unsigned int bits;       // 0x00  rotation x/y/z modes in bits 0/5/10, position x/y/z flips in 16/21/26
    short mirror;            // 0x04
    unsigned char unk06[2];
};

// Node group entry of an EMO skeleton: count node indices at offset.
struct EmNodeGroup {
    short count;             // 0x00
    unsigned char unk02[2];
    unsigned int offset;     // 0x04  short node indices, from this entry
};

// Per-group merge weight.
struct EmMergeGroupWeight {
    int group;               // 0x00
    float weight;            // 0x04
};

// Merge parameters. GUESS: names; Merge(src, weight, flags) fills the rest
// with defaults.
struct EmMergeDesc {
    EmVector offset;         // 0x00  added to the source base translation; defaults to vW
    EmVector v10;            // 0x10  defaults to EmMathConst::vW
    const EmMergeGroupWeight* groups;  // 0x20  used with flags & 2
    int group_count;         // 0x28
    float weight;            // 0x2c  0..1, weight of the source
    unsigned int flags;      // 0x30  2: per group, 4/8/0x10: keep own x/y/z, 0x20: see setup
};

class IEmNodeMap;

// Built by Merge for merge(). GUESS: names.
struct EmMergeSetup {
    EmVector v00;                                    // 0x00  desc->v10
    EmVector base;                                   // 0x10  blended base translation
    EmVector dst_base;                               // 0x20
    EmVector src_base;                               // 0x30
    EmMotionValueContainer<struct EmMotionValue>* dst;  // 0x40
    EmMotionValueContainer<struct EmMotionValue>* src;  // 0x48
    const void* src_nodes;                           // 0x50
    const IEmNodeMap* node_map;                      // 0x58
    const short* nodes;                              // 0x60  group node list, or null for all
    int node_count;                                  // 0x68
    float weight;                                    // 0x6c  weight of the destination
    int base_node;                                   // 0x70
    int src_base_node;                               // 0x74
    int unk78;                                       // 0x78  !(desc->flags & 0x20)
};

struct EmMotionConfig {
    enum CalcFlag {
        CALC_FORCE = 1,  // GUESS: recalculate even if already calculated
    };
};

class XGCORE_API EmNodeUtil {
public:
    static int SearchByName(const EMO_NODE_HEAD* head, const char* name);
};

class XGCORE_API EmNodeGroupUtil {
public:
    static int SearchByName(const EMO_NODE_HEAD* head, const char* name);
};

class XGCORE_API EmMotion {
    // The DLL exports no copy members.
    EmMotion(const EmMotion&) = delete;
    EmMotion& operator=(const EmMotion&) = delete;

public:
    EmMotion(EMA_MOTIONTYPE type);
    ~EmMotion();
    static EmMotion* Instantiate(const char* name, int line, const char* file, EMA_MOTIONTYPE type);
    static EmMotion* Instantiate(const char* name, int line, const char* file, const EmMotion* src);
    void Uninstantiate();
#ifndef XGCORE_EXPORTS
    const EMA_HEADER* GetResource() const;  // DBXV2 imports these two
    int GetId() const;
#endif
    EmResult Create(const EMA_HEADER* header);
    void Release();
    void GetTailTranslation(EmVector& out) const;
    void GetNodeTranslation(EmVector& out, int node) const;
    int Mirroring();
    int Merge(const EmMotion* src, float weight, unsigned int flags);
    int Merge(const EmMotion* src, const EmMergeDesc* desc);

    int GetIdCount() const;
    const EmMotionInfo* GetMotionInfo(int index) const {
        const EMA_HEADER* header = m_header;
        const unsigned int* table = m_motion_table ? m_motion_table
            : reinterpret_cast<const unsigned int*>(reinterpret_cast<const char*>(header) + header->motion_table_offset);
        return reinterpret_cast<const EmMotionInfo*>(reinterpret_cast<const char*>(header) + table[index]);
    }
    int SearchMotionId(const char* name) const;
    int SearchNodeIndex(const char* name) const;
    int SearchNodeGroupIndex(const char* name) const;

    const char* GetName() const;
    int GetType() const;
    unsigned char GetParam() const;
    int GetMethod() const;
    int SetMethod(int method);
    int SetBaseNodeIndex(int index);
    int IsCalculated() const;
    const EmMotionValueContainer<EmMotionValue>* GetValueList() const;

    unsigned int GetFixFrame() const;
    unsigned int GetFixFrameCount() const;
    int SetFixFrame(unsigned int frame);
    float GetFltFrame() const;
    float GetFltFrameCount() const;
    int SetFltFrame(float frame);
    unsigned short GetIntFrame() const;
    unsigned short GetIntFrameCount() const;
    int SetIntFrame(unsigned short frame);

    int SetId(int id);
    int SetResource(const EMA_HEADER* header);
    int Calculate(EmMotionConfig::CalcFlag flag);
    void Copy(const EmMotion* src);

protected:
    void createMotionBuffer(int value_count, int node_count);
    void releaseMotionBuffer();
    void merge(const EmMergeSetup* setup);
    void setResource(const EMA_HEADER* header);
    void extractFunctionCurve();
    // GUESS: name. Fills the curves with the segments around the current
    // frame. Value is EmHalf or float.
    template <class Value>
    void efcSetup();
    void efcCalcCurve();
    void efcCalcCurveByConstant();
    void efcCalcCurveByLinear();
    void efcCalcCurveByHermite();
    // GUESS: how the curve results are stored. Constant copies the key
    // (movdqa), the others store a computed __m128 (movaps).
    EmVector* efcValue(const EmFunctionCurve* curve) {
        return reinterpret_cast<EmVector*>(m_values->data) + curve->value_index * m_values->stride;
    }
    static void efcMark(EmVector* rec, const EmFunctionCurve* curve) {
        reinterpret_cast<EmMotionValue*>(rec)->flags |= (curve->flags & 0x10 ? 0x10000 : 1) << curve->component;
        reinterpret_cast<EmMotionValue*>(rec)->valid = 1;
    }
    void efcStore(const EmFunctionCurve* curve, const EmVector& value) {
        EmVector* rec = efcValue(curve);
        rec[curve->component + 1] = value;
        efcMark(rec, curve);
    }
    void efcStore(const EmFunctionCurve* curve, __m128 value) {
        EmVector* rec = efcValue(curve);
        rec[curve->component + 1].v = value;
        efcMark(rec, curve);
    }
    void workAfterCalcNode() {}    // GUESS: empty for node motions
    void workAfterCalcCamera() {}  // GUESS: empty for camera motions
    void workAfterCalcLight();

public:
    const EMA_HEADER* m_header;            // 0x00
    const unsigned int* m_motion_table;    // 0x08  overrides the header's table
    const EmMotionInfo* m_info;            // 0x10
    const EMO_NODE_HEAD* m_node_head;      // 0x18
    const void* m_nodes;                   // 0x20
    const void* m_node_names;              // 0x28  EmMirrorEntry per node (Mirroring)
    unsigned char* m_buffer;               // 0x30  backs m_buffers, curves and node map
    EmMotionValueContainer<EmMotionValue>* m_buffers[2];  // 0x38
    EmFunctionCurve* m_curves;             // 0x48
    class EmNodeMapManager* m_node_map;   // 0x50  placed after the curves
    EmMotionValueContainer<EmMotionValue>* m_values;  // 0x58  m_buffers[m_buffer_index]
    int m_type;                            // 0x60  EMA_MOTIONTYPE; 1: camera, 2: light
    int m_method;                          // 0x64
    int m_id;                              // 0x68
    unsigned int m_fix_frame;              // 0x6c  16.16 fixed point
    int m_base_node_index;                 // 0x70
    int m_node_count;                      // 0x74
    int m_curve_count;                     // 0x78
    int m_buffer_index;                    // 0x7c
    int m_calculated;                      // 0x80
    int m_unk84;
};

}  // namespace Eva
}  // namespace XG
