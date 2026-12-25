// Start and end of the map code, the owners of physics bodies and paths of objects.
#include "XG/MapHelper.h"

#include <string.h>

#include "XG/HavokWorld.h"
#include "XG/MapCollision.h"
#include "XG/MapEvent.h"
#include "XG/MapObject.h"
#include "XG/MapWorld.h"

__declspec(dllimport) void* operator new[](size_t size, const char* name, int line, const char* file);

namespace XG {

// Bodies that are not part of this unit; the names carry the address.
void sub_14013e5f0(void* physics, MapBodyId body, unsigned short key, const void* value);  // sets a value at once
void sub_14033b680();

extern int g_1415877c8;             // set while the map files are owned by someone else
extern unsigned short g_1415877cc;  // a key of the game with one value for all bodies of maps
extern void* g_1415877d0;           // that value
extern int g_141587a28;
extern int g_141587a2c;

void* GetBodyNode(const MapPhysicsWorld* world, unsigned int body) {
    const MapPhysicsWorld* physics = world;
    void* result = nullptr;
    const unsigned __int64 index = body & 0xffffff;
    if (physics->IsBody(static_cast<unsigned int>(index), body)) {
        void** value = physics->GetProperties().Find<void*>(static_cast<unsigned int>(index), g_141494f48 + 1);
        if (value) result = *value;
    }
    return result;
}

MapNode* FindBodyNode(const MapPhysicsWorld* world, unsigned int body, unsigned int shape_key, int* index) {
    const MapPhysicsWorld* physics = world;
    MapNode* result = nullptr;
    const unsigned __int64 body_index = body & 0xffffff;
    if (physics->IsBody(static_cast<unsigned int>(body_index), body)) {
        MapNode** node = physics->GetProperties().Find<MapNode*>(static_cast<unsigned int>(body_index), g_141494f48 + 1);
        if (node) {
            result = *node;
            if (shape_key != 0xffffffff) {
                if (!result) {
                    MapWorld** map = physics->GetProperties().Find<MapWorld*>(static_cast<unsigned int>(body_index), g_141494f48);
                    if (map) {
                        MapWorld* owner = *map;
                        if (owner && owner->GetBodyId().value == body) result = owner->FindNodeByShape(shape_key, index);
                    }
                } else if (index) {
                    void* instance = nullptr;
                    *index = result->m_object->GetInstance(shape_key, &instance);
                    if (instance) result = *static_cast<MapNode**>(instance);
                }
            }
        }
    }
    return result;
}

void InitializeMapSystem(const MapSystemParam& param) {
    MapWorld::Initialize(param.m_world_num);
    g_141587a28 = param.m_unknown08;
    g_141587a2c = param.m_unknown0c;
    MapCollisionFile::Initialize(param.m_collision_num);
    g_1415877cc = param.m_unknown12;
    g_1415877d0 = param.m_unknown18;
    g_141494f48 = param.m_owner_key;
}

void FinalizeMapSystem(int keep_resources) {
    g_1415877c8 = keep_resources;
    MapWorld::DestroyAll(0);
    MapCollisionFile::Finalize();
    ClearMapEventFunctors();
    sub_14033b680();
    g_1415877c8 = 0;
}

void SetBodyOwner(MapPhysicsWorld* physics, MapBodyId body, MapWorld* world, MapNode* node, int deferred) {
    if (deferred) {
        HavokWorld* havok = reinterpret_cast<HavokWorld*>(physics);
        havok->QueueUserData(body, g_1415877cc, g_1415877d0);
        havok->QueueUserData(body, g_141494f48, world);
        havok->QueueUserData(body, g_141494f48 + 1, node);
    } else {
        sub_14013e5f0(reinterpret_cast<char*>(physics) + 0x10, body, g_1415877cc, &g_1415877d0);
        sub_14013e5f0(reinterpret_cast<char*>(physics) + 0x10, body, g_141494f48, &world);
        sub_14013e5f0(reinterpret_cast<char*>(physics) + 0x10, body, g_141494f48 + 1, &node);
    }
}

void SplitMapPath(const char* path, char** name, const char** object_name) {
    char* out = *name;
    if (!out) {
        if (path) {
            out = new (nullptr, -1, nullptr) char[strlen(path) + 1];
            *name = out;
        } else {
            *name = new (nullptr, -1, nullptr) char[1];
            **name = '\0';
            *object_name = nullptr;
            return;
        }
    }
    *object_name = nullptr;
    char c = *path;
    for (; c; c = *path) {
        if (c == ':') {
            c = '\0';
            *object_name = out + 1;
        }
        ++path;
        *out = c;
        ++out;
    }
    *out = c;
}

}  // namespace XG
