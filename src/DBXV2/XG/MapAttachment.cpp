// What hangs on the nodes of a map object: a shape with its layer and material.
#include "XG/MapBodyInfo.h"
#include "XG/MapNode.h"
#include "XG/MapObject.h"
#include "XG/MapWorld.h"

// How often an entry of the map file was met while the shapes were placed. GUESS: names.
namespace XG {
struct MapEntryCount {
    unsigned int m_entry;
    unsigned int m_count;
};
}  // namespace XG
extern template void std::vector<XG::MapEntryCount>::_Tidy();  // sub_14003e8b0

namespace XG {

using Eva::EmMathConst;
using Eva::EmMatrix;
using Eva::EmVector;

// A shape of the physics library, as far as it is read here.
struct MapPartShape {
    // GUESS: the types 2 and 3 have no size of their own.
    bool CanScale() const {
        if (m_type == 2) return false;
        if (m_type == 3) return false;
        return true;
    }

    unsigned char m_unknown00[0x12];
    unsigned char m_type;  // +0x12
};
MapPartShape* sub_140309410(MapPartShape* shape, const EmVector* scale);  // GUESS: makes the shape in another size

void sub_140ab7df0(void* object);  // adds a reference

union MapTransform {
    MapVector4 v[4];
    float m[4][4];
};
extern const MapVector4 g_1414c6b90[4];  // the unit transform
extern const MapVector4 dat_1414c69f0;   // a scale of one

// What a part of a compound shape is told about its layer and material.
struct MapShapeTag {
    MapShapeTag() {}

    unsigned short value;
};

// One part of a compound shape.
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
        sub_140ab9340(&m_rest, 0, sizeof(m_rest));
    }
    // The whole shape at the origin. Expanded in PlaceBreakShape (twice) and in PhysVarChar::AddShape.
    // GUESS: forced, as Add is.
    __forceinline explicit MapShapePart(const void* shape) {
        m_transform.v[0].v = g_1414c6b90[0].v;
        m_transform.v[1].v = g_1414c6b90[1].v;
        m_transform.v[2].v = g_1414c6b90[2].v;
        m_transform.v[3].v = g_1414c6b90[3].v;
        m_scale.v = dat_1414c69f0.v;
        m_shape.object = nullptr;
        m_tag = 0xffff;
        m_unknown5a = 0xffff;
        reinterpret_cast<unsigned int*>(&m_transform)[3] = 0x3f000040;
        sub_140ab9340(&m_rest, 0, sizeof(m_rest));
        sub_140c8d050(shape);
        sub_140c8d090(*reinterpret_cast<const MapTransform*>(g_1414c6b90));
    }
    MapShapePart(const MapShapePart& other) {
        const __m128 r0 = other.m_transform.v[0].v;
        const __m128 r1 = other.m_transform.v[1].v;
        const __m128 r2 = other.m_transform.v[2].v;
        const __m128 r3 = other.m_transform.v[3].v;
        m_transform.v[0].v = r0;
        m_transform.v[1].v = r1;
        m_transform.v[2].v = r2;
        m_transform.v[3].v = r3;
        m_scale.v = other.m_scale.v;
        m_shape.object = other.m_shape.object;
        if (m_shape.object) sub_140ab7df0(m_shape.object);
        m_tag = other.m_tag;
        m_unknown5a = other.m_unknown5a;
        m_rest = other.m_rest;
    }
    static void* operator new(size_t, void* memory) { return memory; }
    static void operator delete(void*, void*) {}
    static void sub_140ab9340(void* data, int value, int size);  // fills
    void sub_140c8d050(const void* shape);                       // takes the shape
    void sub_140c8d090(const MapTransform& transform);           // places it
    void sub_140c8d150(const EmVector& scale, int arg2);         // sets its size

    MapTransform m_transform;
    MapVector4 m_scale;     // +0x40
    MapPhysicsRef m_shape;  // +0x50
    unsigned short m_tag;   // +0x58
    unsigned short m_unknown5a;
    struct Rest {
        unsigned char m_unknown5c[4];
        unsigned char m_free;  // +0x60, GUESS: a place without a part
        unsigned char m_unknown61[0x19];
    } m_rest;  // +0x5c
    unsigned char m_unknown7a[6];
};
static_assert(sizeof(MapShapePart) == 0x80, "MapShapePart");

