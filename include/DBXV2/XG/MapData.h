#pragma once
// The data of a map file (#FMP). In the file every reference counts from the
// beginning of the file; after loading each one counts from the record that
// holds it. No RTTI; all names are GUESSES, and only what loading, MapWorld and
// MapObject read is known. XG/MapNode.h, XG/MapCollision.h and XG/MapProperty.h
// have views of their own for bodies, shape groups and properties.
#include <cstddef>
#include <cstdint>

namespace XG {

struct MapData;
struct MapNodeData;
struct MapModelData;

// The part of a record that every record of the file has: its references.
template <class Record>
struct MapRecord {
    // Makes a reference count from this record instead of the file.
    void Relocate(unsigned int& offset, const void* file) {
        if (offset) {
            offset += static_cast<unsigned int>(static_cast<const char*>(file) - reinterpret_cast<const char*>(this));
        }
    }
    template <class T>
    T* Get(unsigned int offset) {
        return offset ? reinterpret_cast<T*>(reinterpret_cast<char*>(this) + offset) : nullptr;
    }
    template <class T>
    const T* Get(unsigned int offset) const {
        return offset ? reinterpret_cast<const T*>(reinterpret_cast<const char*>(this) + offset) : nullptr;
    }
};

// Where one instance of an object lies in it. The angles are in radians.
struct MapDataInstance {
    float m_position[3];
    float m_angles[3];  // +0x0c
    float m_scale[3];   // +0x18
};
static_assert(sizeof(MapDataInstance) == 0x24, "MapDataInstance");

// The sphere and the box around one instance.
struct MapDataBound {
    float m_x, m_y, m_z;
    float m_radius;  // +0x0c
    float m_min[3];  // +0x10
    float m_max[3];  // +0x1c
    int m_num;       // +0x28, the instances from m_first on
    unsigned int m_first;
};
static_assert(sizeof(MapDataBound) == 0x30, "MapDataBound");

// A cell of the tree over the instances of an object. A leaf has the numbers of
// its instances, any other cell has eight below it.
struct MapDataCell : MapRecord<MapDataCell> {
    enum { kFlag_Leaf = 1 };

    void Resolve(MapData* file) {  // 0x14030eef0
        if (m_flags & kFlag_Leaf) return;
        for (int i = 0; i < 8; ++i) {
            Relocate(m_children[i], file);
            if (m_children[i]) Get<MapDataCell>(m_children[i])->Resolve(file);
        }
    }

    const MapDataCell* GetChild(int index) const { return Get<MapDataCell>(m_children[index]); }

    union {
        unsigned int m_flags;
        struct {
            unsigned short m_type;  // the low half of the flags; bits 1 to 3: axes that are not divided
            unsigned short m_num;   // +0x02, of the indices
        };
    };
    union {
        unsigned short m_indices[1];  // +0x04
        struct {
            float m_middle[3];           // +0x04
            unsigned int m_children[8];  // +0x10
        };
    };
};

// The instances of an object and the cells to find them by place.
struct MapDataTree : MapRecord<MapDataTree> {
    void Resolve(MapData* file) {
        Relocate(m_bounds, file);
        Relocate(m_root, file);
        Relocate(m_instances, file);
        if (m_root) Get<MapDataCell>(m_root)->Resolve(file);
    }

    const MapDataInstance* GetInstances() const { return Get<MapDataInstance>(m_instances); }
    const MapDataBound* GetBounds() const { return Get<MapDataBound>(m_bounds); }
    const MapDataCell* GetRoot() const { return Get<MapDataCell>(m_root); }

    int m_num;
    int m_bound_num;           // +0x04
    unsigned int m_bounds;     // +0x08
    unsigned int m_root;       // +0x0c
    unsigned int m_instances;  // +0x10
};

// Values with names, in groups with names.
struct MapDataValue : MapRecord<MapDataValue> {
    unsigned int m_name;
    unsigned int m_unknown04;
    unsigned int m_text;  // +0x08
};
struct MapDataValueGroup : MapRecord<MapDataValueGroup> {
    unsigned int m_name;
    unsigned int m_unknown04;
    int m_num;             // +0x08
    unsigned int m_values;  // +0x0c
};
struct MapDataProperties : MapRecord<MapDataProperties> {
    void Resolve(MapData* file);  // 0x14030f660

