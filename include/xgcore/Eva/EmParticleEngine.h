#pragma once
// The engine behind IEmParticleEngine. GUESS: every name in this file; layouts
// and behavior are from the engine's own functions.
#include <map>
#include <string.h>
#include <new>
#include <string>
#include <vector>
#include "Eva/EmHandlePool.h"
#include "Eva/EmMath.h"
#include "Eva/EmRandom.h"
#include "Eva/EmTraceEngine.h"
#include "Eva/IEmParticleEngine.h"
#include "XG/FixedSizeAllocator.h"

namespace XG {
namespace Eva {

// Link of an object that can be in one list at a time. One class for each kind of
// object: the constructors load the table again for every list, although the linker
// joined the tables.
template <class T>
class EmListNode {
public:
    EmListNode() : m_next(nullptr), m_previous(nullptr) {}
    virtual ~EmListNode() {}

    void LinkToSelf() {
        m_next = this;
        m_previous = this;
    }
    // Links a node in front of this one.
    void InsertPrevious(EmListNode* node) {
        node->m_next = this;
        node->m_previous = m_previous;
        m_previous->m_next = node;
        m_previous = node;
    }
    void Unlink() {
        m_previous->m_next = m_next;
        m_next->m_previous = m_previous;
        m_previous = nullptr;
        m_next = nullptr;
    }

    EmListNode* m_next;      // 0x08
    EmListNode* m_previous;  // 0x10
};

// Circular list of objects that derive from EmListNode; it does not own them.
template <class T>
class EmList {
public:
    EmList() : m_count(0) {
        m_head.LinkToSelf();
    }
    virtual ~EmList() {}

    // The loops of the original use a class like this one: with plain pointers the
    // compiler picks other registers for the loop variable (#1758).
    class Iterator {
    public:
        explicit Iterator(T* item) : m_item(item) {}
        T* operator*() const { return m_item; }
        T* operator->() const { return m_item; }
        Iterator& operator++() {
            m_item = Next(m_item);
            return *this;
        }
        Iterator operator++(int) {
            Iterator previous = *this;
            ++*this;
            return previous;
        }
        bool operator!=(const Iterator& other) const { return m_item != other.m_item; }

        T* m_item;
    };
    Iterator First() { return Iterator(Begin()); }
    Iterator Last() { return Iterator(End()); }
    // Takes the item out and returns the one after it.
    Iterator Erase(Iterator it) {
        Iterator next = it;
        ++next;
        Remove(*it);
        return next;
    }

    T* Begin() const { return static_cast<T*>(m_head.m_next); }
    T* End() { return static_cast<T*>(&m_head); }
    static T* Next(T* item) { return static_cast<T*>(item->m_next); }

    void PushBack(T* item) {
        T* end = End();
        end->InsertPrevious(item);
        ++m_count;
    }
    void Remove(T* item) {
        item->Unlink();
        --m_count;
    }
    void Clear() {
        m_head.LinkToSelf();
        m_count = 0;
    }
    // Exchanges the places of two items; b is behind a.
    static void Swap(EmListNode<T>* a, EmListNode<T>* b) {
        EmListNode<T>* after_b = b->m_next;
        b->Unlink();
        EmListNode<T>* after_a = a->m_next;
        a->Unlink();
        after_a->InsertPrevious(b);
        after_b->InsertPrevious(a);
    }

    EmListNode<T> m_head;  // 0x08
    int m_count;        // 0x20
};

// One textured layer of an EMP_NODE.
struct EMP_TEXTURE;
struct EMG_HEADER;

// One animated value of an EMP_ANIMATION. The times of its keys come before the
// values, padded to a multiple of two.
struct EMP_TRACK {
    enum { FLAG_LOOP = 1 };
    enum { INTERPOLATION_MASK = 0xf0, INTERPOLATION_NONE = 0, INTERPOLATION_10 = 0x10, INTERPOLATION_20 = 0x20 };

    const short* GetKeys() const {
        return keys ? reinterpret_cast<const short*>(reinterpret_cast<const char*>(this) + keys) : nullptr;
    }
    // For each frame the key before it. The table is behind the values.
    const unsigned short* GetFrame(unsigned short frame) const {
        unsigned int offset = keys + (key_count + (key_count & 1) + key_count * 2 + frame) * 2;
        return offset ? reinterpret_cast<const unsigned short*>(reinterpret_cast<const char*>(this) + offset) : nullptr;
    }
    int GetNextKey(int key) const { return key < key_count - 1 ? key + 1 : key; }
    unsigned short GetKey(unsigned short frame) const {
        if (duration <= frame) return key_count - 1;
        return *GetFrame(frame);
    }
    const float* GetValues() const {
        unsigned int offset = keys + (key_count + (key_count & 1)) * 2;
        return offset ? reinterpret_cast<const float*>(reinterpret_cast<const char*>(this) + offset) : nullptr;
    }

    unsigned char parameter;      // 0x00
    union {
        unsigned char component : 4;  // 0x01
        unsigned char interpolation;  // 0x01 with INTERPOLATION_MASK
    };
    unsigned char flags;          // 0x02
    unsigned char unk03;
    float random_range;           // 0x04
    unsigned short duration;      // 0x08 in frames
    unsigned short key_count;     // 0x0a
    unsigned int keys;            // 0x0c offset from the track
};

struct EMP_ANIMATION {
    const EMP_TRACK* GetTrack(int index) const {
        unsigned int offset = tracks && index < track_count ? tracks + index * sizeof(EMP_TRACK) : 0;
        return offset ? reinterpret_cast<const EMP_TRACK*>(reinterpret_cast<const char*>(this) + offset) : nullptr;
    }

    unsigned char unk00[2];
    unsigned short track_count;  // 0x02
    unsigned int tracks;         // 0x04 offset from the animation
};

struct EMP_FLOAT4 {
    float x, y, z, w;
};

// Shape of the nodes of type 0x204. GUESS: names.
struct EMP_MESH_PART {
    unsigned char unk00[0x10];
    unsigned short vertex_count;  // 0x10
};
struct EMP_MESH {
    const EMP_MESH_PART* GetPart(int index) const {
        return reinterpret_cast<const EMP_MESH_PART*>(reinterpret_cast<const char*>(this) + parts[index]);
    }

    unsigned char unk00[6];
    unsigned short part_count;  // 0x06
    unsigned int parts[1];      // 0x08 offsets from the mesh
};

// Node of a particle file; offsets are from the node itself.
struct EMP_NODE {
    enum { FLAG_TEXTURE = 0x200 };
    enum {
        NODE_FLAG_LOOP = 2,
        NODE_FLAG_POSITION_ONLY = 8,       // emitters: the nodes get only vf04
        NODE_FLAG_ALONG_VELOCITY = 0x10,   // y points where the node moves
        NODE_FLAG_HIDDEN = 0x800,
        NODE_FLAG_NO_PLACE = 0x1000,       // type 0: new nodes start at the position with its velocity
        // For the nodes with a texture.
        NODE_FLAG_SIZES = 0x1000,          // y and z have a size of their own
        NODE_FLAG_SIZE_RANGES = 0x2000,    // and a random part of their own
        NODE_FLAG_COLOR2 = 0x4000,         // the second color is not the first one
        NODE_FLAG_SAME_X = 0x8000,         // which random sizes are equal
        NODE_FLAG_SAME_Y = 0x10000,
        NODE_FLAG_SAME_Z = 0x20000,
        NODE_FLAG_SAME_MASK = 0x38000,
        NODE_FLAG_BOTH_WAYS = 0x100000,    // turns to the left or to the right
        // For the nodes that start others.
        NODE_FLAG_OUTLINE = 0x100000,      // type 0x102: only from the outline, one after the other
        NODE_FLAG_INWARD = 0x100000,       // type 0x104: against the normal
        NODE_FLAG_RANDOM_AXIS = 0x400000,
        NODE_FLAG_24 = 0x1000000,          // type 0x200, not used here
    };

    const EMP_NODE* GetNext() const {
        if (!next) return nullptr;
        return reinterpret_cast<const EMP_NODE*>(reinterpret_cast<const char*>(this) + next);
    }
    const EMP_NODE* GetChild(int index) const {
        const EMP_NODE* node = nullptr;
        if (child && index < child_count) {
            node = reinterpret_cast<const EMP_NODE*>(reinterpret_cast<const char*>(this) + child);
            for (int i = 1; i <= index && node; ++i) node = node->GetNext();
        }
        return node;
    }
    const EMP_NODE* GetFirstChild() const {
        const EMP_NODE* node = nullptr;
        if (child && 0 < child_count) {
            node = reinterpret_cast<const EMP_NODE*>(reinterpret_cast<const char*>(this) + child);
        }
        return node;
    }
    const EMP_TEXTURE* GetTexture(int index) const {
        if (!textures || index >= texture_count) return nullptr;
        const char* table = reinterpret_cast<const char*>(this) + textures;
        unsigned int offset = reinterpret_cast<const unsigned int*>(table)[index];
        return offset ? reinterpret_cast<const EMP_TEXTURE*>(reinterpret_cast<const char*>(this) + offset) : nullptr;
    }

