#pragma once

#include <deque>

#include <xmmintrin.h>

#include "XG/MapNode.h"
#include "XG/Monitor.h"

namespace XG {

struct HavokConstraintInfo;
struct HavokMaterialTable;
struct HavokMotionPropertiesTable;

// Index of the motion properties of a body; 0xffff is none.
struct HavokMotionPropertiesId {
    HavokMotionPropertiesId() {}

    unsigned short value;
};

// Index of a material.
struct HavokMaterialId {
    HavokMaterialId() {}

    unsigned short value;
};

// The game's physics world, a class of the physics library with its own stepping
// and a list of commands that wait for the next step. The other map files see it
// as MapPhysicsWorld. Name from RTTI; the member names are guesses, and what
// belongs to the library stays opaque.
class HavokWorld {
public:
    virtual ~HavokWorld();  // 0x140302110
    // Two more of the library's base class.
    virtual const void* vf01() const;
    virtual void vf02();
    // cl puts overloads into the table in reverse: 0x1403090f0 comes first.
    virtual void Step(float dt);                // 0x1403090a0
    virtual void Step(float dt, float max_dt);  // 0x1403090f0
    virtual void Simulate(float dt);            // 0x140308f20, not written
    virtual void RunTasks();                    // 0x140309150
    virtual void StartThreads();                // 0x1403056e0
    virtual int FinishThreads();                // 0x140303220

    // Room for a command of `count` words, null-ended when it no longer fits.
    unsigned int* AllocCommand(unsigned int count);  // 0x1403030c0

    // Under the lock of the world.
    MapBodyId AddBody(const MapBodyInfo& info, int arg2, int arg3);  // 0x140303490
    MapConstraintId AddConstraint(const MapConstraintInfo& info);    // 0x140303510
    HavokMaterialId AddMaterial(const void* material);               // 0x140303590
    HavokMotionPropertiesId AddMotionProperties(const void* properties);  // 0x140303610

    HavokMotionPropertiesId GetMotionPropertiesId(MapBodyId body) const;  // 0x1403052c0
    void* GetMotionProperties(HavokMotionPropertiesId id) const;          // 0x1403051d0

    void ProcessCommands();   // 0x1403085b0, not written
    void RemoveReference();   // 0x140308290

    // These wait for the next step. The names follow the callers; Unknown.. where they tell nothing.
    void QueueRemoveBody(MapBodyId body);                                   // 0x1403082a0
    void QueueAddConstraint(const HavokConstraintInfo& info, void* owner, unsigned int* id);  // 0x140308430
    void QueueUnknown8560(MapBodyId body, int arg);                         // 0x140308560
    void QueueUnknown86f0(MapBodyId body, int arg);                         // 0x1403086f0
    void QueueUnknown8740();                                                // 0x140308740
    void QueueProxyVelocity(void* proxy, const MapVector4& velocity);       // 0x140308770
    void QueueVelocity(MapBodyId body, const MapVector4& velocity);         // 0x1403087c0
    void QueueUserData(MapBodyId body, unsigned short key, void* data);     // 0x140308820
    void QueueUnknown8870(MapBodyId body, int value);                       // 0x140308870
    void QueueProxyMove(void* proxy, const MapVector4& target, float seconds);  // 0x140308930
    void QueueUnknown89a0(MapBodyId body, const MapVector4& value);         // 0x1403089a0
    void QueueUnknown8a00(MapBodyId body, float value);                     // 0x140308a00
    void QueueMotionType(MapBodyId body, int type);                         // 0x140308a40
    void QueueProxyPosition(void* proxy, const MapVector4& position);       // 0x140308a80
    void QueueUnknown8ad0(MapBodyId body, const MapVector4& value);         // 0x140308ad0
    void QueueUnknown8b30(MapBodyId body, unsigned char value);             // 0x140308b30
    void QueueReleaseShape(void* shape);                                    // 0x140308e40

private:
    enum { COMMAND_WORDS = 0x44000 };

    // The library forces its helpers inline; the game has this one written into every caller.
    template <class T>
    __forceinline void Queue(unsigned int kind, const T& body);

    unsigned char m_unknown008[0x18];
    MapPhysicsBody* m_bodies;  // +0x020
    unsigned char m_unknown028[0xf0];
    unsigned char* m_motions;  // +0x118, 0x80 bytes each
    unsigned char m_unknown120[0x868];
    HavokMaterialTable* m_materials;                  // +0x988
    HavokMotionPropertiesTable* m_motion_properties;  // +0x990
    unsigned char m_unknown998[0xb8];
    Monitor m_monitor;  // +0xa50
    unsigned char m_unknowna78[0x30];
    int m_steps;  // +0xaa8, nothing is simulated while it is 0. GUESS: name
    unsigned char m_unknownaac[0x84];
    unsigned int* m_commands;           // +0xb30
    volatile long m_command_words;      // +0xb38
    Monitor m_late_monitor;             // +0xb40
    std::deque<unsigned int*> m_late_commands;  // +0xb68, commands that did not fit
};

static_assert(sizeof(HavokWorld) == 0xb90, "HavokWorld");

}  // namespace XG