    unsigned int m_name;
    unsigned int m_unknown04;
    int m_num;             // +0x08
    unsigned int m_groups;  // +0x0c
};

// The shape of a body.
struct MapDataVertices : MapRecord<MapDataVertices> {
    unsigned int m_unknown00;
    unsigned int m_offset04;
    unsigned int m_unknown08;
    unsigned int m_offset0c;
    unsigned int m_unknown10;
    unsigned int m_offset14;
    unsigned char m_unknown18[0x10];
};
struct MapDataMesh : MapRecord<MapDataMesh> {
    int m_num;
    unsigned int m_vertices;  // +0x04
};
struct MapDataShapeNames : MapRecord<MapDataShapeNames> {
    struct Name : MapRecord<Name> {
        unsigned int m_name;
        unsigned int m_unknown04;
    };
    int m_num;
    unsigned int m_unknown04;
    Name m_names[1];  // +0x08
};
struct MapDataShape : MapRecord<MapDataShape> {
    void Resolve(MapData* file);  // 0x14030ef60

    unsigned int m_name;
    unsigned char m_unknown04[8];
    int m_mesh_num;          // +0x0c
    unsigned int m_meshes;   // +0x10
    unsigned int m_names;    // +0x14
    unsigned char m_unknown18[0x10];
};
struct MapDataShapeGroup : MapRecord<MapDataShapeGroup> {
    unsigned int m_name;
    int m_num;              // +0x04
    unsigned int m_shapes;  // +0x08
};

// What one shape of an object has of its own.
struct MapDataBody : MapRecord<MapDataBody> {
    unsigned int m_unknown00;
    unsigned int m_offset04;
    unsigned int m_offset08;
    unsigned int m_offset0c;
    unsigned int m_properties;  // +0x10
    unsigned char m_unknown14[0x3c];
};

// A model of an object, by distance.
struct MapDataModel : MapRecord<MapDataModel> {
    unsigned int m_name;
    unsigned int m_unknown04;
    unsigned int m_num;  // +0x08
    unsigned int m_offset0c;
    unsigned int m_unknown10;
    unsigned int m_offset14;
    unsigned char m_unknown18[0x18];
    unsigned int m_offset30;
};
struct MapDataPart : MapRecord<MapDataPart> {
    const MapModelData* GetModel() const { return Get<MapModelData>(m_model); }

    unsigned int m_model;
    int m_node_num;  // +0x04, for MapObjectModel::BindNodes
    unsigned char m_unknown08[0x30];
};
static_assert(sizeof(MapDataPart) == 0x38, "MapDataPart");

struct MapDataObject : MapRecord<MapDataObject> {
    enum { kFlag_Breakable = 0x10 };  // the record is also the second file of its shape group

    const void* GetProperties() const { return Get<void>(m_properties); }
    const MapNodeData* GetBodies() const { return Get<MapNodeData>(m_bodies); }  // as XG/MapNode.h sees them
    const MapDataPart* GetParts() const { return Get<MapDataPart>(m_parts); }
    const MapDataTree* GetTree() const { return Get<MapDataTree>(m_tree); }
    void Resolve(MapData* file);  // 0x14030f400

    unsigned int m_name;
    short m_draw_kind;         // +0x04
    short m_shown_model;       // +0x06
    short m_shape_group;       // +0x08, -1 for none
    short m_flags;             // +0x0a. GUESS: negative for an object without anything
    unsigned int m_bodies;     // +0x0c
    unsigned int m_properties;  // +0x10
    int m_part_num;            // +0x14
    unsigned int m_parts;      // +0x18
    unsigned int m_tree;       // +0x1c
    int m_unknown20;
    float m_matrix[4][3];      // +0x24
};
static_assert(sizeof(MapDataObject) == 0x54, "MapDataObject");

// A motion: the curves of its nodes.
struct MapDataCurve : MapRecord<MapDataCurve> {
    unsigned int m_unknown00;
    unsigned int m_keys;  // +0x04
};
struct MapDataTrack : MapRecord<MapDataTrack> {
    enum { kFlag_NoFirst = 1, kFlag_NoSecond = 2 };

    unsigned int m_flags;
    unsigned int m_curves;  // +0x04
};
struct MapDataClip : MapRecord<MapDataClip> {
    unsigned int m_unknown00;
    unsigned int m_tracks;  // +0x04
};
struct MapDataMotion : MapRecord<MapDataMotion> {
    struct Node : MapRecord<Node> {
        unsigned int m_name;
        unsigned int m_unknown04;
    };
    void Resolve(MapData* file);  // 0x14030f2a0

    short m_node_num;
    short m_clip_num;
    unsigned int m_nodes;  // +0x04
    unsigned int m_clips;  // +0x08
};

// A material of the map for the physics world, which takes the friction and
// the restitution under these names.
struct MapDataMaterial : MapRecord<MapDataMaterial> {
    const char* GetName() const { return Get<char>(m_name); }

