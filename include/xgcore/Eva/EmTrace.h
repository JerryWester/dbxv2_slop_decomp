#pragma once
// The trace (ribbon) instances behind IEmTraceEngine. GUESS: every name in this
// file; layouts and behavior are from the engine's own functions.
#include "Eva/EmMath.h"
#include "Eva/IEmTraceEngine.h"

namespace XG {
namespace Eva {

class EmDrawContext;
class EmMaterial;

// Rotation by three angles in radians, x first.
void MatrixFromEuler(EmMatrix* out, float x, float y, float z);

// Times are 16.16 fixed point frames.
typedef int EmTraceTime;

inline float EmTraceTimeToFloat(EmTraceTime t) {
    return static_cast<float>(t & 0xffff) * (1.0f / 65536.0f) + static_cast<float>(t >> 16);
}

// One animated value: key times (shorts) and values (floats).
struct EMT_TRACK {
    enum { INTERPOLATION_STEP = 0x00, INTERPOLATION_LINEAR = 0x10 };

    const short* GetTimes() const {
        const short* p = nullptr;
        if (times) p = reinterpret_cast<const short*>(reinterpret_cast<const char*>(this) + times);
        return p;
    }
    const float* GetValues() const {
        const float* p = nullptr;
        if (values) p = reinterpret_cast<const float*>(reinterpret_cast<const char*>(this) + values);
        return p;
    }

    unsigned char clock;       // 0x00 which EmTraceTimes entry drives the track
    unsigned char row;         // 0x01 output vector
    unsigned short component;  // 0x02 low 4 bits; bits 4-7 are the interpolation
    short unk04;
    unsigned short key_count;  // 0x06
    unsigned int times;        // 0x08 offset from this
    unsigned int values;       // 0x0c offset from this
};
static_assert(sizeof(EMT_TRACK) == 0x10, "EMT_TRACK size");

// A set of tracks with a type; the elements of an emitter start with one.
struct EMT_ANIMATION {
    enum { FLAG_BASE_SPACE = 0x01, FLAG_LIVE_ONLY = 0x02, FLAG_LOOP = 0x10 };

    const EMT_TRACK* GetTrack(int i) const {
        if (!tracks || i >= track_count) return nullptr;
        unsigned int offset = i * sizeof(EMT_TRACK) + tracks;
        return offset ? reinterpret_cast<const EMT_TRACK*>(reinterpret_cast<const char*>(this) + offset) : nullptr;
    }

    unsigned char type;   // 0x00
    unsigned char flags;  // 0x01
    short track_count;    // 0x02
    unsigned int tracks;  // 0x04 offset from this
};
static_assert(sizeof(EMT_ANIMATION) == 8, "EMT_ANIMATION size");

// How the nodes of an emitter look and move.
struct EMT_NODE_PARAM {
    const EMT_ANIMATION* GetElement(int i) const {
        if (!elements || i >= element_count) return nullptr;
        unsigned int offset = i * sizeof(EMT_ANIMATION) + elements;
        return offset ? reinterpret_cast<const EMT_ANIMATION*>(reinterpret_cast<const char*>(this) + offset) : nullptr;
    }

    float colors[2][4];       // 0x00 one per edge
    float width;              // 0x20
    short sides;              // 0x24 of the outline; above 2 selects the curved strip
    short unk26;
    short life;               // 0x28 frames
    short element_count;      // 0x2a
    unsigned int elements;    // 0x2c offset from this
    EMT_ANIMATION animation;  // 0x30
};
static_assert(sizeof(EMT_NODE_PARAM) == 0x38, "EMT_NODE_PARAM size");

struct EMT_UV_KEY {
    int frame;             // 0x00
    float u, v;            // 0x04
    float width, height;   // 0x0c
};

struct EMT_UV_SEQUENCE {
    const EMT_UV_KEY* GetKey(int i) const {
        if (!keys || i >= key_count) return nullptr;
        unsigned int offset = i * sizeof(EMT_UV_KEY) + keys;
        return offset ? reinterpret_cast<const EMT_UV_KEY*>(reinterpret_cast<const char*>(this) + offset) : nullptr;
    }

    int length;         // 0x00 frames; the sequence loops when positive
    short unk04;
    short unk06;
    short unk08;
    short key_count;    // 0x0a
    unsigned int keys;  // 0x0c offset from this
};

// A texture layer of an emitter.
struct EMT_TEXTURE {
    enum { UV_FIXED = 0, UV_SCROLL = 1, UV_SEQUENCE = 2 };

