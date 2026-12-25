#pragma once

#include <deque>
#include <string>
#include <unordered_map>

#include <xmmintrin.h>

#include "XG/MapNode.h"
#include "XG/Monitor.h"

namespace XG {

struct HavokConstraintInfo;
struct HavokMaterialTable;
struct HavokMotionPropertiesTable;
struct HavokBodyJoints;
struct HavokObjectList;
class HavokCommandListener;
class HavokOwnedObject;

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

    // The same under a name; a name that exists gets the new values.
    HavokMaterialId AddMaterial(const char* name, const void* material);  // 0x140302c80
    HavokMotionPropertiesId AddMotionProperties(const char* name, const void* properties);  // 0x140302ea0

    // The ids that belong to a name, 0xffff if there is none.
    HavokMaterialId FindMaterial(const char* name) const;                  // 0x140305100
    HavokMotionPropertiesId FindMotionProperties(const char* name) const;  // 0x1403051f0
    HavokMaterialId FindTriggerMaterial(int kind) const;                   // 0x140305320, one of three

    HavokMotionPropertiesId GetMotionPropertiesId(MapBodyId body) const;  // 0x1403052c0
    void* GetMotionProperties(HavokMotionPropertiesId id) const;          // 0x1403051d0

    void DestroyBody(MapBodyId body);               // 0x140303920, its joints go with it
    void RemoveJoints(MapBodyId body);              // 0x140303ac0
    void RemoveBody(MapBodyId body);                // 0x140307ef0, its joints go with it
    void RemoveMaterial(const char* name);          // 0x140308070
    void RemoveMotionProperties(const char* name);  // 0x140308180
    void ProcessCommands();                         // 0x1403085b0
    // Takes the object over; the one before is deleted. GUESS: arg is a place or a set of events.
    void SetOwnedObject(int arg, HavokOwnedObject* object);  // 0x140308e90
    bool HasOwnedObject() const { return m_owned_object != nullptr; }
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
    void QueueMove(MapBodyId body, const MapVector4& position, const MapVector4& rotation, float seconds);  // 0x1403082d0
    void QueueImpulse(MapBodyId body, const MapVector4& impulse, const MapVector4& position);  // 0x1403083b0
    void QueueVelocities(MapBodyId body, const MapVector4& linear, const MapVector4& angular);  // 0x1403088b0
    void QueueRotation(MapBodyId body, const MapVector4* rotation);    // 0x140308b70, three rows
    void QueueTransform(MapBodyId body, const MapVector4* transform);  // 0x140308c20, four rows
    void QueueTransformAndVelocities(MapBodyId body, const MapVector4* transform, const MapVector4& linear,
                                     const MapVector4& angular);  // 0x140308cf0
    void QueueReleaseShape(void* shape);                                    // 0x140308e40

private:
    enum { COMMAND_WORDS = 0x44000 };

    // Written into every caller in the game.
    template <class T>
    void Queue(unsigned int kind, const T& body);

    unsigned char m_unknown008[8];
    unsigned char m_unknown010[0x10];  // the bodies as the library sees them
    MapPhysicsBody* m_bodies;  // +0x020
    unsigned int m_body_num;   // +0x028
    unsigned char m_unknown02c[0xec];
    unsigned char* m_motions;  // +0x118, 0x80 bytes each
    unsigned char m_unknown120[0x318];
    HavokBodyJoints* m_body_joints;  // +0x438
    HavokObjectList* m_objects;      // +0x440
    unsigned char m_unknown448[0x540];
    HavokMaterialTable* m_materials;                  // +0x988
    HavokMotionPropertiesTable* m_motion_properties;  // +0x990
    unsigned char m_unknown998[0xb8];
    Monitor m_monitor;  // +0xa50
    unsigned char m_unknowna78[0x20];
    HavokCommandListener* m_listener;  // +0xa98, gets some commands in place of the world
    HavokOwnedObject* m_owned_object;  // +0xaa0
    int m_steps;  // +0xaa8, nothing is simulated while it is 0. GUESS: name
    std::unordered_map<std::string, unsigned short> m_material_names;           // +0xab0
    std::unordered_map<std::string, unsigned short> m_motion_properties_names;  // +0xaf0
    unsigned int* m_commands;           // +0xb30
    volatile long m_command_words;      // +0xb38
    Monitor m_late_monitor;             // +0xb40
    std::deque<unsigned int*> m_late_commands;  // +0xb68, commands that did not fit
};

static_assert(sizeof(HavokWorld) == 0xb90, "HavokWorld");

// The filter of the world. Its base belongs to the library.
struct HavokGroupFilter {
    void Enable(unsigned long long groups_a, unsigned long long groups_b);  // 0x140303be0

    unsigned char m_unknown00[0x28];
    unsigned long long m_masks[64];  // +0x28
};

}  // namespace XG