    const EMP_ANIMATION* GetAnimation(int index) const {
        unsigned int offset = animations && index < animation_count ? animations + index * sizeof(EMP_ANIMATION) : 0;
        return offset ? reinterpret_cast<const EMP_ANIMATION*>(reinterpret_cast<const char*>(this) + offset) : nullptr;
    }

    const EMP_MESH* GetMesh() const {
        const EMP_MESH* result = nullptr;
        if (mesh) result = reinterpret_cast<const EMP_MESH*>(reinterpret_cast<const char*>(this) + mesh);
        return result;
    }

    const EMG_HEADER* GetEmitModel() const {
        if (!emit_model) return nullptr;
        return reinterpret_cast<const EMG_HEADER*>(reinterpret_cast<const char*>(this) + emit_model);
    }

    const EMG_HEADER* GetModel() const {
        if (!mesh) return nullptr;
        return reinterpret_cast<const EMG_HEADER*>(reinterpret_cast<const char*>(this) + mesh);
    }

    char name[0x20];           // 0x00
    union {
        unsigned int node_flags;  // 0x20
        struct {
            unsigned int unk20 : 13;
            unsigned int unk20_13 : 1;
            unsigned int unk20_14 : 1;
            unsigned int unk20_15 : 3;
            unsigned int unk20_18 : 14;
        };
    };
    unsigned short flags;      // 0x24 also the type of the node
    short max_nodes;           // 0x26 of an emitter at a time, 0: no limit
    // Each pair is a least value and how much a random number may add to it.
    short life;                // 0x28
    short life_random;         // 0x2a
    unsigned char unk2c;       // 0x2c
    unsigned char unk2d;       // 0x2d
    unsigned char interval;    // 0x2e between two bursts, 0: a rate instead
    unsigned char interval_random;  // 0x2f
    unsigned char unk30[4];
    short amount;              // 0x34 nodes of a burst or for each frame
    short amount_random;       // 0x36
    unsigned char unk38[8];
    EMP_FLOAT4 position;       // 0x40
    EMP_FLOAT4 position_range; // 0x50 how much a random number may add
    EMP_FLOAT4 rotation;       // 0x60 in degrees
    EMP_FLOAT4 rotation_range; // 0x70
    unsigned char unk80[8];
    EMP_ANIMATION animation;   // 0x88 of the values of the node itself
    short animation_count;     // 0x90
    short child_count;         // 0x92
    unsigned int animations;   // 0x94
    unsigned int next;         // 0x98
    unsigned int child;        // 0x9c
    union {
        // Types 0x100 to 0x104: up to five values with their random parts.
        struct {
            struct {
                float value;
                float range;
            } emit[5];             // 0xa0
            short emit_shape;      // 0xc8 types 0x102 and 0x103
            unsigned char unkca[2];
            float emit_step;       // 0xcc type 0x102: part of the outline for each new node
        };
        struct {
            unsigned char unka0_1c[0x1c];
            unsigned int emit_model;   // 0xbc type 0x104
        };
        struct {
            union {
                unsigned int unka0;    // 0xa0 order of the batches
                struct {
                    unsigned char unka0_0[2];
                    unsigned char depth_offset;  // 0xa2 in percent, 100: none
                };
            };
            float depth_shift;     // 0xa4 away from the viewer
            unsigned int vertex_format;  // 0xa8 like the flag of a vertex declaration
            unsigned char unkac[4];
            short material;        // 0xb0
            short texture_count;   // 0xb2
            unsigned int textures; // 0xb4 table of offsets
            float size_x;          // 0xb8
            float unkbc;           // 0xbc random part of the size in x
            float size_z;          // 0xc0
            float unkc4;           // 0xc4 random part of the size in z
            float size_y;          // 0xc8
            float size_y_range;    // 0xcc
        };
    };
    EMP_FLOAT4 color;          // 0xd0
    EMP_FLOAT4 color_range;    // 0xe0
    EMP_FLOAT4 color2;         // 0xf0
    unsigned char unk100[0x10];
    union {
        struct {
            float angle;              // 0x110 in degrees
            float angle_range;        // 0x114
            float angle_speed;        // 0x118 for each frame
            float angle_speed_range;  // 0x11c
        };
        struct {
            unsigned char unk110[6];
            short division_count;     // 0x116 type 0x203, GUESS: extra points between two of the line
        };
    };
    union {
        EMP_FLOAT4 axis;       // 0x120
        short segment_count;   // 0x120 type 0x205
    };
    unsigned char unk130[4];
    unsigned int mesh;         // 0x134 type 0x204
};

struct EMP_HEADER {
    enum { FLAG_NO_INSTANCES = 1 };

    const EMP_NODE* GetRoot() const {
        return root ? reinterpret_cast<const EMP_NODE*>(reinterpret_cast<const char*>(this) + root) : nullptr;
    }

    unsigned char unk00[8];
    unsigned short version;    // 0x08 below 0x8000 only its major number
    union {
        unsigned char flags;   // 0x0a
        unsigned short minor;  // 0x0a low five bits, for the versions below 0x8000
    };
    unsigned char unk0c[4];
    unsigned int root;         // 0x10
};

// Walks the children of a node.
class EmParticleNodeIterator {
public:
    explicit EmParticleNodeIterator(const EMP_NODE* node) : m_start(node), m_current(node) {}
    virtual ~EmParticleNodeIterator() {}
    virtual const EMP_NODE* Next() {
        if (m_current == m_start && m_start) {
            m_current = m_start->GetFirstChild();
            return m_current;
        }
        if (m_current) m_current = m_current->GetNext();
        return m_current;
    }

protected:
    const EMP_NODE* m_start;    // 0x08
    const EMP_NODE* m_current;  // 0x10
};

// Walks a node and the ones after it.
class EmParticleSiblingIterator : public EmParticleNodeIterator {
public:
    explicit EmParticleSiblingIterator(const EMP_NODE* node) : EmParticleNodeIterator(node) {}
    explicit EmParticleSiblingIterator(const EMP_HEADER* data) : EmParticleNodeIterator(data->GetRoot()) {}
    const EMP_NODE* Next() override;
};

// Samplers of one textured layer.
class EmParticleSamplers {
public:
    EmParticleSamplers()
        : m_unk08(nullptr), m_unk10(nullptr), m_sampler(0xffffffff), m_unk20(nullptr), m_unk28(0), m_material(-1),
          m_unk30(0) {}
    virtual ~EmParticleSamplers();
    void Create(const EMP_TEXTURE* texture, int index, const EmMaterialContainer* materials,
                const short* material);  // sub_18005de10

    void* m_unk08;           // 0x08
    void* m_unk10;           // 0x10
    unsigned int m_sampler;  // 0x18 handle in EmSamplerMemoryPool
    void* m_unk20;           // 0x20
    int m_unk28;             // 0x28
    short m_material;        // 0x2c
    int m_unk30;             // 0x30
};

struct EmParticleSamplersArray {
    EmParticleSamplersArray() : m_items(nullptr), m_count(0) {}
    ~EmParticleSamplersArray() { Release(); }
    int Create(const unsigned int& count);  // sub_18005dfd0
    void Release() {
        if (m_items) {
            delete[] m_items;
            m_items = nullptr;
        }
        m_count = 0;
    }

    EmParticleSamplers** m_items;  // 0x00
    unsigned int m_count;          // 0x08
};

// What drawing a particle works with.
struct EmParticleDrawContext {
    EmParticleDrawContext(EmDrawContext* context_, ParticleStats* stats_)
        : context(context_), view(EmMathConst::mIdentity), stats(stats_), samplers(nullptr) {}
    EmParticleDrawContext() : context(nullptr), stats(nullptr), samplers(nullptr) { view = EmMathConst::mIdentity; }

    EmDrawContext* context;            // 0x00
    EmMatrix view;                     // 0x10 view to world
    ParticleStats* stats;              // 0x50
    EmParticleSamplersArray* samplers; // 0x58
};

struct EmFloat3 {
    EmFloat3() {}
    EmFloat3(float x_, float y_, float z_) : x(x_), y(y_), z(z_) {}
    void Set(float x_, float y_, float z_) { x = x_; y = y_; z = z_; }

    float x, y, z;
};

struct EmTextureCoord {
    float u, v;
};

// Vertices of the elements, by what they hold: position, normal, color, texture
// coordinate, tangent. The numbers are the declarations in EmVsDeclContainer.
struct EmParticleVertexP {
    enum { DECLARATION = 0 };

    EmFloat3 position;  // 0x00
};

struct EmParticleVertexPC {
    enum { DECLARATION = 1 };