    unsigned char unk00;
    unsigned char texture_index;  // 0x01
    unsigned char address;        // 0x02 v in the high 4 bits, u in the low 4
    unsigned char filter;         // 0x03 min in the high 4 bits, mag in the low 4
    unsigned char unk04[6];
    short uv_mode;                // 0x0a
    union {
        float rect[4];            // 0x0c
        float speed[2];
        EMT_UV_SEQUENCE sequence;
    };
};

// One strip of a trace.
struct EMT_EMITTER {
    enum { INVERT_X = 1, INVERT_Y = 2, INVERT_Z = 4 };
    enum {  // shape
        SHAPE_POSITION = 0x01,
        SHAPE_NORMAL = 0x02,
        SHAPE_UV0 = 0x04,
        SHAPE_UV1 = 0x08,
        SHAPE_COLOR = 0x40,
        SHAPE_TANGENT = 0x80,
    };

    const EMT_TEXTURE* GetTexture(int i) const {
        if (!textures || i >= texture_count) return nullptr;
        unsigned int offset = reinterpret_cast<const unsigned int*>(reinterpret_cast<const char*>(this) + textures)[i];
        return offset ? reinterpret_cast<const EMT_TEXTURE*>(reinterpret_cast<const char*>(this) + offset) : nullptr;
    }

    // The factors of two nodes and their tangents for one of the cross sections.
    const float* GetWeights(int i) const {
        unsigned int offset = i * 4 * sizeof(float) + curve;
        return offset ? reinterpret_cast<const float*>(reinterpret_cast<const char*>(this) + offset) : nullptr;
    }
    // A point (x, y) of the outline of a curved strip; the points follow the weights.
    const float* GetPoint(int i) const {
        unsigned int offset = (i + (divisions + 1) * 2) * 2 * sizeof(float) + curve;
        return offset ? reinterpret_cast<const float*>(reinterpret_cast<const char*>(this) + offset) : nullptr;
    }

    char node_name[0x20];         // 0x00
    char mirror_node_name[0x20];  // 0x20
    float position[3];            // 0x40
    float rotation[3];            // 0x4c radians
    unsigned char inversion;      // 0x58 axes negated while the mirror node is used
    signed char divisions;        // 0x59 extra cross sections between two nodes
    short start;                  // 0x5a frames
    union {
        short interval;           // 0x5c frames between nodes; negative for a single node
        unsigned short distance;  // 0x5c half float, with FLAG_SPAWN_BY_DISTANCE
    };
    short duration;               // 0x5e frames; negative for an endless emitter
    unsigned int flags;           // 0x60 EmTraceEmitter::m_flags
    int shape;                    // 0x64 selects the vertex builder
    float camera_offset;          // 0x68 moves the edges toward the camera
    short material_index;         // 0x6c negative for the default technique
    short texture_count;          // 0x6e
    unsigned int textures;        // 0x70 offset of a table of offsets from this
    unsigned int curve;           // 0x74 offset of the weights and points from this
    EMT_NODE_PARAM node;          // 0x78
};
static_assert(sizeof(EMT_EMITTER) == 0xb0, "EMT_EMITTER size");

struct EMT_HEADER {
    const EMT_EMITTER* GetEmitter(int i) const {
        if (!emitters || i >= emitter_count) return nullptr;
        unsigned int offset = i * sizeof(EMT_EMITTER) + emitters;
        return offset ? reinterpret_cast<const EMT_EMITTER*>(reinterpret_cast<const char*>(this) + offset) : nullptr;
    }

    unsigned char unk00[0xc];
    short emitter_count;    // 0x0c
    short unk0e;
    unsigned int emitters;  // 0x10 offset from this
};

// Where a trace gets the transforms of its emitters.
class ITraceOwner {
public:
    virtual int FindNode(const char* name) = 0;                 // [0]
    virtual void GetBaseMatrix(EmMatrix* out) = 0;              // [1]
    virtual void GetNodeMatrix(EmMatrix* out, int node) = 0;    // [2]
    virtual void GetNodePosition(EmVector* out, int node) = 0;  // [3]
    virtual int IsAlive() = 0;                                  // [4]
};

// The samplers of one emitter, shared by every trace made from the same data.
struct EmTraceSamplers {
    enum { TEXTURE_MAX = 2 };

    EmTraceSamplers() : material(nullptr), revision(0), material_index(-1), created(0) {
        for (unsigned int i = 0; i < TEXTURE_MAX; ++i) {
            material_samplers[i] = 0xffffffff;
            samplers[i] = 0xffffffff;
        }
    }
    ~EmTraceSamplers();

    // The sampler of a texture slot, with or without the changes of the material.
    void Apply(EmDrawContext* context, unsigned int slot, int with_material) const;
    void Release();
    void Create(const EMT_EMITTER* emitter, EmMaterialContainer* materials);

