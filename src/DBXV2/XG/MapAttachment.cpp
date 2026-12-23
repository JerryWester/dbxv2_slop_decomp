// What hangs on the nodes of a map object: a shape with its layer and material.
#include "XG/MapBodyInfo.h"
#include "XG/MapNode.h"
#include "XG/MapObject.h"
#include "XG/MapWorld.h"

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
        _mm_storeu_ps(&m_transform[0], r0);
        _mm_storeu_ps(&m_transform[4], r1);
        _mm_storeu_ps(&m_transform[8], r2);
        _mm_storeu_ps(&m_transform[12], r3);
        _mm_storeu_ps(m_scale, dat_1414c69f0.v);
        m_shape.object = nullptr;
        m_tag = 0xffff;
        m_unknown5a = 0xffff;
        reinterpret_cast<unsigned int*>(m_transform)[3] = 0x3f000040;
        sub_140ab9340(m_unknown5c, 0, sizeof(m_unknown5c));
    }
    static void* operator new(size_t, void* memory) { return memory; }
    static void operator delete(void*, void*) {}
    static void sub_140ab9340(void* data, int value, int size);  // fills
    void sub_140c8d050(const void* shape);                       // takes the shape
    void sub_140c8d090(const MapTransform& transform);           // places it
    void sub_140c8d150(const EmVector& scale, int arg2);         // sets its size

    float m_transform[16];
    float m_scale[4];       // +0x40
    MapPhysicsRef m_shape;  // +0x50
    unsigned short m_tag;   // +0x58
    unsigned short m_unknown5a;
    unsigned char m_unknown5c[0x1e];
    unsigned char m_unknown7a[6];
};
static_assert(sizeof(MapShapePart) == 0x80, "MapShapePart");

struct MapListAllocator;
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

// GUESS: which tag a material of the world gives to a shape.
struct MapMaterialTags {
    MapShapeTag sub_140cb0f10(MapMaterialId material) const;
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

}  // namespace XG
