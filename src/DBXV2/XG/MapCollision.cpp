// The collision shapes of the map files.
#include "XG/MapCollision.h"

#include <new>

#include "XG/Heap.h"

__declspec(dllimport) void* operator new(size_t size, const char* name, int line, const char* file);
__declspec(dllimport) void* operator new[](size_t size, const char* name, int line, const char* file);
inline void operator delete(void* p, const char*, int, const char*) { XG::HeapFree(p); }
inline void operator delete[](void* p, const char*, int, const char*) { XG::HeapFree(p); }
#define MAP_NEW new (nullptr, -1, nullptr)

extern "C" __declspec(dllimport) void* __stdcall TlsGetValue(unsigned long index);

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
struct MapPhysicsAllocator {
    virtual void vf00();
    virtual void* BlockAlloc(int size);
};
struct MapPhysicsThreadMemory {
    unsigned char m_unknown00[0x58];
    MapPhysicsAllocator* m_heap;  // +0x58
};
extern unsigned long g_1418873e4;  // TLS index

void sub_140ab7e60(void* object);  // drops a reference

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

}  // namespace XG
