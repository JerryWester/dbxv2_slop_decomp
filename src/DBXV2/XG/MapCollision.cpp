// The collision shapes of the map files.
#include "XG/MapCollision.h"

#include <float.h>
#include <math.h>
#include <new>

#include "Eva/EmMath.h"
#include "Game/Battle/FpfMath.h"
#include "XG/Heap.h"
#include "XG/MapBodyInfo.h"

__declspec(dllimport) void* operator new(size_t size, const char* name, int line, const char* file);
__declspec(dllimport) void* operator new[](size_t size, const char* name, int line, const char* file);
inline void operator delete(void* p, const char*, int, const char*) { XG::HeapFree(p); }
inline void operator delete[](void* p, const char*, int, const char*) { XG::HeapFree(p); }
#define MAP_NEW new (nullptr, -1, nullptr)

// Shared out-of-line members.
namespace std {
extern template basic_string<char>& basic_string<char>::operator=(const char*);  // 0x1402ff400
extern template void basic_string<char>::reserve(size_t);                      // 0x1402aec60
extern template basic_string<char>::~basic_string();                           // 0x140020520
extern template void vector<void*>::_Tidy();                                   // 0x14003e8b0
extern template vector<XG::MapCollisionFile*>::~vector();                      // 0x140070770
}

namespace XG {

// What the physics library gives, as far as it is used here. Sizes only; the
// types stay opaque.
struct MapPhysicsObject {
    static void* operator new(size_t size) {
        MapPhysicsThreadMemory* memory = static_cast<MapPhysicsThreadMemory*>(TlsGetValue(g_1418873e4));
        return memory->m_heap->BlockAlloc(static_cast<int>(size));
    }
    static void operator delete(void* object, size_t size);  // 0x14013ec50
};
struct MapMemoryStream : MapPhysicsObject {
    MapMemoryStream(const void* data, int size, int mode, void* owner);  // 0x140af5920

    unsigned char m_unknown00[0x30];
};
struct MapPackedStream : MapPhysicsObject {
    explicit MapPackedStream(MapMemoryStream* stream);  // 0x140af5400

    unsigned char m_unknown00[0x48];
};
struct MapStreamReader {
    virtual ~MapStreamReader();
};
struct MapStreamType;
extern const MapStreamType g_1414feb50;  // the type of the object that a stream should hold
MapStreamReader* sub_140af2270(MapPackedStream* stream);
bool sub_140ac9350(const MapStreamType* type, const MapStreamType* wanted);  // whether it is that type or derived

struct MapStreamObject {
    void* Get() const { return object && type && sub_140ac9350(type, &g_1414feb50) ? object : nullptr; }

    void* object;
    const MapStreamType* type;
    void* m_unknown10;
};
struct MapStreamReaderPtr {
    MapStreamReaderPtr() : object(nullptr) {}
    ~MapStreamReaderPtr() { delete object; }
    void Reset(MapStreamReader* reader) {
        if (reader != object) {
            delete object;
            object = reader;
        }
    }

    MapStreamReader* object;
};
// The reader of a packed stream, kept while a loader works.
struct MapStreamSource {
    explicit MapStreamSource(MapPackedStream* stream) { m_reader.Reset(sub_140af2270(stream)); }

    MapStreamReaderPtr m_reader;
};
struct MapStreamLoader {
    explicit MapStreamLoader(const MapStreamSource& source);         // 0x140af2df0
    MapStreamLoader(const void* data, size_t size, void* owner);         // 0x140af2d60
    ~MapStreamLoader();                                                  // 0x140af2e70
    MapStreamObject Load(const MapStreamType* type);                     // 0x140af3700
    void* LoadObject() {
        MapStreamObject result = Load(&g_1414feb50);
        return result.Get();
    }