struct MapListAllocator {
    virtual void vf00();
    virtual void vf08();
    virtual void vf10();
    virtual void vf18();
    virtual void Free(void* memory, int size);
};
MapListAllocator* sub_140ab7dc0();
void sub_140ab8440(MapListAllocator* allocator, void* list, int size);  // makes room for one more

struct MapShapeParts {
    // Both are expanded wherever such a list grows. GUESS: the headers of the library force that.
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
struct MapListResult {
    MapListResult() {}
    int value;
};
MapListResult sub_140ab8380(MapListAllocator* allocator, void* list, int capacity, int size);  // makes room
void sub_140af5dc0(void* to, const void* from, __int64 size);                                  // moves memory

// The same lists with their memory.
struct MapShapePartList : MapShapeParts {
    MapShapePartList() {
        m_parts = nullptr;
        m_num = 0;
        m_capacity = 0x80000000;
    }
    void Append(const MapShapePart& part) {
        MapListAllocator* allocator = sub_140ab7dc0();
        if (m_num == static_cast<int>(m_capacity & 0x3fffffff)) {
            sub_140ab8440(allocator, this, sizeof(MapShapePart));
        }
        void* memory = m_parts + m_num;
        new (memory) MapShapePart(part);
        m_num = m_num + 1;
    }
    static int Larger(int a, int b) { return a < b ? b : a; }
    void InsertFirst(const MapShapePart& part) {
        MapListAllocator* allocator = sub_140ab7dc0();
        const int old_num = m_num;
        const int num = old_num + 1;
        const int capacity = static_cast<int>(m_capacity & 0x3fffffff);
        if (num > capacity) {
            sub_140ab8380(allocator, this, Larger(num, capacity * 2), sizeof(MapShapePart));
        }
        sub_140af5dc0(m_parts + 1, m_parts, static_cast<__int64>(old_num) * sizeof(MapShapePart));
        MapShapePart* parts = m_parts;
        const MapShapePart* source = &part;
        for (int i = 0; i < 1; ++i) new (&parts[i]) MapShapePart(source[i]);
        m_num = num;
    }
    // Retail expands this cleanup in eleven functions of several units. GUESS: forced, as Add is.
    __forceinline ~MapShapePartList() {
        MapListAllocator* allocator = sub_140ab7dc0();
        MapShapePart* parts = m_parts;
        for (int i = m_num - 1; i >= 0; --i) parts[i].~MapShapePart();
        m_num = 0;
        if (static_cast<int>(m_capacity) >= 0) {
            const int size = static_cast<int>(m_capacity & 0x3fffffff) * static_cast<int>(sizeof(MapShapePart));
            allocator->Free(m_parts, size);
        }
    }
};
struct MapPointList {
    MapPointList() : m_values(nullptr), m_num(0), m_capacity(0x80000000) {}
    ~MapPointList() {
        MapListAllocator* allocator = sub_140ab7dc0();
        m_num = 0;
        if (static_cast<int>(m_capacity) >= 0) {
            const int size = static_cast<int>(m_capacity & 0x3fffffff) * static_cast<int>(sizeof(float));
            allocator->Free(m_values, size);
        }
    }

    float* m_values;  // three for each point
    int m_num;
    unsigned int m_capacity;
};

struct MapEntryCounts : std::vector<MapEntryCount> {
    MapEntryCounts() { reserve(8); }
};
// The node resource with the shapes made for its fragments so far.
struct MapNodeShapes : MapNodeResource {
    unsigned char m_unknown38[0x18];
    std::vector<MapShape*> m_shapes;  // +0x50
};
static_assert(offsetof(MapNodeShapes, m_shapes) == 0x50, "MapNodeShapes::m_shapes");
void sub_1403114a0(const MapNodeResource* resource, void* shape);  // GUESS: keeps the shape for the next node
// A list of points for the library.
struct MapPointView {
    MapPointView(const float* values, int num) {
        m_values = values;
        m_stride = 3 * sizeof(float);
        m_num = num / 3;
    }

