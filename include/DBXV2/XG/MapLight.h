#pragma once
// XG::MapLight: the point lights that a stage map lends out by name. Class and
// functor names come from RTTI; all member and method names are GUESSES.
#include <cstddef>
#include <list>
#include <stdexcept>

#include "Eva/EmMath.h"

namespace XG {

class MapObject;
class MapNode;

// Description of one light. The meaning of the numbers is not confirmed.
struct MapLightParam {
    MapLightParam() { Reset(); }
    void Reset() {
        position = Eva::EmMathConst::vZero;
        color.Set(1.0f, 1.0f, 1.0f, 1.0f);
        attenuation_start = 30.0f;
        attenuation_end = 50.0f;
        clip_start = 0.0f;
        clip_end = 0.0f;
        unknown30 = 0;
        name = "";
        unknown58 = 0;
        unknown60 = nullptr;
    }

    Eva::EmVector position;   // +0x00
    Eva::EmColor color;       // +0x10
    float attenuation_start;  // +0x20
    float attenuation_end;    // +0x24
    float clip_start;         // +0x28
    float clip_end;           // +0x2c
    int unknown30;            // +0x30
    std::string name;         // +0x38
    int unknown58;            // +0x58
    void* unknown60;          // +0x60
};
static_assert(sizeof(MapLightParam) == 0x70, "MapLightParam");

// One place of the light list. A place is kept when its light is removed.
struct MapLightEntry {
    enum { FLAG_USED = 1 };

    MapLightEntry();   // 0x140326f40
    ~MapLightEntry();  // 0x14017fac0

    // Fills the place; the light then follows `node` or `object`.
    void Set(const MapLightParam& source, MapObject* new_object, MapNode* new_node);  // 0x140326ff0
    // Returns 0 when the place is free.
    int Update(class MapLight* owner, float dt);  // 0x1403270f0

    int flags;            // +0x00
    MapLightParam param;  // +0x10
    MapObject* object;    // +0x80
    MapNode* node;        // +0x88
};
static_assert(sizeof(MapLightEntry) == 0x90, "MapLightEntry");

// Called once per frame for every used light.
class MapLightUpdate {
public:
    virtual ~MapLightUpdate() {}
    virtual void Invoke(MapLight* owner, MapLightEntry* entry, float dt) = 0;
};

class MapLight {
public:
    MapLight();           // 0x1403268a0
    virtual ~MapLight() { Clear(); }  // 0x140326900
    virtual void Lock() {}
    virtual void Unlock() {}

    // Adds a light, in place of one with the same name. Returns the index of a
    // new place, or -1 when a free place was reused.
    int Add(const MapLightParam& param, MapObject* object, MapNode* node);  // 0x1403269c0
    void Clear();                                                           // 0x140326c00
    void Reset();                                                           // 0x140326cd0
    void Remove(int index);                                                 // 0x140326ce0
    void Remove(const char* name);                                          // 0x140326d50
    int Release();                                                          // 0x140326d70, 1 when deleted
    int Find(const char* name);                                             // 0x140326dc0, -1 if unknown
    void Update(float dt);                                                  // 0x140326e60
    void SetUpdate(MapLightUpdate* update);                                 // 0x140046f40 (folded), sets +0x20

    int m_used_num;                      // +0x08
    std::list<MapLightEntry> m_entries;  // +0x10
    MapLightUpdate* m_update;            // +0x20
    int m_ref_count;                     // +0x28
};
static_assert(sizeof(MapLight) == 0x30, "MapLight");

}  // namespace XG