    void* m_unknown00[0xe];
};

inline MapCollisionShape::~MapCollisionShape() {
    if (m_shape) {
        sub_140ab7e60(m_shape);
        m_shape = nullptr;
    }
}

MapCollisionNode::MapCollisionNode() {
    m_name.reserve(0x20);
    m_name = "";
    m_unknown20 = nullptr;
    m_index = 0;
    m_parent = -1;
    m_child = -1;
    m_next = -1;
    m_shape_num = 0;
    m_shapes = nullptr;
    m_unknown48 = nullptr;
}

MapCollisionNode::~MapCollisionNode() { Clear(); }

int MapCollisionNode::Load(int index, const MapCollisionNodeData* data, int bits, const MapCollisionNodeExtra* extra) {
    Clear();
    m_index = index;
    if (data->name) {
        m_name = data->GetName();
    } else {
        m_name = "";
    }
    m_child = data->child;
    m_next = data->next;
    if (m_child != -1) this[m_child - m_index].m_parent = m_index;
    if (m_next != -1) this[m_next - m_index].m_parent = m_parent;
    m_shape_num = data->shape_num;
    if (m_shape_num > 0) {
        m_shapes = MAP_NEW MapCollisionShape[m_shape_num];
        const MapCollisionShapeData* shape = data->GetShapes();
        if (extra) {
            const MapCollisionShapeExtra* shape_extra = extra->GetShapes();
            for (int i = 0; i < m_shape_num; ++i, ++shape, ++shape_extra) m_shapes[i].Load(this, shape, bits, shape_extra);
        } else {
            for (int i = 0; i < m_shape_num; ++i, ++shape) m_shapes[i].Load(this, shape, bits, nullptr);
        }
    }
    const MapCollisionStreams* streams = data->GetStreams();
    if (bits && streams && streams->num > 0) {
        int num = streams->num;
        m_objects.resize(num);
        for (int i = 0; i < num; ++i) {
            const void* stream = streams->GetData(i);
            void* object;
            if (bits == 32) {
                MapMemoryStream* memory = new MapMemoryStream(stream, streams->items[i].size, 2, nullptr);
                MapPackedStream* packed = new MapPackedStream(memory);
                object = MapStreamLoader(MapStreamSource(packed)).LoadObject();
                sub_140ab7e60(memory);
                sub_140ab7e60(packed);
            } else {
                object = MapStreamLoader(stream, streams->items[i].size, nullptr).LoadObject();
            }
            m_objects[i] = object;
        }
    }
    return 1;
}

void MapCollisionNode::Clear() {
    m_index = 0;
    m_name = "";
    m_name.clear();
    if (m_unknown48) {
        sub_140ab7e60(m_unknown48);
        m_unknown48 = nullptr;
    }
    int num = static_cast<int>(m_objects.size());
    for (int i = 0; i < num; ++i) sub_140ab7e60(m_objects[i]);
    m_objects.clear();
    if (m_shapes) {
        delete[] m_shapes;
        m_shapes = nullptr;
        m_shape_num = 0;
    }
}

MapCollisionFile::MapCollisionFile(int index, const MapCollisionFileData* data, int bits,
                                   const MapCollisionFileExtra* extra, int num) {
    m_index = -1;
    m_unknown04 = 0;
    m_name.reserve(0x20);
    m_name = "";
    m_node_num = 0;
    m_nodes = nullptr;
    m_index = index;
    s_files[index] = this;
    Load(data, bits, extra, 0, num);
}

MapCollisionFile::~MapCollisionFile() {
    if (m_index != -1) s_files[m_index] = nullptr;
    m_name.clear();
    if (m_nodes) delete[] m_nodes;
}

MapCollisionFile* MapCollisionFile::Create(const MapCollisionFileData* data, const MapCollisionFileExtra* extra,
                                           int bits, int index, int num) {
    int size = static_cast<int>(s_files.size());
    if (index == -1) {
        for (int i = 0; i < size; ++i) {
            if (!s_files[i]) return MAP_NEW MapCollisionFile(i, data, bits, extra, num);
        }
        s_files.push_back(nullptr);
        return MAP_NEW MapCollisionFile(size, data, bits, extra, num);
    }
    if (index >= size) {
        int missing = index - size;
        for (int i = 0; i <= missing; ++i) s_files.push_back(nullptr);
        return MAP_NEW MapCollisionFile(index, data, bits, extra, num);
    }
    if (s_files[index]) delete s_files[index];
    return MAP_NEW MapCollisionFile(index, data, bits, extra, num);
}

MapCollisionNode* MapCollisionFile::GetNode(int index) const {
    if (index < 0 || index >= m_node_num) return nullptr;
    return &m_nodes[index];
}

void MapCollisionFile::Initialize(int capacity) {
    int size = static_cast<int>(s_files.size());
    for (int i = 0; i < size; ++i) {
        if (s_files[i]) delete s_files[i];
    }
    s_files.~vector();
    new (&s_files) std::vector<MapCollisionFile*>();
    s_files.reserve(capacity);
}

int MapCollisionFile::Load(const MapCollisionFileData* data, int bits, const MapCollisionFileExtra* extra, int first,
                           int num) {
    if (first == 0) {
        if (m_nodes) {
            delete[] m_nodes;
            m_nodes = nullptr;
            m_node_num = 0;
        }
        if (data->name) {
            m_name = data->GetName();
        } else {
            m_name = "";
        }
        m_node_num = data->node_num;
        if (m_node_num > 0) {
            m_nodes = MAP_NEW MapCollisionNode[m_node_num];
            const MapCollisionNodeData* node = data->GetNodes();
            if (extra) {
                const MapCollisionNodeExtra* node_extra = extra->GetNodes();
                for (int i = 0; i < m_node_num; ++i, ++node, ++node_extra) m_nodes[i].Load(i, node, bits, node_extra);
            } else {
                for (int i = 0; i < m_node_num; ++i, ++node) m_nodes[i].Load(i, node, bits, nullptr);
            }
        }
    } else if (first < m_node_num) {
        const MapCollisionNodeData* node = data->GetNodes() + first;
        if (extra) {
            const MapCollisionNodeExtra* node_extra = extra->GetNodes() + first;
            for (int i = first; i < m_node_num; ++i, ++node, ++node_extra) {
                m_nodes[i].Load(i, node, bits, node_extra);
                if (--num == 0) return i == m_node_num - 1;
            }
        } else {
            for (int i = first; i < m_node_num; ++i, ++node) {
                m_nodes[i].Load(i, node, bits, nullptr);
                if (--num == 0) return i == m_node_num - 1;
            }
        }
    }
    return 1;
}

void MapCollisionFile::Finalize() {
    int size = static_cast<int>(s_files.size());
    for (int i = 0; i < size; ++i) {
        if (s_files[i]) delete s_files[i];
    }
    s_files.~vector();
    new (&s_files) std::vector<MapCollisionFile*>();
}

MapCollisionShape* MapCollisionNode::sub_140311090(int index) const {
    if (index < 0 || index >= m_shape_num) return nullptr;
    return &m_shapes[index];
}

void* MapCollisionNode::sub_1403114a0(void* object) {
    m_objects.resize(1, nullptr);
    if (m_objects[0]) {
        sub_140ab7e60(m_objects[0]);
        m_objects[0] = nullptr;
    }
    if (!object) return nullptr;
    return m_objects[0] = object;
}

static inline float Abs(float value) {
    int bits = *reinterpret_cast<int*>(&value) & 0x7fffffff;
    return *reinterpret_cast<float*>(&bits);
}

static inline Eva::EmVector Sub(const Eva::EmVector& a, const Eva::EmVector& b) {
    Eva::EmVector result;
    result.v = _mm_sub_ps(a.v, b.v);
    return result;
}

// Whether two matrices are equal but for the tolerance.
int sub_140312040(const Eva::EmMatrix* a, const Eva::EmMatrix* b, float tolerance) {
    Eva::EmVector d = Sub(a->Row(0), b->Row(0));
    if ((Abs(d.x) > tolerance) | (Abs(d.y) > tolerance) | (Abs(d.z) > tolerance) | (Abs(d.w) > tolerance)) return 0;
    d = Sub(a->Row(1), b->Row(1));
    if ((Abs(d.x) > tolerance) | (Abs(d.y) > tolerance) | (Abs(d.z) > tolerance) | (Abs(d.w) > tolerance)) return 0;
    d = Sub(a->Row(2), b->Row(2));
    if ((Abs(d.x) > tolerance) | (Abs(d.y) > tolerance) | (Abs(d.z) > tolerance) | (Abs(d.w) > tolerance)) return 0;
    d = Sub(a->Row(3), b->Row(3));
    if ((Abs(d.x) > tolerance) | (Abs(d.y) > tolerance) | (Abs(d.z) > tolerance) | (Abs(d.w) > tolerance)) return 0;
    return 1;
}

// One item of the data of a shape: points, triangles or a basic shape.
struct MapCollisionItem {
    const float* GetPoints() const {
        return points ? reinterpret_cast<const float*>(reinterpret_cast<const char*>(this) + points) : nullptr;
    }
    const float* GetTriangles() const {
        return triangles ? reinterpret_cast<const float*>(reinterpret_cast<const char*>(this) + triangles) : nullptr;
    }
    const struct MapCollisionBasicShape* GetBasicShape() const {
        return reinterpret_cast<const MapCollisionBasicShape*>(reinterpret_cast<const char*>(this) + basic_shape);
    }

