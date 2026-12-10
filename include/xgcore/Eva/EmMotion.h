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
    unsigned char unk10[4];
    unsigned int node_group_name_table_offset;  // 0x14
    unsigned int name_offset;    // 0x18
    unsigned int palette_offset; // 0x1c  inverse bind matrices, 0 if none
    unsigned int solver_offset;  // 0x20  first EMO_SOLVER_HEAD
    unsigned char unk24[0x12];
    short base_node_index;       // 0x36
    unsigned int crc32;          // 0x38
    unsigned int crc32_2;        // 0x3c
};

// EMA file header. All names are GUESSES.
struct EMA_HEADER {
    char signature[4];                   // 0x00  "#EMA"
    unsigned char unk04[2];
    unsigned short motion_table_offset;  // 0x06  u32 offsets of each EmMotionInfo
    unsigned char unk08[4];
    int skeleton_offset;                 // 0x0c  EMO_NODE_HEAD, 0 if none
    unsigned short motion_count;         // 0x10
};

// Length-prefixed name in the EMA string block.
struct EmMotionName {
    unsigned char unk00[10];
    unsigned char length;  // 0x0a
    char str[1];           // 0x0b
};

// One animated property of a motion.
struct EmMotionTrack {
    unsigned char unk00[3];
    unsigned char flags;  // 0x03  bits 2-3: interpolation method
};

// One motion in an EMA file.
struct EmMotionInfo {
    unsigned short frame_count;  // 0x00
    unsigned short track_count;  // 0x02
    unsigned char unk04[4];
    unsigned char kind;          // 0x08  1: camera, 2: light
    unsigned char param;         // 0x09  light type for kind 2
    unsigned char flags;         // 0x0a
    unsigned char unk0b;
    unsigned int name_offset;    // 0x0c  EmMotionName, from this struct
    unsigned char unk10[4];
    unsigned int track_offsets[1];  // 0x14  EmMotionTrack, from this struct

    const EmMotionName* GetName() const {
        return reinterpret_cast<const EmMotionName*>(reinterpret_cast<const char*>(this) + name_offset);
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

template <class T>
struct EmMotionValueContainer {
    T* data;      // 0x00
    int count;    // 0x08
    int stride;   // 0x0c  in 16-byte units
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
public:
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
    void setResource(const EMA_HEADER* header);
    void extractFunctionCurve();
    void efcSetupDirect();   // GUESS: sub_180037730
    void efcSetupBlend();    // GUESS: sub_180037450, motions with info flag 0x0a & 1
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
    const void* m_node_names;              // 0x28
    void* m_buffer;                        // 0x30  backs m_buffers
    EmMotionValueContainer<EmMotionValue>* m_buffers[2];  // 0x38
    EmFunctionCurve* m_curves;             // 0x48
    void* m_unk50;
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