    EmFloat3 position;   // 0x00
    unsigned int color;  // 0x0c
};

struct EmParticleVertexPCT {
    enum { DECLARATION = 4 };

    EmFloat3 position;     // 0x00
    unsigned int color;    // 0x0c
    EmTextureCoord coord;  // 0x10
};

struct EmParticleVertexPNC {
    enum { DECLARATION = 12 };

    EmFloat3 position;   // 0x00
    EmFloat3 normal;     // 0x0c
    unsigned int color;  // 0x18
};

struct EmParticleVertexPNCT {
    enum { DECLARATION = 15 };

    EmFloat3 position;     // 0x00
    EmFloat3 normal;       // 0x0c
    unsigned int color;    // 0x18
    EmTextureCoord coord;  // 0x1c
};

struct EmParticleVertexPNCTT {
    enum { DECLARATION = 21 };

    EmFloat3 position;     // 0x00
    EmFloat3 normal;       // 0x0c
    unsigned int color;    // 0x18
    EmTextureCoord coord;  // 0x1c
    EmFloat3 tangent;      // 0x24
};

class EmParticle;
class EmParticleBatch;
class EmParticlePools;
class EmParticleNode;
class EmParticleElementEmitter;

// Working data that starts out as zero.
template <unsigned int Size>
struct EmParticleWork {
    unsigned char bytes[Size];
};

// Number with 16 bits behind the point.
struct EmParticleFixed {
    EmParticleFixed() {}
    explicit EmParticleFixed(int bits_) : bits(bits_) {}
    // The part before the point.
    short ToShort() const { return static_cast<short>(bits >> 16); }
    // Like Sfix it is passed through memory, not in a register.
    EmParticleFixed(const EmParticleFixed& other) : bits(other.bits) {}

    void Set(float value) { bits = static_cast<int>(value * 65536.0f); }
    static EmParticleFixed FromInt(int value) { return EmParticleFixed(value << 16); }
    EmParticleFixed& operator+=(const EmParticleFixed& other) { bits += other.bits; return *this; }
    EmParticleFixed& operator-=(const EmParticleFixed& other) { bits -= other.bits; return *this; }
    bool operator<(const EmParticleFixed& other) const { return bits < other.bits; }
    bool operator>=(const EmParticleFixed& other) const { return bits >= other.bits; }
    EmParticleFixed operator*(const EmParticleFixed& other) const {
        return EmParticleFixed(static_cast<int>((static_cast<__int64>(bits) * other.bits) >> 16));
    }
    // Written like Sfix::ToFloat; the local copy decides the registers.
    float ToFloat() const {
        int value = bits;
        return static_cast<float>(value & 0xffff) / static_cast<float>(1 << 16) + static_cast<float>(value >> 16);
    }

    int bits;
};

// Random numbers of a particle, which can come from somewhere else.
struct EmParticleRandom {
    EmParticleRandom() : source(&own) {}

    void SetSource(const EmRandom* random) { source = random ? random : &own; }
    // From 0 to range.
    unsigned int GetInt(int range) const { return source->GetInt() % (range + 1); }
    // From 0 to count - 1.
    unsigned int GetIndex(int count) const { return source->GetInt() % count; }
    float GetFlt() const { return source->GetFlt(); }
    void GetVector(EmVector* out, const EMP_FLOAT4* range) const;  // sub_1800422d0
    void GetDirection(EmVector* out) const;                        // sub_180042350
    // Not more than angle away from y.
    void GetDirection(EmVector* out, float angle) const;           // sub_180042420
    void GetColor(EmColor* out, const EMP_FLOAT4* range) const;    // sub_18004aad0

    EmRandom own;            // 0x00
    const EmRandom* source;  // 0x10
};

// What the emitters of a particle are updated with.
struct EmParticleUpdateContext {
    EmParticleUpdateContext() {
        speed.bits = 0;
        delta = 0.0f;
        step = 0.0f;
    }
    explicit EmParticleUpdateContext(int speed_) : speed(speed_), delta(0.0f), step(0.0f) {}

    EmParticleFixed speed;    // 0x00
    float delta;              // 0x04
    float step;               // 0x08 delta by the speed of the particle
    EmParticleRandom random;  // 0x10
};

// What a node is created with.
struct EmParticleCreateContext : EmParticleUpdateContext {
    EmParticleCreateContext()
        : EmParticleUpdateContext(0x10000), unk30(EmMathConst::vW), unk40(EmMathConst::vW), node(nullptr), unk58(0) {}

    EmVector unk30;        // 0x30 position
    EmVector unk40;        // 0x40 velocity
    const EMP_NODE* node;  // 0x50
    int unk58;             // 0x58 time before the node starts
};
static_assert(sizeof(EmParticleCreateContext) == 0x60, "EmParticleCreateContext size");

// What the emitters of a particle are created with.
struct EmParticleEmitterContext : EmParticleCreateContext {
    enum { FLAG_CHILD = 1 };

    EmParticleEmitterContext() : flags(0) {}

    unsigned int flags;               // 0x60
    EmParticle* particle;             // 0x68
    EmParticlePools* pools;           // 0x70
    EmMaterialContainer* materials;   // 0x78
    EmList<EmParticleBatch>* batches; // 0x80
};
static_assert(sizeof(EmParticleEmitterContext) == 0x90, "EmParticleEmitterContext size");

// Four floats without the alignment of an EmVector.
struct EmFloat4 {
    EmFloat4() {}
    EmFloat4(float x_, float y_, float z_, float w_) : x(x_), y(y_), z(z_), w(w_) {}
    EmFloat4(const EmVector& vector) { _mm_storeu_ps(&x, vector.v); }

    float x, y, z, w;
};

// Elements that are drawn together: a batch holds one batch for each emitter.
class EmParticleBatch : public EmListNode<EmParticleBatch> {
public:
    EmParticleBatch() : m_emitter(nullptr), m_element_count(0) {}
    ~EmParticleBatch() override { m_elements.Clear(); }
    virtual void vf01();
    virtual void vf02();

    // Draws with the material *material names, or replaces it. sub_180058430
    void Draw(EmParticleDrawContext* context, short* material);
    // The same for the elements that all have vertices of one kind.
    template <class Vertex>
    void DrawElements(EmParticleDrawContext* context, short* material);


    // Defined behind the emitters.
    unsigned int GetOrder() const;
    bool IsApart() const;

    EmParticleElementEmitter* m_emitter;  // 0x18 for a batch in m_elements
    int m_element_count;                  // 0x20
    EmList<EmParticleBatch> m_elements;   // 0x28
};
static_assert(sizeof(EmParticleBatch) == 0x50, "EmParticleBatch size");

// GUESS: every name of the texture data.
struct EMP_TEXTURE_RECT {
    float x, y, width, height;
};

struct EMP_TEXTURE_FRAME {
    short duration;         // 0x00 in frames
    unsigned char unk02[2];
    EMP_TEXTURE_RECT rect;  // 0x04
};

struct EMP_TEXTURE_FRAMES {
    const EMP_TEXTURE_FRAME* GetFrame(int index) const {
        unsigned int offset = frames && index < count ? frames + index * sizeof(EMP_TEXTURE_FRAME) : 0;
        return offset ? reinterpret_cast<const EMP_TEXTURE_FRAME*>(reinterpret_cast<const char*>(this) + offset) : nullptr;
    }

    unsigned char unk00[0xa];
    short count;          // 0x0a
    unsigned int frames;  // 0x0c offset from this struct
};

struct EMP_TEXTURE {
    enum { MODE_FIXED = 0, MODE_SCROLL = 1, MODE_FRAMES = 2 };
    enum { FLAG_LOOP = 1, FLAG_RANDOM_FRAME = 2, FLAG_TURNED = 0x10 };
    enum { MIRROR_ALWAYS = 1, MIRROR_RANDOM = 2 };

    unsigned char unk00;
    signed char texture;     // 0x01 in the texture container of the draw context
    unsigned char flags;     // 0x02
    unsigned char unk03[5];
    unsigned char mirror_x;  // 0x08
    unsigned char mirror_y;  // 0x09
    short mode;              // 0x0a
    union {
        EMP_TEXTURE_RECT rect;              // 0x0c a fixed part
        struct { float scroll_x, scroll_y; };  // 0x0c a part that moves, for each frame
        EMP_TEXTURE_FRAMES frames;          // 0x0c a flip book
    };
};

// Texture of a node with the part of it that is shown.
class EmParticleTexture : public EmListNode<EmParticleTexture> {
public:
    enum {
        FLAG_LOOP = 1,
        FLAG_MIRROR_X = 0x10,
        FLAG_MIRROR_Y = 0x20,
        FLAG_FINISHED = 0x100,
    };

    EmParticleTexture() : m_data(nullptr), m_flags(0), m_time(0), m_frame(0), m_rect(0.0f, 0.0f, 1.0f, 1.0f) {
        memset(m_corners, 0, sizeof(m_corners));
    }