    unsigned int entry;        // +0x00, of the map file, for its material
    unsigned int basic_shape;  // +0x04, offsets from the start of the item; 0 is none
    int corner_num;            // +0x08, of the triangles
    unsigned int triangles;    // +0x0c, three numbers for each corner
    int point_num;             // +0x10
    unsigned int points;       // +0x14, three numbers for each point
    unsigned char m_unknown18[0xc];
    float radius;  // +0x24
};
static_assert(sizeof(MapCollisionItem) == 0x28, "MapCollisionItem");
struct MapCollisionItems {
    const MapCollisionItem* GetItems() const {
        return items ? reinterpret_cast<const MapCollisionItem*>(reinterpret_cast<const char*>(this) + items) : nullptr;
    }

    int num;
    unsigned int items;
};
struct MapCollisionBasicShape {
    int kind;           // 1 box, 2 ball, 3 cylinder, 4 capsule
    float position[3];  // +0x04
    float rotation[3];  // +0x10, radians
    float size[7];      // +0x1c, half edges, or a radius and two ends
};

// The parts of a compound shape and the lists of the library. The same types
// are in MapAttachment.cpp.
union MapTransform {
    MapVector4 v[4];
    float m[4][4];
};
extern const MapVector4 g_1414c6b90[4];  // the unit transform
extern const MapVector4 dat_1414c69f0;   // a scale of one
struct MapShapeTag {
    MapShapeTag() {}

