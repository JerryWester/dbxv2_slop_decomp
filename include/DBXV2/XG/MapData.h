#pragma once
// The data of a map file (#FMP). In the file every reference counts from the
// beginning of the file; after loading each one counts from the record that
// holds it. No RTTI; all names are GUESSES, and only what loading touches is
// known.
#include <cstdint>

namespace XG {

struct MapData;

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
};

// A cell of the tree over an object. A cell that is no leaf has eight below it.
struct MapDataCell : MapRecord<MapDataCell> {
    enum { kFlag_Leaf = 1 };

    void Resolve(MapData* file) {  // 0x14030eef0
        if (m_flags & kFlag_Leaf) return;
        for (int i = 0; i < 8; ++i) {
            Relocate(m_children[i], file);
            if (m_children[i]) Get<MapDataCell>(m_children[i])->Resolve(file);
        }
    }

    unsigned int m_flags;
    unsigned char m_unknown04[0xc];
    unsigned int m_children[8];  // +0x10
};

struct MapDataTree : MapRecord<MapDataTree> {
    void Resolve(MapData* file) {
        Relocate(m_offset08, file);
        Relocate(m_root, file);
        Relocate(m_offset10, file);
        if (m_root) Get<MapDataCell>(m_root)->Resolve(file);
    }

    unsigned char m_unknown00[8];
    unsigned int m_offset08;
    unsigned int m_root;  // +0x0c
    unsigned int m_offset10;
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
    unsigned int m_model;
    unsigned char m_unknown04[0x34];
};

struct MapDataObject : MapRecord<MapDataObject> {
    void Resolve(MapData* file);  // 0x14030f400

    unsigned int m_name;
    unsigned int m_unknown04;
    short m_shape_group;       // +0x08, -1 for none
    short m_index0a;           // GUESS: -1 for an object without anything
    unsigned int m_bodies;     // +0x0c
    unsigned int m_properties;  // +0x10
    int m_part_num;            // +0x14
    unsigned int m_parts;      // +0x18
    unsigned int m_tree;       // +0x1c
    unsigned char m_unknown20[0x34];
};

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

struct MapData : MapRecord<MapData> {
    enum { kFlag_08 = 1 };

    struct Entry18 : MapRecord<Entry18> {
        unsigned int m_name;
        unsigned char m_unknown04[0x14];
    };
    struct Entry20 : MapRecord<Entry20> {
        unsigned int m_name;
        unsigned char m_unknown04[0x18];
    };
    struct MotionRef : MapRecord<MotionRef> {
        unsigned int m_offset;
    };

    // Makes all references count from their records; for files of version 2.9.
    void Resolve();  // 0x14030f080

    int m_magic;
    unsigned int m_version;
    unsigned int m_flags;  // +0x08
    unsigned char m_unknown0c[0xc];
    int m_num18;
    unsigned int m_offset1c;
    int m_num20;
    unsigned int m_offset24;
    int m_value_num;  // +0x28
    unsigned int m_values;
    int m_object_num;  // +0x30
    unsigned int m_objects;
    int m_shape_group_num;  // +0x38
    unsigned int m_shape_groups;
    unsigned char m_unknown40[0x20];
    int m_motion_num;  // +0x60
    unsigned int m_motions;
};

}  // namespace XG