    unsigned int material_samplers[TEXTURE_MAX];  // 0x00 with the changes of the material
    unsigned int samplers[TEXTURE_MAX];           // 0x08
    EmMaterial* material;                         // 0x10
    unsigned int revision;                        // 0x18 of the material parameters
    short material_index;                         // 0x1c
    int created;                                  // 0x20
};
static_assert(sizeof(EmTraceSamplers) == 0x28, "EmTraceSamplers size");

// Animated element of a node.
struct EmTraceElement {
    const EMT_ANIMATION* animation;  // 0x00
    void* unk08;
    EmTraceElement* next;            // 0x10
    int unk18;
    int unk1c;
    EmVector values[3];              // 0x20
};
static_assert(sizeof(EmTraceElement) == 0x50, "EmTraceElement size");

// A cross section of the strip. The arrays hold one entry per edge.
struct EmTraceNode {
    EmTraceNode();
    void Copy(const EmTraceNode& other);

    EmTraceTime age;           // 0x000
    EmTraceTime previous_age;  // 0x004
    EmVector position;         // 0x010
    EmVector direction;        // 0x020
    EmVector velocity;         // 0x030
    EmMatrix matrix;           // 0x040
    EmVector edges[2];         // 0x080
    EmVector sides[2];         // 0x0a0
    EmVector tangents[2];      // 0x0c0
    EmVector uvs[2];           // 0x0e0 one per texture
    EmVector colors[2];        // 0x100
    EmVector params;           // 0x120 x is the width
    EmTraceTime time;          // 0x130
    EmTraceElement* elements;  // 0x138
};
static_assert(sizeof(EmTraceNode) == 0x140, "EmTraceNode size");

// The live state of one EMT_EMITTER: a ring of nodes, newest first.
struct EmTraceEmitter {
    enum {
        FLAG_CAMERA_FACING = 0x1,
        FLAG_SHARED_COLOR = 0x4,
        FLAG_SPAWN_BY_DISTANCE = 0x8,
        FLAG_FADE_TOGETHER = 0x10,  // after the end every node is at least as old as the newest
        FLAG_HOLD_AGE = 0x100,      // nodes do not age while the emitter is active
        FLAG_HOLD_UV = 0x200,
        FLAG_STOP_UV = 0x10000,
        FLAG_UV_PER_NODE = 0x20000,
        FLAG_UV_AROUND = 0x40000,  // curved strips: u runs along the outline, not across the strip
        FLAG_HIDDEN = 0x20000000,
        FLAG_MIRRORED = 0x40000000,
    };

    EmTraceEmitter();

    EmTraceNode* GetNode(int i) const {
        if (i < 0 || i >= m_count) return nullptr;
        return &m_nodes[(m_head - i + m_capacity) % m_capacity];
    }

    int IsVisible() const { return ~(m_flags >> 29) & 1; }
    void SetVisible(int visible) {
        if (visible) {
            m_flags &= ~FLAG_HIDDEN;
        } else {
            m_flags |= FLAG_HIDDEN;
        }
    }

    EmMatrix m_matrix;                    // 0x00 rotation of the emitter
    EmVector m_scale;                     // 0x40
    EmTraceTime m_time;                   // 0x50
    EmTraceTime m_spawn_time;             // 0x54
    EmTraceTime m_uv_time;                // 0x58
    EmTraceNode* m_nodes;                 // 0x60
    EmTraceElement* m_elements;           // 0x68
    short m_count;                        // 0x70
    short m_head;                         // 0x72
    short m_capacity;                     // 0x74
    EmTraceSamplers* m_samplers;          // 0x78
    EmMaterialContainer* m_materials;     // 0x80
    short m_unk88;                        // 0x88 from RegisterResource
    short m_unk8a;
    int m_active;                         // 0x8c
    unsigned int m_flags;                 // 0x90
    EmTraceTime m_duration;               // 0x94
    int m_node;                           // 0x98
    const EMT_EMITTER* m_data;            // 0xa0
};
static_assert(sizeof(EmTraceEmitter) == 0xb0, "EmTraceEmitter size");

class EmTrace : public TraceObject {
public:
    EmTrace();
    ~EmTrace() override;

    void SetDelta(float delta) override;
    void vf01(const EmVector& position, int move_nodes) override;
    void SetMatrix(const EmMatrix& matrix) override;
    const EmMatrix& GetWorldMatrix() const override;
    int GetDuration() const override;
    void GetBaseMatrix(EmMatrix* out) const override;
    void GetNodeMatrix(EmMatrix* out, int node) const override;
    void GetNodePosition(EmVector* out, int node) const override;
    int IsFinished() const override;
    void SetOwner(ITraceOwner* owner) override;
    void SkipTime(float frames) override;
    void SetVisible(int emitter, int visible) override;

    EmMatrix m_matrix;            // 0x10
    EmMatrix m_inverse;           // 0x50
    EmTraceTime m_step;           // 0x90 per update
    EmTraceTime m_scale;          // 0x94
    EmTraceEmitter* m_emitters;   // 0x98
    const EMT_HEADER* m_data;     // 0xa0
    ITraceOwner* m_owner;         // 0xa8
    int m_mirrored;               // 0xb0 use the mirror nodes
};
static_assert(sizeof(EmTrace) == 0xc0, "EmTrace size");

}  // namespace Eva
}  // namespace XG
