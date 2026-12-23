#pragma once
// The collision shapes of one map file. No RTTI; all names are GUESSES. The
// shapes themselves belong to the physics library and stay opaque.
#include <stdexcept>
#include <vector>

namespace XG {

class MapCollisionNode;

// A list in the file whose items lie at offsets from its start.
struct MapCollisionStream {
    int size;             // +0x00
    unsigned int offset;  // +0x04, from the start of the list
};
struct MapCollisionStreams {
    const void* GetData(int index) const {
        unsigned int offset = items[index].offset;
        return offset ? reinterpret_cast<const char*>(this) + offset : nullptr;
    }

    int num;  // +0x00
    MapCollisionStream items[1];
};

// A shape in the file; read by 0x140313110.
struct MapCollisionShapeData {
    unsigned char m_unknown0[8];
};
struct MapCollisionShapeExtra {
    unsigned char m_unknown0[8];
};

struct MapCollisionNodeData {
    const char* GetName() const { return reinterpret_cast<const char*>(this) + name; }
    const MapCollisionShapeData* GetShapes() const {
        return shapes ? reinterpret_cast<const MapCollisionShapeData*>(reinterpret_cast<const char*>(this) + shapes)
                      : nullptr;
    }
    const MapCollisionStreams* GetStreams() const {
        return streams ? reinterpret_cast<const MapCollisionStreams*>(reinterpret_cast<const char*>(this) + streams)
                       : nullptr;
    }

    unsigned int name;       // +0x00, offsets from the start of the record; 0 is none
    int child;      // +0x04, the first one, -1 for none
    int next;       // +0x08, the next one with the same parent
    int shape_num;  // +0x0c
    unsigned int shapes;     // +0x10
    unsigned int streams;    // +0x14
    unsigned char unknown18[0x10];
};
static_assert(sizeof(MapCollisionNodeData) == 0x28, "MapCollisionNodeData");

struct MapCollisionFileData {
    const char* GetName() const { return reinterpret_cast<const char*>(this) + name; }
    const MapCollisionNodeData* GetNodes() const {
        return nodes ? reinterpret_cast<const MapCollisionNodeData*>(reinterpret_cast<const char*>(this) + nodes)
                     : nullptr;
    }

    unsigned int name;      // +0x00
    int node_num;  // +0x04
    unsigned int nodes;     // +0x08
};

// A second file that goes along with the first, record by record.
struct MapCollisionNodeExtra {
    const MapCollisionShapeExtra* GetShapes() const {
        return shapes ? reinterpret_cast<const MapCollisionShapeExtra*>(reinterpret_cast<const char*>(this) + shapes)
                      : nullptr;
    }

    int unknown0;
    unsigned int shapes;  // +0x04
    unsigned char unknown08[0x48];
};
static_assert(sizeof(MapCollisionNodeExtra) == 0x50, "MapCollisionNodeExtra");
struct MapCollisionFileExtra {
    const MapCollisionNodeExtra* GetNodes() const {
        return nodes ? reinterpret_cast<const MapCollisionNodeExtra*>(reinterpret_cast<const char*>(this) + nodes)
                     : nullptr;
    }

    unsigned char unknown00[0xc];
    unsigned int nodes;  // +0x0c
};

class MapCollisionShape {
public:
    MapCollisionShape();   // 0x14004c200, a folded function
    ~MapCollisionShape();  // 0x140311f60
    void Load(MapCollisionNode* node, const MapCollisionShapeData* data, int bits,
              const MapCollisionShapeExtra* extra);  // 0x140313110, called only

    unsigned char m_unknown00[0x10];
    void* m_shape;  // +0x10, counted object of the physics library
};
static_assert(sizeof(MapCollisionShape) == 0x18, "MapCollisionShape");

// One named node with its shapes. The nodes of a file are an array and refer
// to each other by index.
class MapCollisionNode {
public:
    MapCollisionNode();   // 0x140310b20
    ~MapCollisionNode();  // 0x140310e00

    int Load(int index, const MapCollisionNodeData* data, int bits, const MapCollisionNodeExtra* extra);  // 0x1403110b0
    void Clear();                                                                                         // 0x140311530
    MapCollisionShape* sub_140311090(int index) const;  // a shape by its place, or nullptr
    // Drops the first object of the node and keeps `object` in its place.
    void* sub_1403114a0(void* object);

    std::string m_name;
    void* m_unknown20;
    int m_index;                  // +0x28
    int m_parent;                 // +0x2c
    int m_child;                  // +0x30
    int m_next;                   // +0x34
    int m_shape_num;              // +0x38
    MapCollisionShape* m_shapes;  // +0x40
    void* m_unknown48;            // +0x48, counted object of the physics library
    std::vector<void*> m_objects;  // +0x50, objects read from the streams of the file
};
static_assert(sizeof(MapCollisionNode) == 0x68, "MapCollisionNode");

// The nodes of one file. All files are also known by their place in a table.
class MapCollisionFile {
public:
    MapCollisionFile(int index, const MapCollisionFileData* data, int bits, const MapCollisionFileExtra* extra,
                     int num);  // 0x140311610
    ~MapCollisionFile();        // 0x1403116e0

    static void Initialize(int capacity);  // 0x140311a80
    static void Finalize();                // 0x140311e60
    // Loads into the place `index` of the table, or into a free one for -1.
    static MapCollisionFile* Create(const MapCollisionFileData* data, const MapCollisionFileExtra* extra, int bits,
                                    int index, int num);  // 0x140311820

    // Loads `num` nodes from `first` on; from 0 on it starts anew and loads all. Returns 1 when done.
    int Load(const MapCollisionFileData* data, int bits, const MapCollisionFileExtra* extra, int first,
             int num);                     // 0x140311bb0
    MapCollisionNode* GetNode(int index) const;  // 0x140311a60

    int m_index;
    int m_unknown04;
    std::string m_name;         // +0x08
    int m_node_num;             // +0x28
    MapCollisionNode* m_nodes;  // +0x30

private:
    static std::vector<MapCollisionFile*> s_files;  // 0x1415877e0
};
static_assert(sizeof(MapCollisionFile) == 0x38, "MapCollisionFile");

}  // namespace XG