    void Initialize(const EMP_TEXTURE* data, const EmParticleRandom* random);          // sub_18005d870
    void UpdateFrame(EmParticleFixed step, const EmParticleRandom* random);     // sub_18005da50
    void UpdateScroll(EmParticleFixed step);                                    // sub_18005dc20

private:
    void setRect(const EMP_TEXTURE_RECT& rect) {
        m_rect.Set(rect.x, rect.y, rect.x + rect.width, rect.y + rect.height);
    }
    void mirrorX() {
        float left = m_rect.x;
        m_rect.x = m_rect.z;
        m_rect.z = left;
    }
    void mirrorY() {
        float top = m_rect.y;
        m_rect.y = m_rect.w;
        m_rect.w = top;
    }
    // The DLL has this inlined in all three functions; cl /Ob2 leaves one call.
    __forceinline void updateCorners() {
        m_corners[0].u = m_rect.x;
        m_corners[0].v = m_rect.y;
        m_corners[1].u = m_rect.z;
        m_corners[1].v = m_rect.y;
        m_corners[2].u = m_rect.x;
        m_corners[2].v = m_rect.w;
        m_corners[3].u = m_rect.z;
        m_corners[3].v = m_rect.w;
        if (m_data->flags & EMP_TEXTURE::FLAG_TURNED) {
            EmTextureCoord corner = m_corners[1];
            m_corners[1] = m_corners[2];
            m_corners[2] = corner;
        }
    }

public:
    const EMP_TEXTURE* m_data;    // 0x18
    unsigned int m_flags;         // 0x20
    EmParticleFixed m_time;       // 0x24 16.16, in the current frame
    int m_frame;                  // 0x28
    EmVector m_rect;              // 0x30 left, top, right, bottom
    EmTextureCoord m_corners[4];  // 0x40
};
static_assert(sizeof(EmParticleTexture) == 0x60, "EmParticleTexture size");

// Sets the values an animation has a track for; time is in percent. The values
// are four floats for each parameter. sub_180042550
void EvaluateAnimation(float* values, const EMP_ANIMATION* data, EmParticleFixed time);

// Animated values of a node: the first key of every track and how far a random
// number may move it.
class EmParticleAnimation : public EmListNode<EmParticleAnimation> {
public:
    EmParticleAnimation() : m_data(nullptr) {
        memset(m_values, 0, sizeof(m_values) + sizeof(m_random_offsets));
    }

    void Initialize(const EMP_ANIMATION* data, const EmParticleCreateContext* context);  // sub_180048b50
    void Apply(EmParticleNode* node, const EmParticleUpdateContext* context);             // sub_180048c30

    const EMP_ANIMATION* m_data;   // 0x18
    float m_values[3][4];          // 0x20 by parameter and component
    float m_random_offsets[3][4];  // 0x50
};
static_assert(sizeof(EmParticleAnimation) == 0x80, "EmParticleAnimation size");

// Place of one copy of a node.
class EmParticleInstance : public EmListNode<EmParticleInstance> {
public:
    EmParticleInstance()
        : m_position(EmMathConst::vW), m_velocity(EmMathConst::vZero), m_unk80(nullptr), m_buffer(nullptr) {
        m_matrix = EmMathConst::mIdentity;
    }
    // Moves the position by as much as the place moves.
    void SetMatrix(const EmMatrix& matrix) {
        const __m128 moved = _mm_sub_ps(matrix.r[3], m_matrix.r[3]);
        m_position.v = _mm_add_ps(m_position.v, moved);
        m_matrix = matrix;
    }
    ~EmParticleInstance() override {
        if (m_buffer) {
            delete[] m_buffer;
            m_buffer = nullptr;
        }
    }

    EmMatrix m_matrix;     // 0x20
    EmVector m_position;   // 0x60
    EmVector m_velocity;   // 0x70
    EmParticle* m_unk80;   // 0x80 the particle it belongs to
    char* m_buffer;        // 0x88
};
static_assert(sizeof(EmParticleInstance) == 0x90, "EmParticleInstance size");

// Running part of an EMP_NODE. The classes below are named after the type in the
// flags of the node they are made for.
class EmParticleNode : public EmListNode<EmParticleNode> {
public:
    EmParticleNode();  // sub_180046200
    virtual int Initialize(EmParticleCreateContext* context, EmParticleNode* source);  // [1]
    virtual void Finalize();                                                            // [2]
    virtual void Update(const EmParticleUpdateContext* context);  // [3]
    virtual void vf04(const EmParticleUpdateContext* context);    // [4] also an update, with fewer values
    // Sets where a new node starts and its velocity.
    virtual void Place(EmParticleCreateContext* out);
    virtual void DebugDraw(EmParticleDrawContext* context, const ParticleDebugConfig* config);
    virtual unsigned int AddInstance(EmParticleInstance* instance);  // [7] returns its index
    virtual void Reset(const EmParticleUpdateContext* context);      // [8]

    enum { STATE_WAITING = 0, STATE_RUNNING = 1, STATE_FINISHED = 2 };

    // Moves the time on and tells whether the node runs.
    __forceinline int Advance(const EmParticleUpdateContext* context) {
        m_time += context->speed;
        if (m_time.bits < 0) {
            m_state = STATE_WAITING;
        } else if (m_time >= m_life) {
            if (m_flags & EMP_NODE::NODE_FLAG_LOOP) {
                m_time -= m_life;
                m_state = STATE_RUNNING;
            } else {
                m_state = STATE_FINISHED;
            }
        } else {
            m_state = STATE_RUNNING;
        }
        if (m_source && m_source->m_state == STATE_FINISHED) m_source = nullptr;
        return m_time >= context->speed && m_state == STATE_RUNNING;
    }
    // The values at the time of the node: first the ones of the engine, then the
    // ones of the node itself, which start at values.
    __forceinline void Animate(float* values, const EmParticleUpdateContext* context) {
        EmParticleFixed time = m_time * m_life_step * EmParticleFixed::FromInt(100);
        for (EmList<EmParticleAnimation>::Iterator it = m_animations.First(); it != m_animations.Last(); ++it) {
            EvaluateAnimation(it->m_values[0], it->m_data, time);
            it->Apply(this, context);
        }
        EvaluateAnimation(values, &m_data->animation, time);
    }
    __forceinline void UpdateTextures(const EmParticleUpdateContext* context) {
        for (EmList<EmParticleTexture>::Iterator it = m_textures.First(); it != m_textures.Last(); ++it) {
            const EmParticleFixed speed = context->speed;
            switch (it->m_data->mode) {
            case EMP_TEXTURE::MODE_FRAMES: it->UpdateFrame(speed, &context->random); break;
            case EMP_TEXTURE::MODE_SCROLL: it->UpdateScroll(speed); break;
            }
        }
    }

    // How many nodes start now. sub_18005cdc0
    int Emit(const EmParticleUpdateContext* context);

    // The copy with this index, the first one if there is none.
    EmParticleInstance* GetInstance(unsigned int index) {
        unsigned int i = 0;
        for (EmList<EmParticleInstance>::Iterator it = m_instances.First(); it != m_instances.Last(); ++it, ++i) {
            if (i == index) return *it;
        }
        return *m_instances.First();
    }

    EmParticleNode* m_source;                  // 0x18
    const EMP_NODE* m_data;                    // 0x20
    int m_state;                               // 0x28
    float m_emit_time;                         // 0x2c time until the next one starts
    EmParticleFixed m_time;                    // 0x30 negative before the start
    EmParticleFixed m_life;                    // 0x34
    EmParticleFixed m_life_step;               // 0x38 1 / (life - 1)
    unsigned int m_flags;                      // 0x3c
    EmVector m_velocity;                       // 0x40
    EmVector m_position;                       // 0x50
    EmMatrix m_matrix;                         // 0x60
    EmList<EmParticleTexture> m_textures;      // 0x0a0
    EmList<EmParticleAnimation> m_animations;  // 0x0c8
    EmList<EmParticleInstance> m_instances;    // 0x0f0
};

// Any type without a class of its own.
class EmParticleNodeDefault : public EmParticleNode {
public:
    EmParticleNodeDefault() : m_unk120() {}

    EmParticleWork<0xc0> m_unk120;  // 0x120
};

class EmParticleNode000 : public EmParticleNode {
public:
    __forceinline EmParticleNode000()
        : m_unk120(EmMathConst::vW), m_unk130(EmMathConst::vZero), m_unk140(EmMathConst::vOne), m_unk170() {}

