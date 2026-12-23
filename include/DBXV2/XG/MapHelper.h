#pragma once
// Functions that tie the bodies of the physics library to the map: each body
// can have a value for each of some 16-bit keys, and the game stores the map
// under one key and the node under the next. No RTTI; all names are GUESSES.
#include "XG/MapNode.h"

namespace XG {

class MapWorld;

// The values of one key: a bit for each body that has one.
struct MapPropertyTable {
    bool Has(int index) const { return m_num > static_cast<unsigned int>(index) && (m_bits[index >> 5] >> (index & 0x1f)) & 1; }

    void* m_unknown00;
    const unsigned int* m_bits;  // +0x08
    unsigned char m_unknown10[8];
    unsigned int m_num;  // +0x18
    unsigned char m_unknown1c[4];
    void** m_values;  // +0x20
};

// Finds the values of a key in a map of the library; `none` when there are none.
MapPropertyTable* const* sub_140c7d3d0(const void* map, const unsigned short& key, MapPropertyTable* const& none);

// At +0x98 of the physics world.
struct MapBodyProperties {
    MapPropertyTable* Get(unsigned short key, MapPropertyTable* none) const { return *sub_140c7d3d0(this, key, none); }
    template <class T>
    T* Find(unsigned int index, unsigned short key) const {
        MapPropertyTable* none = nullptr;
        const MapPropertyTable* table = *sub_140c7d3d0(this, key, none);
        if (table && table->Has(index)) return reinterpret_cast<T*>(&table->m_values[index]);
        return nullptr;
    }
};

// What the game sets up once for all maps.
struct MapSystemParam {
    int m_world_num;
    int m_collision_num;
    int m_unknown08;
    int m_unknown0c;
    unsigned short m_owner_key;    // +0x10, the first of two keys for bodies
    unsigned short m_unknown12;    // +0x12, a key of its own
    void* m_unknown18;             // +0x18, the value stored under it
};

extern unsigned short g_141494f48;  // the key that holds the map of a body; the next one holds its node

void InitializeMapSystem(const MapSystemParam& param);  // 0x14030f9c0
void FinalizeMapSystem(int keep_resources);             // 0x14030fa20

void* GetBodyNode(const MapPhysicsWorld* physics, unsigned int body);  // 0x14030f730
// The node of a body, or the one that a child shape of it belongs to.
MapNode* FindBodyNode(const MapPhysicsWorld* physics, unsigned int body, unsigned int shape_key, int* index);  // 0x14030f7f0
void SetBodyOwner(MapPhysicsWorld* physics, MapBodyId body, MapWorld* world, MapNode* node, int deferred);  // 0x14030fa50

// Splits "world:name"; `name` gets a new string when it is null.
void SplitMapPath(const char* path, char** name, const char** object_name);  // 0x14030fb20

}  // namespace XG
