// The shared resources of a map.
#include "XG/MapResource.h"

#include "Eva/EmMaterialContainer.h"
#include "Eva/EmMotion.h"
#include "Eva/EmObject.h"
#include "Eva/EmTextureContainer.h"

namespace XG {

int sub_140322a10(MapModelNode* node, Eva::EmObject* object);
void sub_140321db0(MapModelNode* node, Eva::EmObject* object, float scale, int arg4);

inline void MapMaterialResource::Create() {
    if (!HasData()) return;
    m_materials = Eva::EmMaterialContainer::Instantiate(nullptr, -1, nullptr, nullptr);
    m_materials->Create(static_cast<const Eva::EMM_HEADER*>(m_data), GetPath());
}

MapMaterialResource::MapMaterialResource(MapFile* file) : MapResource(file), m_materials(nullptr) { Create(); }

MapMaterialResource::MapMaterialResource(const void* data) : MapResource(data) {
    m_materials = Eva::EmMaterialContainer::Instantiate(nullptr, -1, nullptr, nullptr);
    m_materials->Create(static_cast<const Eva::EMM_HEADER*>(m_data), GetPath());
}

MapModelNode::MapModelNode(MapFile* file) : MapResource(file) {
    m_unknown18 = nullptr;
    m_unknown20 = nullptr;
    m_unknown28 = 0;
    m_unknown2c = 0;
    m_draw_num390 = 0;
    m_draw_num3a0 = 0;
    m_draws[0].m_unknown00 = nullptr;
    m_draws[1].m_unknown00 = nullptr;
}

MapModelNode::MapModelNode(const void* data) : MapResource(data) {
    m_unknown18 = Eva::EmObject::Instantiate(nullptr, -1, nullptr, static_cast<const Eva::EMO_HEADER*>(data), 0, 0);
    m_unknown20 = nullptr;
    m_unknown28 = 0;
    m_unknown2c = sub_140322a10(this, m_unknown18);
    m_draw_num390 = 0;
    m_draw_num3a0 = 0;
    m_draws[0].m_unknown00 = nullptr;
    m_draws[1].m_unknown00 = nullptr;
    sub_140321db0(this, m_unknown18, 1.0f, 0);
}

inline void MapMotionResource::Create() {
    if (!HasData()) return;
    m_motion = Eva::EmMotion::Instantiate(nullptr, -1, nullptr, static_cast<Eva::EMA_MOTIONTYPE>(-1));
    m_motion->Create(static_cast<const Eva::EMA_HEADER*>(m_data));
}

MapMotionResource::MapMotionResource(MapFile* file) : MapResource(file), m_motion(nullptr) { Create(); }

MapMotionResource::MapMotionResource(const void* data) : MapResource(data) {
    m_motion = Eva::EmMotion::Instantiate(nullptr, -1, nullptr, static_cast<Eva::EMA_MOTIONTYPE>(-1));
    m_motion->Create(static_cast<const Eva::EMA_HEADER*>(m_data));
}

inline void MapTextureResource::Update() {
    if (m_textures) return;
    m_resource.Update();
    if (m_resource.m_state == 0 || m_resource.m_state == 3) m_textures = m_resource.m_texture;
}

MapTextureResource::MapTextureResource(const char* path, int option) {
    m_textures = nullptr;
    m_option = option;
    m_resource.Request(path, 0, 0x80);
    Update();
}

MapTextureResource::MapTextureResource(const void* data, int option) : MapResource(data) {
    m_textures = Eva::EmTextureContainer::Instantiate(nullptr, -1, nullptr, nullptr);
    m_option = option;
    if (m_textures) m_textures->Create(m_data, 0, option);
}

MapDataResource::MapDataResource(MapFile* file) : MapResource(file) {
    m_content = nullptr;
    if (HasData()) m_content = m_data;
}

}  // namespace XG