    EmFloat4 m_unk120;             // 0x120
    EmFloat4 m_unk130;             // 0x130
    EmFloat4 m_unk140;             // 0x140
    unsigned char m_unk150[0x20];
    EmParticleWork<0x70> m_unk170;  // 0x170
};

// Types 0x100 to 0x104.
// Values that a random number adds to the ones of a node.
struct EmParticleOffsets {
    EmVector position;  // 0x00
    EmVector rotation;  // 0x10
    EmVector size;      // 0x20
    EmColor color;      // 0x30
    EmColor color2;     // 0x40
};

// Types 0x100 to 0x104: the ones that start other nodes from a shape.
class EmParticleNode1 : public EmParticleNode {
public:
    EmParticleNode1();  // sub_180046560
    int Initialize(EmParticleCreateContext* context, EmParticleNode* source) override;
    void Update(const EmParticleUpdateContext* context) override;
    void vf04(const EmParticleUpdateContext* context) override;
    void Reset(const EmParticleUpdateContext* context) override;

    // The values an animation can change, in the order of its parameters.
    EmVector m_local_position;    // 0x120
    EmVector m_rotation;          // 0x130 in degrees
    EmVector m_emit;              // 0x140 what they mean depends on the type
    EmFloat4 m_shape;             // 0x150 sizes of the shape, from the type 0x102 on
    unsigned char m_unk160[0x10];
    EmParticleOffsets m_offsets;  // 0x170 size: random parts of m_emit, color: of m_shape

private:
    __forceinline void setMatrixAlongVelocity();
};

template <int Type>
class EmParticleNode1Of : public EmParticleNode1 {
public:
    EmParticleNode1Of() { memset(m_unk1c0, 0, sizeof(m_unk1c0)); }

    unsigned char m_unk1c0[0x20];  // 0x1c0
};

// Type 0x100: in a cone.
template <>
class EmParticleNode1Of<0x100> : public EmParticleNode1 {
public:
    EmParticleNode1Of() { memset(m_unk1c0, 0, sizeof(m_unk1c0)); }
    int Initialize(EmParticleCreateContext* context, EmParticleNode* source) override;
    void Reset(const EmParticleUpdateContext* context) override;
    void Place(EmParticleCreateContext* out) override;
    void DebugDraw(EmParticleDrawContext* context, const ParticleDebugConfig* config) override;

    unsigned char m_unk1c0[0x20];  // 0x1c0
};

// Type 0x101: from the center to every side.
template <>
class EmParticleNode1Of<0x101> : public EmParticleNode1 {
public:
    EmParticleNode1Of() { memset(m_unk1c0, 0, sizeof(m_unk1c0)); }
    void Place(EmParticleCreateContext* out) override;
    void DebugDraw(EmParticleDrawContext* context, const ParticleDebugConfig* config) override;

    unsigned char m_unk1c0[0x20];  // 0x1c0
};

// Type 0x103: from a circle or a rectangle.
template <>
class EmParticleNode1Of<0x103> : public EmParticleNode1 {
public:
    EmParticleNode1Of() { memset(m_unk1c0, 0, sizeof(m_unk1c0)); }
    int Initialize(EmParticleCreateContext* context, EmParticleNode* source) override;
    void Reset(const EmParticleUpdateContext* context) override;
    void Place(EmParticleCreateContext* out) override;
    void DebugDraw(EmParticleDrawContext* context, const ParticleDebugConfig* config) override;

    unsigned char m_unk1c0[0x20];  // 0x1c0
};

// Type 0x104: from the vertices of a model.
template <>
class EmParticleNode1Of<0x104> : public EmParticleNode1 {
public:
    EmParticleNode1Of() { memset(m_unk1c0, 0, sizeof(m_unk1c0)); }
    int Initialize(EmParticleCreateContext* context, EmParticleNode* source) override;
    void Reset(const EmParticleUpdateContext* context) override;
    void Place(EmParticleCreateContext* out) override;
    void DebugDraw(EmParticleDrawContext* context, const ParticleDebugConfig* config) override;

    unsigned char m_unk1c0[0x20];  // 0x1c0
};

// Type 0x102: from the outline of a circle or a rectangle.
class EmParticleNode102 : public EmParticleNode1 {
public:
    EmParticleNode102() : m_unk1c0(0.1f) { memset(m_unk1c4, 0, sizeof(m_unk1c4)); }
    int Initialize(EmParticleCreateContext* context, EmParticleNode* source) override;
    void Reset(const EmParticleUpdateContext* context) override;
    void Place(EmParticleCreateContext* out) override;
    void DebugDraw(EmParticleDrawContext* context, const ParticleDebugConfig* config) override;

private:
    void placeOnCircle(EmVector* out, const EmParticleCreateContext* context);
    void placeOnRectangle(EmVector* out, const EmParticleCreateContext* context);
    void advance() {
        m_unk1c0 += m_data->emit_step;
        if (m_unk1c0 >= 1.0f) m_unk1c0 -= 1.0f;
    }

public:
    float m_unk1c0;                // 0x1c0 where on the outline, from 0 to 1
    unsigned char m_unk1c4[0x1c];
};

// Types 0x200 to 0x205: the ones with a texture.
class EmParticleNode2 : public EmParticleNode {
public:
    EmParticleNode2();  // sub_180046410
    int Initialize(EmParticleCreateContext* context, EmParticleNode* source) override;
    void Update(const EmParticleUpdateContext* context) override;
    void vf04(const EmParticleUpdateContext* context) override;
    void Reset(const EmParticleUpdateContext* context) override;
    virtual unsigned int GetVertexCount() const;  // [9]
    // Slots 15 to 10: the vertices of one copy of the node.
    virtual void SetVertices(EmParticleVertexP* out, const EmParticleDrawContext* context,
                             const EmParticleInstance* instance);
    virtual void SetVertices(EmParticleVertexPC* out, const EmParticleDrawContext* context,
                             const EmParticleInstance* instance);
    virtual void SetVertices(EmParticleVertexPCT* out, const EmParticleDrawContext* context,
                             const EmParticleInstance* instance);
    virtual void SetVertices(EmParticleVertexPNC* out, const EmParticleDrawContext* context,
                             const EmParticleInstance* instance);
    virtual void SetVertices(EmParticleVertexPNCT* out, const EmParticleDrawContext* context,
                             const EmParticleInstance* instance);
    virtual void SetVertices(EmParticleVertexPNCTT* out, const EmParticleDrawContext* context,
                             const EmParticleInstance* instance);

    // For two triangles: the vertices 0, 1 and 4 are the upper corners and 2, 3 and 5 the
    // lower ones; 3 is at the place of 2 and 4 at that of 1.
    template <class Vertex>
    void SetColors(Vertex* out, float alpha) const;
    void SetTangents(EmParticleVertexPNCTT* out, const EmVector* corners) const;

    // The values an animation can change, in the order of its parameters.
    EmVector m_local_position;    // 0x120
    EmVector m_rotation;          // 0x130 in degrees; w is the speed of the angle
    EmVector m_size;              // 0x140
    EmColor m_color;              // 0x150
    EmColor m_color2;             // 0x160
    EmParticleOffsets m_offsets;  // 0x170
};

// Turn of a node around an axis.
struct EmParticleSpin {
    __forceinline void Initialize(const EMP_NODE* data, const EmParticleRandom& random, EmVector* rotation);
    __forceinline void ResetSpeed(const EMP_NODE* data, const EmParticleRandom& random, EmVector* rotation);
    __forceinline void Update(const EmParticleFixed& step, const EmVector& rotation);

    float angle;         // 0x00 in degrees
    float speed_offset;  // 0x04
    int reverse;         // 0x08
};

class EmParticleNode200 : public EmParticleNode2 {
public:
    EmParticleNode200() {
        m_spin.angle = 0.0f;
        m_spin.speed_offset = 0.0f;
        m_spin.reverse = 0;
        m_sine = 0.0f;
        m_cosine = 1.0f;
        m_unk1d4 = 0;
        m_unk1d8 = 0;
    }
    int Initialize(EmParticleCreateContext* context, EmParticleNode* source) override;
    void Update(const EmParticleUpdateContext* context) override;
    void Reset(const EmParticleUpdateContext* context) override;
    void SetVertices(EmParticleVertexP* out, const EmParticleDrawContext* context,
                     const EmParticleInstance* instance) override;
    void SetVertices(EmParticleVertexPC* out, const EmParticleDrawContext* context,
                     const EmParticleInstance* instance) override;
    void SetVertices(EmParticleVertexPCT* out, const EmParticleDrawContext* context,
                     const EmParticleInstance* instance) override;
    void SetVertices(EmParticleVertexPNC* out, const EmParticleDrawContext* context,
                     const EmParticleInstance* instance) override;
    void SetVertices(EmParticleVertexPNCT* out, const EmParticleDrawContext* context,
                     const EmParticleInstance* instance) override;
    void SetVertices(EmParticleVertexPNCTT* out, const EmParticleDrawContext* context,
                     const EmParticleInstance* instance) override;