    unsigned short value;
};
struct MapShapePart {
    MapShapePart() {
        const __m128 r0 = g_1414c6b90[0].v;
        const __m128 r1 = g_1414c6b90[1].v;
        const __m128 r2 = g_1414c6b90[2].v;
        const __m128 r3 = g_1414c6b90[3].v;
        _mm_storeu_ps(m_transform.m[0], r0);
        _mm_storeu_ps(m_transform.m[1], r1);
        _mm_storeu_ps(m_transform.m[2], r2);
        _mm_storeu_ps(m_transform.m[3], r3);
        _mm_storeu_ps(reinterpret_cast<float*>(&m_scale), dat_1414c69f0.v);
        m_shape.object = nullptr;
        m_tag = 0xffff;
        m_unknown5a = 0xffff;
        reinterpret_cast<unsigned int*>(&m_transform)[3] = 0x3f000040;
        sub_140ab9340(m_rest, 0, 0x1e);
    }
    static void* operator new(size_t, void* memory) { return memory; }
    static void operator delete(void*, void*) {}
    static void sub_140ab9340(void* data, int value, int size);  // fills
    void sub_140c8d050(const void* shape);                       // takes the shape
    void sub_140c8d090(const MapTransform& transform);           // places it

    MapTransform m_transform;
    MapVector4 m_scale;     // +0x40
    MapPhysicsRef m_shape;  // +0x50
    unsigned short m_tag;   // +0x58
    unsigned short m_unknown5a;
    unsigned char m_rest[0x24];  // +0x5c
};
static_assert(sizeof(MapShapePart) == 0x80, "MapShapePart");
struct MapListAllocator;
MapListAllocator* sub_140ab7dc0();
void sub_140ab8440(MapListAllocator* allocator, void* list, int size);  // makes room for one more
struct MapListResult {
    MapListResult() {}
    int value;
};
MapListResult sub_140ab8380(MapListAllocator* allocator, void* list, int capacity, int size);  // makes room
struct MapShapeParts {
    static __forceinline void Construct(MapShapePart* parts, int num) {
        for (int i = 0; i < num; ++i) new (&parts[i]) MapShapePart;
    }
    __forceinline MapShapePart& Add() {
        MapListAllocator* allocator = sub_140ab7dc0();
        if (m_num == static_cast<int>(m_capacity & 0x3fffffff)) {
            sub_140ab8440(allocator, this, sizeof(MapShapePart));
        }
        Construct(m_parts + m_num, 1);
        return m_parts[m_num++];
    }

