// XG::MapLight: the point lights of a stage map.
#include "XG/MapLight.h"

#include <string.h>

#include <iterator>

#include "XG/Heap.h"
#include "XG/MapNode.h"
#include "XG/MapObject.h"

namespace XG {

MapLightEntry::MapLightEntry() {
    flags = 0;
    object = nullptr;
    node = nullptr;
}

MapLightEntry::~MapLightEntry() {}

MapLight::MapLight() {
    m_used_num = 0;
    m_update = nullptr;
    m_ref_count = 1;
}

int MapLight::Add(const MapLightParam& param, MapObject* object, MapNode* node) {
    const std::string& name = param.name;
    if (name.empty()) return -1;
    Lock();
    int found = Find(name.c_str());
    if (found != -1) Remove(found);
    int result;
    if (m_used_num < static_cast<int>(m_entries.size())) {
        for (MapLightEntry& entry : m_entries) {
            if (!(entry.flags & MapLightEntry::FLAG_USED)) {
                entry.flags |= MapLightEntry::FLAG_USED;
                entry.Set(param, object, node);
                ++m_used_num;
                break;
            }
        }
        result = -1;
    } else {
        MapLightEntry entry;
        entry.flags |= MapLightEntry::FLAG_USED;
        entry.Set(param, object, node);
        result = m_used_num;
        m_entries.push_back(entry);
        ++m_used_num;
    }
    Unlock();
    return result;
}

void MapLight::Clear() {
    Lock();
    m_used_num = 0;
    m_entries = std::list<MapLightEntry>();
    Unlock();
}

void MapLight::Reset() { Clear(); }

void MapLight::Remove(int index) {
    Lock();
    if (index >= 0 && index < static_cast<int>(m_entries.size())) {
        std::list<MapLightEntry>::iterator it = m_entries.begin();
        std::advance(it, index);
        if (it->flags & MapLightEntry::FLAG_USED) {
            it->flags &= ~MapLightEntry::FLAG_USED;
            --m_used_num;
        }
    }
    Unlock();
}

void MapLight::Remove(const char* name) { Remove(Find(name)); }

int MapLight::Release() {
    Lock();
    --m_ref_count;
    if (m_ref_count <= 0) {
        Unlock();
        delete this;
        return 1;
    }
    Unlock();
    return 0;
}

int MapLight::Find(const char* name) {
    Lock();
    int result = -1;
    int index = 0;
    for (MapLightEntry& entry : m_entries) {
        if ((entry.flags & MapLightEntry::FLAG_USED) && strcmp(entry.param.name.c_str(), name) == 0) {
            result = index;
            break;
        }
        ++index;
    }
    Unlock();
    return result;
}

void MapLight::Update(float dt) {
    Lock();
    int index = 0;
    for (MapLightEntry& entry : m_entries) {
        if ((entry.flags & MapLightEntry::FLAG_USED) && !entry.Update(this, dt)) {
            // Remove(index)
            Lock();
            if (index >= 0 && index < static_cast<int>(m_entries.size())) {
                std::list<MapLightEntry>::iterator it = m_entries.begin();
                std::advance(it, index);
                if (it->flags & MapLightEntry::FLAG_USED) {
                    it->flags &= ~MapLightEntry::FLAG_USED;
                    --m_used_num;
                }
            }
            Unlock();
        }
        ++index;
    }
    Unlock();
}

void MapLightEntry::Set(const MapLightParam& source, MapObject* new_object, MapNode* new_node) {
    param = source;
    if (param.attenuation_start > param.attenuation_end) param.attenuation_end = param.attenuation_start;
    if (!(param.clip_end > 0.0f) || param.clip_end < param.clip_start) {
        param.clip_start = 1000000.0f;
        param.clip_end = 1000001.0f;
    }
    object = new_object;
    node = new_node;
    if (node) {
        object = node->m_object;
        param.position = node->m_matrix.Row(3);
    } else if (object) {
        param.position = object->m_matrix.Row(3);
    }
}

int MapLightEntry::Update(MapLight* owner, float dt) {
    if (!(flags & FLAG_USED)) return 0;
    if (dt != 0.0f) {
        if (node) {
            param.position = node->m_matrix.Row(3);
        } else if (object) {
            param.position = object->m_matrix.Row(3);
        }
        if (owner->m_update) owner->m_update->Invoke(owner, this, dt);
    }
    return 1;
}

}  // namespace XG