    EmParticleSpin m_spin;        // 0x1c0
    float m_sine;                 // 0x1cc
    float m_cosine;               // 0x1d0
    int m_unk1d4;                 // 0x1d4 bit 24 of the flags of the data: upright
    unsigned long long m_unk1d8;  // 0x1d8
};

class EmParticleNode201 : public EmParticleNode2 {
public:
    EmParticleNode201() { memset(m_unk1c0, 0, sizeof(m_unk1c0)); }
    void SetVertices(EmParticleVertexP* out, const EmParticleDrawContext* context,
                     const EmParticleInstance* instance) override;
    void SetVertices(EmParticleVertexPC* out, const EmParticleDrawContext* context,
                     const EmParticleInstance* instance) override;
    void SetVertices(EmParticleVertexPCT* out, const EmParticleDrawContext* context,
                     const EmParticleInstance* instance) override;
    void SetVertices(EmParticleVertexPNC* out, const EmParticleDrawContext* context,
                     const EmParticleInstance* instance) override;
    void SetVertices(EmParticleVertexPNCT* out, const EmParticleDrawContext* context,
                     const EmParticleInstance* instance) override;
    void SetVertices(EmParticleVertexPNCTT* out, const EmParticleDrawContext* context,
                     const EmParticleInstance* instance) override;

    unsigned char m_unk1c0[0x20];  // 0x1c0
};

// Only type 0x202 writes its vertices itself; 0x204 draws a mesh.
template <int Type>
class EmParticleNodeAxisVertices : public EmParticleNode2 {};
template <>
class EmParticleNodeAxisVertices<0x202> : public EmParticleNode2 {
public:
    void SetVertices(EmParticleVertexP* out, const EmParticleDrawContext* context,
                     const EmParticleInstance* instance) override;
    void SetVertices(EmParticleVertexPC* out, const EmParticleDrawContext* context,
                     const EmParticleInstance* instance) override;
    void SetVertices(EmParticleVertexPCT* out, const EmParticleDrawContext* context,
                     const EmParticleInstance* instance) override;
    void SetVertices(EmParticleVertexPNC* out, const EmParticleDrawContext* context,
                     const EmParticleInstance* instance) override;
    void SetVertices(EmParticleVertexPNCT* out, const EmParticleDrawContext* context,
                     const EmParticleInstance* instance) override;
    void SetVertices(EmParticleVertexPNCTT* out, const EmParticleDrawContext* context,
                     const EmParticleInstance* instance) override;
};

// Turns around an axis of the data or a random one.
template <int Type>
class EmParticleNodeAxis : public EmParticleNodeAxisVertices<Type> {
public:
    EmParticleNodeAxis() {
        m_spin.angle = 0.0f;
        m_spin.speed_offset = 0.0f;
        m_spin.reverse = 0;
        m_unk1cc = 0;
        _mm_storeu_ps(&m_axis.x, EmMathConst::vZ.v);
    }
    int Initialize(EmParticleCreateContext* context, EmParticleNode* source) override;
    void Update(const EmParticleUpdateContext* context) override;
    void Reset(const EmParticleUpdateContext* context) override;
    unsigned int GetVertexCount() const override;
    // Type 0x204: puts one instance in its place. sub_1800550b0
    void ApplyMatrix(EmParticleDrawContext* context, EmParticleInstance* instance);

    EmParticleSpin m_spin;  // 0x1c0
    int m_unk1cc;           // 0x1cc
    EmVector m_axis;        // 0x1d0
};

class EmParticleNode203 : public EmParticleNode2 {
public:
    EmParticleNode203() : m_unk1c0(nullptr), m_unk1c8(nullptr), m_unk1d0(0) { memset(m_unk1d4, 0, sizeof(m_unk1d4)); }
    void Reset(const EmParticleUpdateContext* context) override;
    unsigned int GetVertexCount() const override;

    void* m_unk1c0;     // 0x1c0
    union {
        void* m_unk1c8;  // 0x1c8
        struct {
            short m_unk1c8_0[3];
            short m_point_count;  // 0x1ce GUESS: points of the line
        };
    };
    int m_unk1d0;       // 0x1d0
    float m_unk1d4[3];  // 0x1d4
};

class EmParticleNode205 : public EmParticleNode2 {
public:
    EmParticleNode205() {
        m_spin.angle = 0.0f;
        m_spin.speed_offset = 0.0f;
        m_spin.reverse = 0;
        memset(m_unk1cc, 0, sizeof(m_unk1cc));
    }
    int Initialize(EmParticleCreateContext* context, EmParticleNode* source) override;
    void Update(const EmParticleUpdateContext* context) override;
    void Reset(const EmParticleUpdateContext* context) override;
    unsigned int GetVertexCount() const override;

    EmParticleSpin m_spin;        // 0x1c0
    unsigned char m_unk1cc[0x14];  // 0x1cc
};

typedef EmParticleNode1Of<0x100> EmParticleNode100;
typedef EmParticleNode1Of<0x101> EmParticleNode101;
typedef EmParticleNode1Of<0x103> EmParticleNode103;
typedef EmParticleNode1Of<0x104> EmParticleNode104;
typedef EmParticleNodeAxis<0x202> EmParticleNode202;
typedef EmParticleNodeAxis<0x204> EmParticleNode204;
static_assert(sizeof(EmParticleNodeDefault) == 0x1e0 && sizeof(EmParticleNode000) == 0x1e0 &&
              sizeof(EmParticleNode100) == 0x1e0 && sizeof(EmParticleNode102) == 0x1e0 &&
              sizeof(EmParticleNode200) == 0x1e0 && sizeof(EmParticleNode204) == 0x1e0, "EmParticleNode sizes");

// Makes the nodes and the emitters below one node of a particle.
class EmParticleEmitter : public EmListNode<EmParticleEmitter> {
public:
    EmParticleEmitter()
        : m_data(nullptr), m_pools(nullptr), m_unk28(0), m_materials(nullptr), m_unk38(0), m_flags(0) {}
    virtual int Initialize(EmParticleEmitterContext* context, unsigned int* samplers_index);  // [1]
    virtual void Finalize();                                                                  // [2]
    // Returns 0 if there is no node.
    virtual int CreateNode(EmParticleCreateContext* context, EmParticleNode* source);  // [3]
    virtual void Stop();                                          // [4]
    virtual void Update(const EmParticleUpdateContext* context);  // [5]
    virtual void vf06();
    virtual void DebugDraw(EmParticleDrawContext* context, const ParticleDebugConfig* config);  // [7]

    // Nodes of this emitter and of all below it. sub_18005d820
    unsigned int CountNodes() {
        unsigned int count = m_nodes.m_count;
        for (EmParticleEmitter* it = m_children.Begin(); it != m_children.End(); it = m_children.Next(it)) {
            count += it->CountNodes();
        }
        return count;
    }

    // The next ones work on the emitters below this one as well.
    unsigned int AddInstance(EmParticle* instance);                                 // sub_18005d750
    void SetInstanceMatrix(const EmMatrix* matrix, unsigned int instance, int jump);  // sub_18005d490
    void SetMatrix(const EmMatrix* matrix, int jump);                               // sub_18005d3e0
    // These two return 1 once the emitter with the name was found.
    int SetVisible(const char* name, int visible);                                   // sub_18005d580
    int ResetNodes(const char* name, const EmParticleUpdateContext* context);       // sub_18005d670

    // Tells whether this emitter and all below it have finished. sub_18005d2e0
    int UpdateFinished();
    // Finishes every emitter below that has no children. sub_18005d3a0
    void FinishLeaves();

    enum {
        FLAG_AUTO_FINISH = 1 << 0,
        FLAG_STOPPED = 1 << 3,
        FLAG_UNK10 = 1 << 4,  // has had a node
        FLAG_FINISHED = 0x20,
        FLAG_HIDDEN = 1 << 16,
    };
    unsigned int IsVisible() const { return ~(m_flags >> 16) & 1; }

    const EMP_NODE* m_data;               // 0x18
    EmParticlePools* m_pools;             // 0x20
    int m_unk28;                          // 0x28
    EmMaterialContainer* m_materials;      // 0x30
    EmParticleFixed m_unk38;              // 0x38
    unsigned int m_flags;                 // 0x3c
    EmList<EmParticleNode> m_nodes;       // 0x40
    EmList<EmParticleEmitter> m_children; // 0x68
};
static_assert(sizeof(EmParticleEmitter) == 0x90, "EmParticleEmitter size");

// Emitter whose nodes are drawn in batches, the types 0x200 to 0x205.
class EmParticleElementEmitter : public EmParticleEmitter {
public:
    virtual int GetElementCount();  // [8]
    virtual unsigned int GetPrimitiveType();  // [9] a list or a strip of triangles
    virtual int IsApart();          // [10] nonzero: not in one batch with others
    virtual void vf11(EmParticleDrawContext* context);  // also a part of DebugDraw

