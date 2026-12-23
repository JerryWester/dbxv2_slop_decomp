#pragma once
// What a map loads and shares between its objects: materials, models, motions
// and textures. Each comes from a file of its own or from data that lies in
// another one. No RTTI; all names are GUESSES.
#include <vector>

#include "Game/Common/TextureResource.h"
#include "XG/MapFile.h"

namespace XG {

namespace Eva {
class EmMaterialContainer;
class EmMotion;
class EmObject;
class EmTextureContainer;
}

class MapResource {
public:
    explicit MapResource(MapFile* file) : m_file(nullptr), m_data(nullptr), m_unknown10(0) {  // 0x140321490
        SetFile(file);
    }
    MapResource() : m_file(nullptr), m_data(nullptr), m_unknown10(0) {}
    explicit MapResource(const void* data) : m_file(nullptr), m_unknown10(0) { m_data = data; }
    ~MapResource() { delete m_file; }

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
    const char* GetPath() const { return m_file ? m_file->vf07() : nullptr; }

    MapFile* m_file;     // +0x00, owned
    const void* m_data;  // +0x08
    int m_unknown10;
};

class MapMaterialResource : public MapResource {
public:
    explicit MapMaterialResource(MapFile* file);      // 0x140321130
    explicit MapMaterialResource(const void* data);  // 0x1403211d0
    void Create();

    Eva::EmMaterialContainer* m_materials;  // +0x18
};

class MapMotionResource : public MapResource {
public:
    explicit MapMotionResource(MapFile* file);      // 0x1403213b0
    explicit MapMotionResource(const void* data);  // 0x140321430
    void Create();

    Eva::EmMotion* m_motion;  // +0x18
};

class MapTextureResource : public MapResource {
public:
    MapTextureResource(const char* path, int option);  // 0x140321540
    MapTextureResource(const void* data, int option);  // 0x1403215e0
    void Update();

    Eva::EmTextureContainer* m_textures;       // +0x18
    Game::Common::TextureResource m_resource;  // +0x20
    int m_option;                              // +0x68
};

// Data that is used as it is.
class MapDataResource : public MapResource {
public:
    explicit MapDataResource(MapFile* file);  // 0x140321660

    const void* m_content;  // +0x18
};

// The model of a node: an EmObject, or a skeleton with several.
class MapModelNode : public MapResource {
public:
    struct Draws {
        Draws();   // 0x1403210e0
        ~Draws();  // 0x140321770

        void* m_unknown00;
        std::vector<void*> m_lists[2];  // +0x08
    };

    explicit MapModelNode(MapFile* file);      // 0x140321240
    explicit MapModelNode(const void* data);  // 0x1403212d0
    ~MapModelNode();                          // 0x140321830, called only

    Eva::EmObject* m_unknown18;        // +0x18, set when the model is an EmObject, not a skeleton
    void* m_unknown20;
    int m_unknown28;
    int m_unknown2c;                  // +0x2c, from 0x140322a10
    std::vector<void*> m_unknown30;
    int m_draw_num390;                // +0x48
    int m_draw_num3a0;                // +0x4c
    Draws m_draws[2];                 // +0x50
};
static_assert(sizeof(MapModelNode) == 0xc0, "MapModelNode");

}  // namespace XG
