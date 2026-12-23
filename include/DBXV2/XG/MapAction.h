#pragma once
// XG::MapAction: a spring between two bodies of the loaded maps. The class name
// comes from RTTI; all member and method names are GUESSES.
#include <cstddef>

#include "XG/MapNode.h"
#include "XG/MapProperty.h"

namespace XG {

class MapAction;

// The spring of the physics library, as far as it is used here.
struct MapSpring {
    static void* operator new(size_t size);
    static void operator delete(void*, size_t) {}
    MapSpring(MapBodyId body_a, MapBodyId body_b);  // 0x140cb02f0
    void SetEnds(const Eva::EmVector& position_a, const Eva::EmVector& position_b, float length);  // 0x140cb03f0

    unsigned char m_unknown00[0x10];
    MapAction* m_owner;  // +0x10
    unsigned char m_unknown18[0x3c];
    float m_strength;      // +0x54
    float m_damping;       // +0x58
    bool m_on_compression;  // +0x5c
    bool m_on_extension;    // +0x5d
};
static_assert(sizeof(MapSpring) == 0x60, "MapSpring");

class MapAction {
public:
    enum { KIND_SPRING = 0xffc40000 };

    MapAction(MapNode* node, const MapProperties* properties);  // 0x14030fbf0
    virtual ~MapAction() {  // 0x14030fc30
        Detach();
    }
    // The physics world removed `spring`; makes a new one.
    virtual void OnRemoved(void* spring);  // 0x14030fc80

    // Makes the spring that the named values describe and adds it to the world.
    // Returns null when an end has no body.
    MapSpring* Create();  // 0x14030fca0
    void Detach() {
        if (m_spring) {
            if (m_spring->m_owner == this) m_spring->m_owner = nullptr;
            m_spring = nullptr;
        }
    }

    MapNode* m_node;                    // +0x08
    const MapProperties* m_properties;  // +0x10
    MapSpring* m_spring;                // +0x18
};
static_assert(sizeof(MapAction) == 0x20, "MapAction");

}  // namespace XG