    int CreateNode(EmParticleCreateContext* context, EmParticleNode* source) override;
    void Update(const EmParticleUpdateContext* context) override;
    void DebugDraw(EmParticleDrawContext* context, const ParticleDebugConfig* config) override;
    // The nodes of the emitters below, which start when a node has finished. sub_18004bf40
    void EmitLast(EmParticleNode* node, const EmParticleUpdateContext* context);
    // Tells whether the configuration shows this type of node. sub_18004c620
    unsigned int IsDebugShown(const EmParticleDrawContext* context, const ParticleDebugConfig* config) const;

    // Begins the material of the elements, returns 0 if they are not drawn. With
    // keep, a material that has begun already goes on.
    int BeginMaterial(EmParticleDrawContext* context, short* material, int keep);
    // Applies the textures of the first node. GUESS. sub_18004c070
    void ApplyTextures(const EmParticleDrawContext* context);
    // A context for one instance, with its matrix as the world matrix. sub_1800546c0
    void BeginInstance(EmParticleDrawContext* out, const EmParticleDrawContext* context, unsigned int instance);
    // Draws strips, one instance after the other with its own matrix.
    template <class Vertex>
    void DrawInstances(EmParticleDrawContext* context, short* material);
    // Draws the mesh of type 0x204 once for each instance of each node.
    void DrawMesh(EmParticleDrawContext* context, short* material);
    // Both write the vertices of all nodes that run and return the end of them.
    template <class Vertex>
    Vertex* SetTriangles(Vertex* out, const EmParticleDrawContext* context);
    template <class Vertex>
    Vertex* SetStrip(Vertex* out, const Vertex* first, const EmParticleDrawContext* context);
};

inline unsigned int EmParticleBatch::GetOrder() const {
    if (m_elements.m_count == 0) return 0;
    return m_elements.Begin()->m_emitter->m_data->unka0;
}
inline bool EmParticleBatch::IsApart() const {
    return m_elements.m_count && m_elements.Begin()->m_emitter->IsApart();
}

// Emitter of one type of node. The types of a group have equal tables, which the
// linker joined.
template <int Type>
class EmParticleEmitterOf : public EmParticleEmitter {
public:
    int Initialize(EmParticleEmitterContext* context, unsigned int* samplers_index) override;
    int CreateNode(EmParticleCreateContext* context, EmParticleNode* source) override;
    void Update(const EmParticleUpdateContext* context) override;
    void DebugDraw(EmParticleDrawContext* context, const ParticleDebugConfig* config) override;
};

// Emitter whose nodes start the nodes of the emitters below it.
class EmParticleNodeEmitter : public EmParticleEmitter {
public:
    int Initialize(EmParticleEmitterContext* context, unsigned int* samplers_index) override;
    int CreateNode(EmParticleCreateContext* context, EmParticleNode* source) override;
    void Update(const EmParticleUpdateContext* context) override;
    void DebugDraw(EmParticleDrawContext* context, const ParticleDebugConfig* config) override;
    // The new nodes of this moment. Returns 0 if one of them cannot be made.
    virtual int Emit(EmParticleNode* node, const EmParticleUpdateContext* context);  // [8]
    // The nodes that start when a node has finished before their time.
    virtual void EmitLast(EmParticleNode* node, const EmParticleUpdateContext* context);  // [9]
};

// Emitter of type 0. Its nodes have no shape: each one starts one node of every
// emitter below it, at the start time of that emitter.
class EmParticleNullEmitter : public EmParticleEmitter {
public:
    int CreateNode(EmParticleCreateContext* context, EmParticleNode* source) override;
    void Update(const EmParticleUpdateContext* context) override;
    void DebugDraw(EmParticleDrawContext* context, const ParticleDebugConfig* config) override;
    // The nodes whose start time has come since the last update. Returns 0 if one of
    // them cannot be made. sub_18004a7e0
    int Emit(EmParticleNode* node, const EmParticleUpdateContext* context);
    // The nodes that start after the end of this one. sub_18004a960
    void EmitLast(EmParticleNode* node, const EmParticleUpdateContext* context);
};
template <> class EmParticleEmitterOf<0x000> : public EmParticleNullEmitter {
public:
    int Initialize(EmParticleEmitterContext* context, unsigned int* samplers_index) override;
};
template <> class EmParticleEmitterOf<0x100> : public EmParticleNodeEmitter {};
template <> class EmParticleEmitterOf<0x101> : public EmParticleNodeEmitter {};
template <> class EmParticleEmitterOf<0x102> : public EmParticleNodeEmitter {};
template <> class EmParticleEmitterOf<0x103> : public EmParticleNodeEmitter {};
template <> class EmParticleEmitterOf<0x104> : public EmParticleNodeEmitter {};

class EmParticle : public ParticleObject, public EmListNode<EmParticle> {
public:
    __declspec(nothrow) EmParticle();  // only stores; LTCG knows it does not throw
    ~EmParticle() override;
    void SetMatrix(const EmMatrix* matrix, int jump) override;
    void vf02(float value) override;
    void SetDelta(float delta) override;
    void SetRandom(const EmRandom* random) override;
    void SetFlags(unsigned int flags) override;
    unsigned int GetFlags() const override;
    int IsFinished() const override;
    void vf08(void* arg0, int arg1) override;
    void ResetNodes(const char* name) override;

    // Both return 0 when a pool ran out. sub_18003d6b0, sub_18003d860
    int Initialize(const EMP_HEADER* data, EmParticlePools* pools, unsigned int seed, float scale,
                   unsigned int first_samplers, EmMaterialContainer* materials);
    int InitializeInstance(EmParticle* source, EmParticlePools* pools, float scale);
    void Release();
    void Update(float delta);
    // Adds a batch to a draw list, to the one there of the same order if it can.
    void CollectBatch(EmList<EmParticleBatch>* list, EmParticleBatch* batch);

    int m_flags;                        // 0x20
    const EMP_HEADER* m_data;           // 0x28
    EmParticlePools* m_pools;           // 0x30
    EmParticleFixed m_speed;            // 0x38
    EmMatrix m_matrix;                  // 0x40
    int m_jump;                         // 0x80 of the last SetMatrix
    float m_scale;                      // 0x84
    float m_unk88;                      // 0x88
    unsigned int m_instance_count;      // 0x8c instances made from this one
    unsigned int m_instance;            // 0x90 set for an instance
    EmParticle* m_source;               // 0x98 what an instance was made from
    float m_depth;                      // 0xa0
    EmParticleRandom m_random;          // 0xa8
    EmList<EmParticleEmitter> m_emitters;  // 0xc0
    EmList<EmParticleBatch> m_batches;     // 0xe8

private:
    void convert(EMP_HEADER* data);
    void updateBatches();
    void addElements(EmParticleBatch* to, const EmParticleBatch* batch);
};
static_assert(sizeof(EmParticle) == 0x110, "EmParticle size");

// Construction in memory of a pool, which is never given back on its own.
struct EmPoolPlace {};
}  // namespace Eva
}  // namespace XG

#pragma warning(push)
#pragma warning(disable : 4291)
__forceinline void* operator new(size_t, XG::Eva::EmPoolPlace, void* memory) { return memory; }

namespace XG {
namespace Eva {

// Fixed-capacity pool with a stack of the free items. The items are destroyed
// but their memory stays. Stride is the size of the largest class kept in it.
template <class T, unsigned int Stride = sizeof(T)>
class EmParticlePool {
public:
    EmParticlePool() : m_memory(nullptr), m_items(nullptr), m_free(nullptr), m_capacity(0), m_used(0), m_peak(0) {}
    ~EmParticlePool() { Release(); }

    // Uses memory, or takes its own from the heap without it.
    void Initialize(unsigned int capacity, void* memory);
    void Release();  // sub_1800132e0

    template <class U>
    __declspec(noinline) U* Create() {
        if (m_used >= m_capacity) return nullptr;
        U* item = new (EmPoolPlace(), m_free[m_used++]) U;
        if (m_peak < m_used) m_peak = m_used;
        return item;
    }
    __declspec(noinline) void Clear() { clear(); }

    template <class U>
    __forceinline U* create() {
        if (m_used >= m_capacity) return nullptr;
        U* item = new (EmPoolPlace(), m_free[m_used++]) U;
        if (m_peak < m_used) m_peak = m_used;
        return item;
    }
    __forceinline void clear() {
        for (unsigned int i = 0; i < m_used; ++i) m_free[i]->~T();
        m_used = 0;
        m_peak = 0;
        for (unsigned int i = 0; i < m_capacity; ++i) m_free[i] = getItem(i);
    }
    __forceinline void Delete(T* item) {
        item->~T();
        --m_used;
        m_free[m_used] = item;
    }

    static unsigned int GetMemorySize(unsigned int count) {
        return count * (Stride + static_cast<unsigned int>(sizeof(T*)));
    }

    T* getItem(unsigned int index) const { return &reinterpret_cast<Item*>(m_items)[index].object(); }