    const float* m_values;
    int m_num;
    int m_stride;
};
// GUESS: the hull around the points.
struct MapHullShape {
    unsigned char m_unknown00[0x20];
    __int64 m_user_data;  // +0x20
};
MapHullShape* sub_140c9ff70(const MapPointView& points, float radius, const MapShapeConfig& config);

// A counted object of the library.
struct MapPhysicsBaseObject {
    virtual ~MapPhysicsBaseObject();  // 0x140ab7dd0
};
struct MapPhysicsObject : MapPhysicsBaseObject {
    virtual ~MapPhysicsObject() {}

    unsigned int m_size_and_references = 0x1ffff;  // +0x08
};

// GUESS: which tag a material of the world gives to a shape.
struct MapMaterialTags : MapPhysicsObject {
    static void* operator new(size_t size) { return AllocPhysics(static_cast<int>(size)); }
    static void operator delete(void*, size_t) {}
    MapShapeTag sub_140cb0f10(MapMaterialId material) const;

    void* m_entries = nullptr;  // +0x10
    int m_num = 0;
    unsigned int m_capacity = 0x80000000;
};
static_assert(sizeof(MapMaterialTags) == 0x20, "allocation size");

// A shape made of parts, and what it is made from.
struct MapCompoundInfo {
    MapCompoundInfo(const MapShapePart* parts, int num, int arg3);  // 0x140c8d310

    void* m_unknown00[5];  // GUESS: size
};
struct MapCompoundShape {
    static void* operator new(size_t size) { return AllocPhysics(static_cast<int>(size)); }
    static void operator delete(void*, size_t) {}
    explicit MapCompoundShape(const MapCompoundInfo& info);  // 0x140c8ea90

    unsigned char m_unknown00[0x12];
    unsigned char m_type;  // +0x12, 12 for this kind
    unsigned char m_unknown13[0x5d];
    const MapShapePart* m_parts;  // +0x70
    int m_num;                    // +0x78
    unsigned char m_unknown7c[0x64];
};
static_assert(sizeof(MapCompoundShape) == 0xe0, "allocation size");
struct MapShapeTags : MapShapeTable {
    void sub_140caaa90(void* shape, MapMaterialTags* tags);  // GUESS: keeps the tags of a shape
};

// The names of the materials of a map file.
struct MapMaterialNames : MapWorld {
    void sub_140345910(int index, std::string* name) const;
};

// Adds the shape at a place. GUESS: arg1 and arg2 are the lists that Create fills.
void sub_1403122e0(const MapNode::Attachment::Resource* resource, void* arg1, void* arg2, const EmMatrix* matrix,
                   const MapShapeTag* tag, void* arg6, int arg7);

namespace {

inline MapVector4 ToPoint(const EmVector& v) {
    MapVector4 result;
    result.v = _mm_setr_ps(v.x, v.y, v.z, 0.0f);
    return result;
}
inline void SetTransform(MapTransform* out, const EmMatrix& matrix) {
    out->m[0][0] = matrix.m[0][0];
    out->m[0][1] = matrix.m[0][1];
    out->m[0][2] = matrix.m[0][2];
    out->m[1][0] = matrix.m[1][0];
    out->m[1][1] = matrix.m[1][1];
    out->m[1][2] = matrix.m[1][2];
    out->m[2][0] = matrix.m[2][0];
    out->m[2][1] = matrix.m[2][1];
    out->m[2][2] = matrix.m[2][2];
    out->v[3] = ToPoint(matrix.Row(3));
}
inline unsigned short MakeTag(int layer, unsigned short material) {
    const int group = (layer & 0x3f) << 8;
    const unsigned short low = material & 0xff;
    return static_cast<unsigned short>(group) | low;
}

}  // namespace

// GUESS: the library counts the places in an int and names a part by the low half of it.
struct MapPartIndex {
    explicit MapPartIndex(int index) : value(index) {}
    short Part() const { return *reinterpret_cast<const short*>(&value); }

