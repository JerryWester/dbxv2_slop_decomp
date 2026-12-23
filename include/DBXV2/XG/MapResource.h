#pragma once
// What a map loads and shares between its objects: materials, models, motions
// and textures. Each comes from a file of its own or from data that lies in
// another one. No RTTI; all names are GUESSES.
#include <stdexcept>
#include <vector>

#include "Game/Common/TextureResource.h"
#include "XG/MapFile.h"

namespace XG {

namespace GE { class VertexBuffer; }
namespace Eva {
class EmMaterialContainer;
class EmMotion;
class EmObject;
class EmTextureContainer;
class Skeleton;
struct EmMatrix;
struct EmVector;
}

class MapResource {
public:
    explicit MapResource(MapFile* file) : m_file(nullptr), m_data(nullptr), m_ref_num(0) {  // 0x140321490
        SetFile(file);
    }
    MapResource() : m_file(nullptr), m_data(nullptr), m_ref_num(0) {}
    explicit MapResource(const void* data) : m_file(nullptr), m_ref_num(0) { m_data = data; }
    ~MapResource() {
        if (m_file) {
            delete m_file;
            m_file = nullptr;
        }
        m_data = nullptr;
    }

    void Unload();     // 0x1403219b0, gives back the file
    void RemoveRef();  // 0x140323430, deletes the resource with the last user

    void SetFile(MapFile* file) {
        if (file) {
            if (file->vf10()) {
                const void* data = file->vf05();
                delete m_file;
                m_data = data;
            } else {
                delete m_file;
                m_data = nullptr;
            }
        }
        m_file = file;
    }
    // Whether there is data now; takes it from the file when that has arrived.
    bool HasData() {
        if (!m_data) {
            if (!m_file || !m_file->vf10()) return false;
            m_data = m_file->vf05();
        }
        return true;
    }
    const char* GetPath() const { return !m_file ? nullptr : m_file->vf07(); }

    MapFile* m_file;     // +0x00, owned
    const void* m_data;  // +0x08
    int m_ref_num;       // +0x10, users after the first
};

class MapMaterialResource : public MapResource {
public:
    explicit MapMaterialResource(MapFile* file);      // 0x140321130
    explicit MapMaterialResource(const void* data);  // 0x1403211d0
    ~MapMaterialResource();                          // 0x1403217d0
    int Update();  // 0x140322b30, whether it is ready

    Eva::EmMaterialContainer* m_materials;  // +0x18
};

class MapMotionResource : public MapResource {
public:
    explicit MapMotionResource(MapFile* file);      // 0x1403213b0
    explicit MapMotionResource(const void* data);  // 0x140321430
    ~MapMotionResource();                          // 0x140321950
    int Update();  // 0x140323260

    Eva::EmMotion* m_motion;  // +0x18
};

class MapTextureResource : public MapResource {
public:
    MapTextureResource(const char* path, int option);  // 0x140321540
    MapTextureResource(const void* data, int option);  // 0x1403215e0
    ~MapTextureResource();                             // 0x1403219f0
    int Update();  // 0x1403232d0
    Eva::EmTextureContainer* GetTextures() const { return m_textures; }

    Eva::EmTextureContainer* m_textures;       // +0x18
    Game::Common::TextureResource m_resource;  // +0x20
    int m_option;                              // +0x68
};

// Data that is used as it is.
class MapDataResource : public MapResource {
public:
    explicit MapDataResource(MapFile* file);  // 0x140321660
    int Update();                             // 0x140323310

    const void* m_content;  // +0x18
};

// The model of a node: an EmObject, or a skeleton with several.
class MapModelNode : public MapResource {
public:
    // One geometry of the model and the node it hangs on.
    struct Geometry {
        short m_group;  // of an EmObject: its model group; of a skeleton: the geometry group
        short m_node;
    };
    // A node below the root with all geometry under it, drawn or hidden as one.
    struct Part {
        int m_node;
        std::string m_name;                // +0x08, without prefix and suffix
        std::vector<Geometry> m_geometry;  // +0x28
    };
    // Matrices for instanced drawing.
    struct DrawBuffer {
        unsigned int m_num;  // matrices it can hold
        GE::VertexBuffer* m_buffer;
    };
    // The buffers of one pass. One list is filled while the other is drawn.
    struct Draws {
        struct Position {
            unsigned int m_list;
            int m_next;
        };
        Position m_position;
        std::vector<DrawBuffer> m_lists[2];  // +0x08
    };

    explicit MapModelNode(MapFile* file);     // 0x140321240
    explicit MapModelNode(const void* data);  // 0x1403212d0
    ~MapModelNode();                          // 0x140321830

    int Update();  // 0x140322bc0, creates the model when its file has loaded
    Eva::EmObject* CreateObject() const;      // 0x140321ab0, one more object of the same data
    Eva::Skeleton* CreateSkeleton() const;    // 0x140321ae0
    // Finds the bounds, sets the radius of the object and returns the radius around their centre.
    float CalcBounds(Eva::EmObject* object, float margin, Eva::EmVector* center);  // 0x140321db0
    GE::VertexBuffer* GetDrawBuffer(unsigned int num, const void* data, unsigned int pass);  // 0x140322370
    void ClearDraws();                                                                      // 0x140323360
    void SwapDraws();                                                                       // 0x140323960
    void FindParts(std::vector<Part>* parts, const Eva::Skeleton* skeleton);                // 0x140322520
    void AddGeometry(std::vector<Geometry>* list, const Eva::EmObject* object, int node, int siblings);  // 0x1403228e0
    const char* GetNodeName(int index) const;                                               // 0x1403229c0
    int HasBones(const Eva::EmObject* object) const;                                        // 0x140322a10
    int FindNode(const char* name) const;                                                   // 0x140323480
    void SetMatrix(Eva::EmObject* object, const Eva::EmMatrix& matrix);                     // 0x140323940
    // "prefix_name_suffix" gives "name".
    static std::string StripName(const std::string& name);                                  // 0x140321b70

    Eva::EmObject* m_object;      // +0x18, or a skeleton
    Eva::Skeleton* m_skeleton;    // +0x20
    unsigned int m_crc;           // +0x28, of the path of the skeleton
    int m_has_bones;              // +0x2c, whether a mesh moves with bones
    std::vector<Part> m_parts;    // +0x30
    unsigned int m_draw_nums[2];  // +0x48, by pass
    Draws m_draws[2];             // +0x50, by pass
};
static_assert(sizeof(MapModelNode::Part) == 0x40, "MapModelNode::Part");
static_assert(sizeof(MapModelNode) == 0xc0, "MapModelNode");

}  // namespace XG