    struct Item {
        T& object() { return *reinterpret_cast<T*>(this); }
        unsigned char bytes[Stride];
    };

    void* m_memory;           // 0x00
    T* m_items;               // 0x08
    T** m_free;               // 0x10
    unsigned int m_capacity;  // 0x18
    unsigned int m_used;      // 0x1c
    unsigned int m_peak;      // 0x20
    void* m_unk28;            // 0x28 not used by any reviewed code
};

class EmParticlePools {
public:
    EmParticlePools();
    ~EmParticlePools();

    void Initialize(const ParticleCounts* counts, void* memory);
    void Reset();

    // These return null when a pool ran out.
    EmParticle* CreateParticle(const EMP_HEADER* data, unsigned int seed, float scale, unsigned int first_samplers,
                               EmMaterialContainer* materials);
    EmParticle* CreateInstance(EmParticle* source, float scale);
    EmParticleEmitter* CreateEmitter(EmParticleEmitterContext* context, unsigned int* samplers_index);
    EmParticleNode* CreateNode(EmParticleCreateContext* context, EmParticleNode* source);
    EmParticleSamplers* CreateSamplers();

    __declspec(noinline) void Delete(EmParticle* particle) { DeleteParticle(particle); }
    void DeleteNode(EmParticleNode* node);
    void DeleteBatch(EmParticleBatch* batch);

    __forceinline void Release() {
        m_particles.Release();
        m_emitters.Release();
        m_nodes.Release();
        m_elements.Release();
        m_samplers.Release();
        m_pool4.Release();
        m_pool5.Release();
        m_draw_batches.Release();
        m_batches.Release();
    }
    __forceinline void DeleteParticle(EmParticle* particle) {
        EmScopedLock lock(m_particle_cs);
        particle->Release();
        m_particles.Delete(particle);
    }
    __forceinline void DeleteEmitter(EmParticleEmitter* emitter) {
        EmScopedLock lock(m_cs);
        emitter->Finalize();
        m_emitters.Delete(emitter);
    }
    __forceinline void deleteBatch(EmParticleBatch* batch) {
        EmScopedLock lock(m_cs);
        m_batches.Delete(batch);
    }
    // A batch of the draw list, null when the pool ran out.
    __forceinline EmParticleBatch* CreateDrawBatch(EmParticleElementEmitter* emitter) {
        EmScopedLock lock(m_cs);
        EmParticleBatch* batch = m_draw_batches.Create<EmParticleBatch>();
        if (!batch) return nullptr;
        batch->m_emitter = emitter;
        batch->m_element_count = 0;
        return batch;
    }
    __forceinline void DeleteSamplers(EmParticleSamplers* samplers) {
        EmScopedLock lock(m_samplers_cs);
        m_samplers.Delete(samplers);
    }
    __forceinline EmParticleInstance* CreateInstanceItem() {
        EmScopedLock lock(m_samplers_cs);
        return m_pool5.Create<EmParticleInstance>();
    }
    __forceinline void ResetDrawBatches() {
        m_cs.Enter();
        m_draw_batches.m_used = 0;
        m_cs.Leave();
    }

    EmParticlePool<EmParticle> m_particles;          // 0x000
    EmParticlePool<EmParticleEmitter> m_emitters;    // 0x030
    EmParticlePool<EmParticleNode, 0x1e0> m_nodes;   // 0x060
    EmParticlePool<EmParticleAnimation> m_pool4;     // 0x090
    EmParticlePool<EmParticleTexture> m_elements;    // 0x0c0
    EmParticlePool<EmParticleSamplers> m_samplers;   // 0x0f0
    EmParticlePool<EmParticleInstance> m_pool5;      // 0x120
    EmParticlePool<EmParticleBatch> m_draw_batches;  // 0x150
    EmParticlePool<EmParticleBatch> m_batches;       // 0x180
    EmCriticalSection m_particle_cs;                 // 0x1b0
    EmCriticalSection m_cs;                          // 0x1d8 emitters and batches
    EmCriticalSection m_samplers_cs;                 // 0x200 samplers and nodes

private:
    EmParticleEmitter* createEmitterOf(unsigned int type);
    EmParticleNode* createNodeOf(unsigned int type);
};
static_assert(sizeof(EmParticlePools) == 0x228, "EmParticlePools size");
#pragma warning(pop)

// Particle data registered for use with a material container.
struct EmParticleResource {
    EmMaterialContainer* materials;  // 0x00
    short type;                      // 0x08
    short first_samplers;            // 0x0a
};

struct EmParticleResourceKey {
    EmParticleResourceKey(const EMP_HEADER* data_, EmMaterialContainer* materials_)
        : data(data_), materials(materials_) {}

    bool operator<(const EmParticleResourceKey& other) const {
        if (data < other.data) return true;
        if (data > other.data) return false;
        if (materials < other.materials) return true;
        return false;
    }

    const EMP_HEADER* data;          // 0x00
    EmMaterialContainer* materials;  // 0x08
};

typedef std::map<EmParticleResourceKey, EmParticleResource, std::less<EmParticleResourceKey>,
                 FixedSizeNodeAllocator<std::pair<const EmParticleResourceKey, EmParticleResource> > >
    EmParticleResourceMap;

// The first particle made from some data, which later ones copy.
struct EmParticleSource {
    const EMP_HEADER* data;
    EmParticle* particle;
};

class EmParticleEngine : public IEmParticleEngine {
public:
    EmParticleEngine();
    ~EmParticleEngine() override;

    int Initialize(const ParticleCounts* counts, void* memory) override;
    void Finalize() override;
    void Clear() override;
    void ClearSources() override;
    ParticleObject* CreateParticle(const void* data, EmMaterialContainer* materials, void* flags_value,
                                   float scale) override;
    void RemoveParticle(ParticleObject* particle) override;
    void RemoveParticles(unsigned int flags, int match) override;
    void StopParticle(ParticleObject* particle) override;
    void StopParticles(unsigned int flags, int match) override;
    void UpdateParticle(ParticleObject* particle) override;
    void UpdateParticles(unsigned int flags, int match) override;
    void DrawParticle(ParticleObject* particle, EmDrawContext* ctx) override;
    void DrawAll(EmDrawContext* ctx, int flags, int match) override;
    unsigned int GetMemorySize(const ParticleCounts* counts) const override;
    void SetMode(int mode) override;
    void SetFrameRate(float fps) override;
    void SetRandomSeed(unsigned int seed) override;
    unsigned int GetRandomSeed() const override;
    int IsInitialized() const override;
    void RegisterResource(int type, EmMaterialContainer* materials, const void* data) override;
    void UnregisterResources() override;
    void DebugDrawParticle(ParticleObject* particle, EmDrawContext* ctx) override;
    void SetDebugConfig(const ParticleDebugConfig* config) override;
    void GetUsedCounts(ParticleCounts* counts) const override;
    void GetPeakCounts(ParticleCounts* counts) const override;
    void GetCapacities(ParticleCounts* counts) const override;
    const ParticleDebugConfig* GetDebugConfig() const override;
    void SetName(const char* name) override;
    const char* GetName() const override;
    void ResetStats() override;
    const ParticleStats* GetStats() const override;

private:
    struct RemoveOperation;
    struct StopOperation;
    struct UpdateOperation;
    struct CollectOperation;

    // Calls operation for the particles whose flags match. The two halves of
    // the flags are compared apart and an empty half stands for all bits.
    template <class Operation>
    void forEach(Operation operation, unsigned int flags, int match);
    void sortParticles(const EmMatrix* view);
    void createSamplers(unsigned int* index, EmMaterialContainer* materials, EmParticleNodeIterator* nodes);
    void clearResources();
    static void endMaterial(EmDrawContext* context, short material);

    EmList<EmParticle> m_particles;            // 0x008
    EmList<EmParticle> m_instances;            // 0x030
    EmList<EmParticleBatch> m_draw_list;       // 0x058
    EmParticlePools m_pools;                   // 0x080
    EmRandom m_random;                         // 0x2a8
    float m_frame_step;                        // 0x2b8
    int m_mode;                                // 0x2bc nonzero: copy particles made from the same data
    int m_initialized;                         // 0x2c0
    std::vector<EmParticleSource> m_sources;   // 0x2c8
    EmCriticalSection m_cs;                    // 0x2e0
    EmParticleSamplersArray m_samplers;        // 0x308
    unsigned int m_samplers_used;              // 0x318
    EmParticleResourceMap* m_resources;        // 0x320
    FixedSizeAllocator* m_resource_allocator;  // 0x328
    std::string m_name;                        // 0x330
    ParticleDebugConfig m_debug_config;        // 0x350
    ParticleStats m_stats;                     // 0x388
};
static_assert(sizeof(EmParticleEngine) == 0x3a8, "EmParticleEngine size");

}  // namespace Eva
}  // namespace XG