    int value;
};

// Walks over the places of a compound shape that hold a part.
struct MapPartIterator {
    explicit MapPartIterator(const MapCompoundShape* shape) : m_shape(shape), m_index(-1) { Find(0); }
    bool IsValid() const { return m_index.value != -1; }
    const MapShapePart& Get() const { return m_shape->m_parts[m_index.Part()]; }
    void Next() { Find(m_index.value + 1); }
    void Find(int first) {
        const int num = m_shape->m_num;
        for (m_index = MapPartIndex(first); m_index.value < num; m_index = MapPartIndex(m_index.value + 1)) {
            if (!Get().m_rest.m_free) return;
        }
        m_index = MapPartIndex(-1);
    }

    const MapCompoundShape* m_shape;
    MapPartIndex m_index;
};

MapNode::Attachment::Attachment() {
    m_node = nullptr;
    m_resource = nullptr;
    m_index = 0x7fff;
    m_data = nullptr;
}

void MapNode::Attachment::Create(MapShapeParts* parts, std::vector<Attachment*>* attachments,
                                 const MapNamedMaterials* materials, const MapMaterialTags* tags) {
    MapTransform transform;
    SetTransform(&transform, m_node->m_matrix);
    const int index = parts->m_num;
    m_index = static_cast<short>(index);
    MapShapePart& part = parts->Add();
    part.sub_140c8d050(m_resource->GetShape());
    part.sub_140c8d090(transform);
    if (materials) {
        const MapMaterialNames* names = static_cast<const MapMaterialNames*>(m_node->m_object->m_world);
        std::string name;
        names->sub_140345910(m_data->m_material, &name);
        const MapMaterialId material = materials->GetMaterial(name.c_str());
        const MapShapeTag tag = tags->sub_140cb0f10(material);
        part.m_tag = MakeTag(m_data->m_layer, tag.value);
    } else {
        part.m_tag = static_cast<unsigned short>((m_data->m_layer & 0x3f) << 8) | 0xff;
    }
    attachments->push_back(this);
}

void MapNode::Attachment::Place(void* arg1, void* arg2, const EmMatrix* matrix, const MapNamedMaterials* materials,
                                const MapMaterialTags* tags, void* arg6, int arg7, int layer) {
    if (!m_resource->m_shape) return;
    const MapMaterialNames* names = static_cast<const MapMaterialNames*>(m_node->m_object->m_world);
    std::string name;
    names->sub_140345910(m_data->m_material, &name);
    const MapMaterialId id = materials->GetMaterial(name.c_str());
    const MapShapeTag material = tags->sub_140cb0f10(id);
    if (layer == -1) layer = !m_data ? 0 : m_data->m_layer;
    MapShapeTag tag;
    tag.value = MakeTag(layer, material.value);
    sub_1403122e0(m_resource, arg1, arg2, matrix, &tag, arg6, arg7);
}

void MapNode::Attachment::CreateScaled(MapShapeParts* parts, std::vector<Attachment*>* attachments,
                                       const MapNamedMaterials* materials, const EmMatrix* matrix,
                                       const EmVector* scale, const MapMaterialTags* tags) {
    MapTransform transform;
    SetTransform(&transform, *matrix);
    MapShapePart& part = parts->Add();
    part.sub_140c8d090(transform);
    MapPartShape* shape = static_cast<MapPartShape*>(m_resource->m_shape);
    const EmVector& one = EmMathConst::vOne;
    if (scale->x == one.x && scale->y == one.y && scale->z == one.z && scale->w == one.w) {
        part.sub_140c8d050(shape);
    } else if (shape->m_type == 0xc) {
        part.sub_140c8d050(sub_140309410(shape, scale));
    } else {
        part.sub_140c8d050(shape);
        if (shape->CanScale()) {
            EmVector size;
            size.v = _mm_setr_ps(scale->x, scale->y, scale->z, 0.0f);
            part.sub_140c8d150(size, 0);
        }
    }
    if (materials) {
        const MapMaterialNames* names = static_cast<const MapMaterialNames*>(m_node->m_object->m_world);
        std::string name;
        names->sub_140345910(m_data->m_material, &name);
        const MapMaterialId material = materials->GetMaterial(name.c_str());
        const MapShapeTag tag = tags->sub_140cb0f10(material);
        part.m_tag = MakeTag(m_data->m_layer, tag.value);
    } else {
        part.m_tag = static_cast<unsigned short>((m_data->m_layer & 0x3f) << 8) | 0xff;
    }
    attachments->push_back(this);
}

void MapNode::Attachment::Query(MapShapeParts* parts, const EmMatrix* matrix, const MapNamedMaterials* materials,
                                const MapMaterialTags* tags, int layer) {
    const void* shape = m_resource->m_shape;
    if (!shape) return;
    MapTransform transform;
    SetTransform(&transform, *matrix);
    const MapMaterialNames* names = static_cast<const MapMaterialNames*>(m_node->m_object->m_world);
    std::string name;
    names->sub_140345910(m_data->m_material, &name);
    const MapMaterialId id = materials->GetMaterial(name.c_str());
    const MapShapeTag tag = tags->sub_140cb0f10(id);
    MapShapePart& part = parts->Add();
    part.sub_140c8d050(shape);
    part.sub_140c8d090(transform);
    int group = 0;
    if (layer == -1) {
        if (m_data) group = m_data->m_layer;
    } else {
        group = layer;
    }
    part.m_tag = MakeTag(group, tag.value);
}

void MapNode::Attachment::Initialize(const Resource* resource, const MapNodeAttachmentData* data, MapNode* node) {
    m_node = node;
    m_resource = resource;
    m_data = data;
}

// The shape of the body: the one of the only attachment, or all of them as one.
MapShape* MapNode::CreateShape(MapPhysicsWorld* physics) {
    if (m_shape || m_attachment_num == 0) return m_shape;
    if (m_attachment_num > 1) {
        const MapMaterialNames* names = static_cast<const MapMaterialNames*>(m_object->m_world);
        MapMaterialTags* tags = new MapMaterialTags;
        MapShapePartList parts;
        for (int i = 0; i < m_attachment_num; ++i) {
            const MapCompoundShape* shape = m_attachments[i].m_resource
                                                ? static_cast<const MapCompoundShape*>(m_attachments[i].m_resource->m_shape)
                                                : nullptr;
            std::string name;
            names->sub_140345910(!m_attachments[i].m_data ? -1 : m_attachments[i].m_data->m_material, &name);
            const MapMaterialId id = static_cast<MapNamedMaterials*>(physics)->GetMaterial(name.c_str());
            const MapShapeTag tag = tags->sub_140cb0f10(id);
            if (shape->m_type != 12) {
                MapShapePart& part = parts.Add();
                part.sub_140c8d050(shape);
                part.m_tag = MakeTag(!m_attachments[i].m_data ? 0 : m_attachments[i].m_data->m_layer, tag.value);
            } else {
                for (MapPartIterator it(shape); it.IsValid(); it.Next()) {
                    const MapShapePart child = it.Get();
                    MapShapePart& part = parts.Add();
                    part.sub_140c8d050(child.m_shape.object);
                    part.sub_140c8d090(child.m_transform);
                    part.m_tag = MakeTag(!m_attachments[i].m_data ? 0 : m_attachments[i].m_data->m_layer, tag.value);
                }
            }
        }
        const MapCompoundInfo info(parts.m_parts, parts.m_num, 0);
        MapCompoundShape* compound = new MapCompoundShape(info);
        static_cast<MapShapeTags*>(physics->m_shapes)->sub_140caaa90(compound, tags);
        sub_140ab7df0(tags);
        m_shape = reinterpret_cast<MapShape*>(compound);
        sub_140ab7e60(tags);
    } else {
        m_shape = static_cast<MapShape*>(m_attachments[0].m_resource ? m_attachments[0].m_resource->m_shape : nullptr);
        sub_140ab7df0(m_shape);
    }
    return m_shape;
}

// The shape of the body that holds the fragments together, made of the points of theirs. It is kept with the
// resource, so that the next node with the same one finds it.
MapShape* MapNode::PlaceBreakShape(MapPhysicsWorld* physics, int layer) {
    if (m_break_shape) return m_break_shape;
    const MapNodeBreakData* data = static_cast<const MapNodeBreakData*>(m_data->GetBreakData());
    if (!data) return nullptr;
    MapShapePartList parts;
    MapMaterialTags* tags = new MapMaterialTags;
    int group = layer;
    if (group == -1) group = data->m_unknown08;
    if (group == -1) group = 0;
    const MapMaterialNames* names = static_cast<const MapMaterialNames*>(m_object->m_world);
    std::string name;
    names->sub_140345910(*reinterpret_cast<const short*>(data), &name);
    const MapMaterialId id = static_cast<MapNamedMaterials*>(physics)->GetMaterial(name.c_str());
    const MapShapeTag material = tags->sub_140cb0f10(id);
    const unsigned short tag = MakeTag(group, material.value);
    const int flags = *reinterpret_cast<const int*>(reinterpret_cast<const char*>(names->m_data) + 8) & 0x30;
    MapEntryCounts counts;
    const std::vector<MapShape*>& shapes = static_cast<const MapNodeShapes*>(GetResource())->m_shapes;
    MapShape* ready = static_cast<int>(shapes.size()) > 0 ? shapes[0] : nullptr;
    if (ready) {
        MapShapePart part(ready);
        part.m_tag = tag;
        parts.Append(part);
        PlaceAttachments(nullptr, &parts, &EmMathConst::mIdentity, physics, tags, &counts, flags, layer);
    } else {
        MapPointList points;
        PlaceAttachments(&points, &parts, &EmMathConst::mIdentity, physics, tags, &counts, flags, layer);
        if (points.m_num > 0) {
            const MapPointView view(points.m_values, points.m_num);
            MapHullShape* shape = sub_140c9ff70(view, 0.01f, MapShapeConfig());
            // The entry met most often, the lower one of two.
            int entry = 0;
            unsigned int count = 0;
            for (std::vector<MapEntryCount>::const_iterator it = counts.begin(); it != counts.end(); ++it) {
                if (it->m_count > count) {
                    entry = it->m_entry;
                    count = it->m_count;
                } else if (it->m_count == count) {
                    if (static_cast<int>(it->m_entry) < entry) entry = it->m_entry;
                }
            }
            shape->m_user_data = entry;
            sub_1403114a0(GetResource(), shape);
            MapShapePart part(shape);
            part.m_tag = tag;
            parts.InsertFirst(part);
        }
    }
    if (parts.m_num > 1) {
        const MapCompoundInfo info(parts.m_parts, parts.m_num, 0);
        m_break_shape = reinterpret_cast<MapShape*>(new MapCompoundShape(info));
        static_cast<MapShapeTags*>(physics->m_shapes)->sub_140caaa90(m_break_shape, tags);
        sub_140ab7df0(tags);
    } else {
        m_break_shape = static_cast<MapShape*>(parts.m_parts[0].m_shape.object);
        sub_140ab7df0(m_break_shape);
    }
    sub_140ab7e60(tags);
    return m_break_shape;
}

// The shape of the body that holds the fragments together: theirs as one.
MapShape* MapNode::CreateBreakShape(MapPhysicsWorld* physics, int layer) {
    if (m_break_shape) return m_break_shape;
    MapShapePartList parts;
    MapMaterialTags* tags = new MapMaterialTags;
    QueryAttachments(&parts, &EmMathConst::mIdentity, physics, tags, layer);
    if (parts.m_num == 0) {
        sub_140ab7e60(tags);
        return nullptr;
    }
    if (parts.m_num > 1) {
        const MapCompoundInfo info(parts.m_parts, parts.m_num, 0);
        m_break_shape = reinterpret_cast<MapShape*>(new MapCompoundShape(info));
        static_cast<MapShapeTags*>(physics->m_shapes)->sub_140caaa90(m_break_shape, tags);
        sub_140ab7df0(tags);
    } else {
        m_break_shape = static_cast<MapShape*>(parts.m_parts[0].m_shape.object);
        sub_140ab7df0(m_break_shape);
    }
    sub_140ab7e60(tags);
    return m_break_shape;
}

}  // namespace XG