    unsigned int m_name;
    int m_type;                // +0x04
    float m_dynamic_friction;  // +0x08
    float m_static_friction;   // +0x0c
    float m_restitution;       // +0x10
    float m_unknown14;
};
static_assert(sizeof(MapDataMaterial) == 0x18, "MapDataMaterial");

// How bodies of the map move in the physics world.
struct MapDataMotionProperties : MapRecord<MapDataMotionProperties> {
    const char* GetName() const { return Get<char>(m_name); }

    unsigned int m_name;
    float m_unknown04;  // GUESS: factor of gravity
    float m_unknown08;  // GUESS: factor of time
    float m_unknown0c;
    float m_unknown10;
    float m_unknown14;  // GUESS: damping
    float m_unknown18;  // GUESS: damping of turns
};
static_assert(sizeof(MapDataMotionProperties) == 0x1c, "MapDataMotionProperties");

// The size of the physics world, the light and the fog.
struct MapDataSettings {
    float m_half_size[3];     // +0x00, half the size and the center of the physics world
    float m_center[3];        // +0x0c
    float m_gravity;          // +0x18
    unsigned int m_flags;     // +0x1c
    float m_direction[3];     // +0x20
    float m_color2c[3];
    float m_color38[3];
    float m_value44;
    float m_value48;
    float m_color4c[3];
    float m_color58[3];
    float m_value64;
    float m_value68;
    float m_value6c;
    float m_shadow_height;    // +0x70
    float m_color74[3];
    float m_value80;
    float m_value84;
    float m_value88;
};

// A list of objects with a name.
struct MapObjectList : MapRecord<MapObjectList> {
    const char* GetName() const { return Get<char>(m_name); }
    const short* GetObjectNumbers() const { return Get<short>(m_objects); }

    unsigned int m_name;
    int m_count;             // +0x04
    unsigned int m_objects;  // +0x08, of the object numbers
};
static_assert(sizeof(MapObjectList) == 0xc, "MapObjectList");

// The resources of one kind: their data, or the names of their files.
struct MapDataFiles {
    int m_num;
    unsigned int m_offsets;  // a list of references, all from the beginning of the file
};

struct MapData : MapRecord<MapData> {
    enum {
        kFlag_08 = 1,
        kFlag_Resources = 4,  // the resources lie in this file
    };

    struct MotionRef : MapRecord<MotionRef> {
        unsigned int m_offset;
    };

    // Makes all references count from their records; for files of version 2.9.
    void Resolve();  // 0x14030f080

    const MapDataSettings* GetSettings() const { return Get<MapDataSettings>(m_settings); }
    const char* GetCollisionLayers() const { return Get<char>(m_collision_layers); }
    const MapDataMaterial* GetMaterials() const { return Get<MapDataMaterial>(m_materials); }
    const MapDataMotionProperties* GetMotionProperties() const {
        return Get<MapDataMotionProperties>(m_motion_properties);
    }
    MapObjectList* GetLists() const { return const_cast<MapObjectList*>(Get<MapObjectList>(m_lists)); }
    const MapDataObject* GetObjectAt(int index) const {
        return Get<MapDataObject>(static_cast<unsigned int>(m_objects + index * sizeof(MapDataObject)));
    }
    const MapDataObject* GetObjects() const { return Get<MapDataObject>(m_objects); }
    const unsigned int* GetMotionOffsets() const { return Get<unsigned int>(m_motions); }
    // The motion that a model takes in place of a resource.
    const void* GetMotion(int index) const {
        if (index >= 0 && index < m_motion_num) {
            unsigned int offset = GetMotionOffsets()[index];
            const char* record = reinterpret_cast<const char*>(this) + offset;
            return offset ? record : nullptr;
        }
        return nullptr;
    }

    int m_magic;
    unsigned int m_version;
    unsigned int m_flags;             // +0x08
    int m_unknown0c;
    unsigned int m_settings;          // +0x10
    unsigned int m_collision_layers;  // +0x14, a block of 0xfc bytes, which newer files continue
    int m_material_num;               // +0x18
    unsigned int m_materials;
    int m_motion_properties_num;      // +0x20
    unsigned int m_motion_properties;
    int m_list_num;                   // +0x28
    unsigned int m_lists;
    int m_object_num;                 // +0x30
    unsigned int m_objects;
    int m_shape_group_num;            // +0x38
    unsigned int m_shape_groups;
    MapDataFiles m_node_files;        // +0x40
    MapDataFiles m_texture_files;     // +0x48
    MapDataFiles m_material_files;    // +0x50
    MapDataFiles m_motion_files;      // +0x58
    int m_motion_num;                 // +0x60
    unsigned int m_motions;
    MapDataFiles m_model_files;       // +0x68, always files of their own
};
static_assert(offsetof(MapData, m_motion_num) == 0x60, "MapData::m_motion_num");

}  // namespace XG