    MapShapePart* m_parts;
    int m_num;
    unsigned int m_capacity;
};
struct MapPointList {
    static int Larger(int a, int b) { return a < b ? b : a; }
    // Expanded wherever it is used. GUESS: the headers of the library force that, as for Add.
    __forceinline void Append(const float* values, int num) {
        MapListAllocator* allocator = sub_140ab7dc0();
        const int new_num = m_num + num;
        const int capacity = static_cast<int>(m_capacity & 0x3fffffff);
        if (new_num > capacity) sub_140ab8380(allocator, this, Larger(new_num, capacity * 2), sizeof(float));
        float* target = m_values + m_num;
        for (int i = 0; i < num; ++i) target[i] = values[i];
        m_num = new_num;
    }

    float* m_values;  // three for each point
    int m_num;
    unsigned int m_capacity;
};

// How often an entry of the map file was met while the shapes were placed.
struct MapEntryCount {
    unsigned int m_entry;
    unsigned int m_count;
};
static inline Eva::EmVector TransformPosition(const Eva::EmVector& p, const Eva::EmMatrix& m) {
    Eva::EmVector result;
    result.v = _mm_add_ps(_mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(p.x), m.r[0]), _mm_mul_ps(_mm_set1_ps(p.y), m.r[1])),
                                     _mm_mul_ps(_mm_set1_ps(p.z), m.r[2])),
                          m.r[3]);
    return result;
}

static inline Eva::EmVector ToPoint(const Eva::EmVector& v) { return Eva::EmVector(v.x, v.y, v.z, 0.0f); }

static inline Eva::EmMatrix MakeRotation(const Eva::EmVector& angles) {
    Eva::EmMatrix m = Eva::EmMathConst::mIdentity;
    const float sin_x = sinf(angles.x), cos_x = cosf(angles.x);
    const float sin_y = sinf(angles.y), cos_y = cosf(angles.y);
    const float sin_z = sinf(angles.z), cos_z = cosf(angles.z);
    m.m[0][0] = cos_z * cos_y;
    m.m[0][1] = sin_z * cos_y;
    m.m[0][2] = -sin_y;
    m.m[1][0] = cos_z * (sin_y * sin_x) - sin_z * cos_x;
    m.m[1][1] = sin_z * (sin_y * sin_x) + cos_z * cos_x;
    m.m[1][2] = cos_y * sin_x;
    m.m[2][0] = sin_y * cos_x * cos_z + sin_z * sin_x;
    m.m[2][1] = sin_z * sin_y * cos_x - cos_z * sin_x;
    m.m[2][2] = cos_y * cos_x;
    return m;
}

struct MapShapeObject {
    unsigned char m_unknown00[0x20];
    __int64 m_user_data;  // +0x20
};
static inline void AddPart(MapShapeParts* parts, void* object, const MapCollisionItem* item, const MapTransform& transform,
                           const MapShapeTag* tag) {
    static_cast<MapShapeObject*>(object)->m_user_data = static_cast<int>(item->entry);
    MapShapePart& part = parts->Add();
    part.sub_140c8d050(object);
    part.sub_140c8d090(transform);
    part.m_tag = tag->value;
    sub_140ab7e60(object);
}

