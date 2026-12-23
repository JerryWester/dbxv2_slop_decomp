#pragma once
#include "XG/Heap.h"
#include "XG/MapNode.h"

namespace XG {

// Commands that the physics world carries out between two steps, for the
// secondary motion classes. RTTI gives the names of the two functor classes.
// Game/Common/Chara.h declares them too, with one callback of an older reading;
// a unit can only include one of the two. GUESS: member and argument names.
class IHavokCommandCallbackFunctor {
public:
    virtual ~IHavokCommandCallbackFunctor() {}  // ??_G 0x14013ecb0
    virtual void vf01() = 0;                    // folded: 0x14003e980
    virtual void vf02() = 0;                    // folded: 0x140140ab0
};

template <class T>
class HavokCommandCallbackFunctor : public IHavokCommandCallbackFunctor {
public:
    typedef void (T::*Callback)(MapPhysicsWorld* world, int arg, void* user);
    HavokCommandCallbackFunctor(T* object, Callback callback)
        : m_object(object), m_callback(callback), m_cleanup(nullptr) {}
    HavokCommandCallbackFunctor(T* object, Callback callback, Callback cleanup)
        : m_object(object), m_callback(callback), m_cleanup(cleanup) {}
    void vf01() override;
    void vf02() override;

private:
    T* m_object;          // +0x08
    Callback m_callback;  // +0x10
    Callback m_cleanup;   // +0x18
};

struct HavokCallbackCommand {
    HavokCallbackCommand(MapPhysicsWorld* world_, int arg_, IHavokCommandCallbackFunctor* callback_, void* user_)
        : world(world_), arg(arg_), callback(callback_), user(user_) {}

    MapPhysicsWorld* world;
    int arg;
    IHavokCommandCallbackFunctor* callback;
    void* user;
};
#pragma pack(push, 4)
struct HavokTaggedCommand {
    unsigned int tag;
    HavokCallbackCommand body;
};
#pragma pack(pop)

// Queues a call of `callback` and, when given, of `cleanup` after it.
template <class T>
void QueueHavokCallback(MapPhysicsWorld* world, int arg, T* object,
                        void (T::*callback)(MapPhysicsWorld*, int, void*), void* user) {
    HavokCallbackCommand command(
        world, arg, new (nullptr, -1, nullptr) HavokCommandCallbackFunctor<T>(object, callback), user);
    HavokTaggedCommand* slot = static_cast<HavokTaggedCommand*>(world->AllocCommand(9));
    if (slot) {
        slot->tag = 0x80000008;
        slot->body = command;
    }
}
template <class T>
void QueueHavokCallback(MapPhysicsWorld* world, int arg, T* object,
                        void (T::*callback)(MapPhysicsWorld*, int, void*), void* user,
                        void (T::*cleanup)(MapPhysicsWorld*, int, void*)) {
    HavokCallbackCommand command(
        world, arg, new (nullptr, -1, nullptr) HavokCommandCallbackFunctor<T>(object, callback, cleanup), user);
    HavokTaggedCommand* slot = static_cast<HavokTaggedCommand*>(world->AllocCommand(9));
    if (slot) {
        slot->tag = 0x80000008;
        slot->body = command;
    }
}

// Hands a command to the world; expanded into its callers.
inline void SendHavokCommand(const HavokCallbackCommand& command) {
    HavokTaggedCommand* slot = static_cast<HavokTaggedCommand*>(command.world->AllocCommand(9));
    if (slot) {
        slot->tag = 0x80000008;
        slot->body = command;
    }
}

}  // namespace XG