// Adds a shape of the file at a place: points or triangles to the first list,
// whose entries of the map file are counted, basic shapes to the second.
void sub_1403122e0(const MapNode::Attachment::Resource* resource, void* arg1, void* arg2, const Eva::EmMatrix* matrix,
                   const MapShapeTag* tag, void* arg6, int triangles) {
    MapPointList* points = static_cast<MapPointList*>(arg1);
    MapShapeParts* parts = static_cast<MapShapeParts*>(arg2);
    std::vector<MapEntryCount>* counts = static_cast<std::vector<MapEntryCount>*>(arg6);
    const MapCollisionItems* data = reinterpret_cast<const MapCollisionItems*>(resource->m_data);
    const int num = data->num;
    if (num <= 0) return;
    const MapCollisionItem* item = data->GetItems();
    for (int i = 0; i < num; ++i, ++item) {
        if (!item->basic_shape) {
            if (!triangles) {
                if (item->point_num <= 0) continue;
                if (points) {
                    const float* values = item->GetPoints();
                    const int first = points->m_num;
                    points->Append(values, item->point_num * 3);
                    if (!sub_140312040(matrix, &Eva::EmMathConst::mIdentity, FLT_EPSILON)) {
                        float* p = points->m_values + first;
                        const int point_num = item->point_num;
                        for (int k = 0; k < point_num; ++k, p += 3) {
                            Eva::EmVector q = TransformPosition(Eva::EmVector(p[0], p[1], p[2], 1.0f), *matrix);
                            p[0] = q.x;
                            p[1] = q.y;
                            p[2] = q.z;
                        }
                    }
                }
                const unsigned int entry = item->entry;
                bool found = false;
                for (auto it = counts->begin(); it != counts->end(); ++it) {
                    if (it->m_entry == entry) {
                        ++it->m_count;
                        found = true;
                        break;
                    }
                }
                if (!found) {
                    MapEntryCount count = {entry, 1};
                    counts->push_back(count);
                }
            } else {
                const int corner_num = item->corner_num;
                if (points && item->GetTriangles()) {
                    const int first = points->m_num;
                    points->Append(item->GetTriangles(), corner_num * 3);
                    if (!sub_140312040(matrix, &Eva::EmMathConst::mIdentity, FLT_EPSILON)) {
                        float* p = points->m_values + first;
                        for (int k = 0; k < corner_num; ++k, p += 3) {
                            Eva::EmVector q = TransformPosition(Eva::EmVector(p[0], p[1], p[2], 1.0f), *matrix);
                            p[0] = q.x;
                            p[1] = q.y;
                            p[2] = q.z;
                        }
                    }
                }
                const unsigned int entry = item->entry;
                bool found = false;
                for (auto it = counts->begin(); it != counts->end(); ++it) {
                    if (it->m_entry == entry) {
                        ++it->m_count;
                        found = true;
                        break;
                    }
                }
                if (!found) {
                    MapEntryCount count = {entry, 1};
                    counts->push_back(count);
                }
            }
            continue;
        }
        const MapCollisionBasicShape* shape = item->GetBasicShape();
        const Eva::EmVector position(shape->position[0], shape->position[1], shape->position[2], 1.0f);
        const Eva::EmVector rotation(shape->rotation[0], shape->rotation[1], shape->rotation[2], 0.0f);
        const Eva::EmMatrix turn = MakeRotation(rotation);
        Eva::EmMatrix local;
        local.r[0] = turn.r[0];
        local.r[1] = turn.r[1];
        local.r[2] = turn.r[2];
        local.r[3] = position.v;
        const Eva::EmMatrix world = *Game::Battle::PostMultiplyMatrix(&local, matrix);
        MapTransform transform;
        for (int row = 0; row < 3; ++row) {
            transform.m[row][0] = world.m[row][0];
            transform.m[row][1] = world.m[row][1];
            transform.m[row][2] = world.m[row][2];
        }
        transform.v[3].v = ToPoint(world.Row(3)).v;
        // The ball and the capsule hold their place themselves and get the transform too.
        switch (shape->kind) {
            case 1: {
                const Eva::EmVector half_edges(shape->size[0], shape->size[1], shape->size[2], 0.0f);
                AddPart(parts, sub_140ca06d0(half_edges, item->radius, MapShapeConfig()), item, transform, tag);
                break;
            }
            case 2: {
                const Eva::EmVector center = ToPoint(position);
                const float radius = shape->size[0];
                MapSphereShape* sphere = new MapSphereShape(center, radius);
                sphere->m_size = sizeof(MapSphereShape);
                AddPart(parts, sphere, item, transform, tag);
                break;
            }
            case 3: {
                const Eva::EmVector point(shape->size[0], shape->size[2], shape->size[0], 0.0f);
                AddPart(parts, sub_140ca0b10(point, 16, item->radius, MapShapeConfig()), item, transform, tag);
                break;
            }
            case 4: {
                Eva::EmVector a(shape->size[1], shape->size[2], shape->size[3], 0.0f);
                Eva::EmVector b(shape->size[4], shape->size[5], shape->size[6], 0.0f);
                a = TransformPosition(a, world);
                b = TransformPosition(b, world);
                const Eva::EmVector end_b = ToPoint(b);
                const Eva::EmVector end_a = ToPoint(a);
                const float radius = shape->size[0];
                const int size = sub_140c899e0(8, 6, 0x18, 0x80);
                MapCapsuleShape* capsule = new (size) MapCapsuleShape(end_a, end_b, radius);
                capsule->m_size = static_cast<unsigned short>(size);
                AddPart(parts, capsule, item, transform, tag);
                break;
            }
        }
    }
}

}  // namespace XG
