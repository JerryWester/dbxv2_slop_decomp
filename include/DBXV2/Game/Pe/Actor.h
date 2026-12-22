#pragma once
#include "Game/Pe/Runtime.h"

namespace XG {
namespace Game {
namespace Pe {

// What an actor starts from; the same values as EffectParam in another order.
struct ActorParam {
    int id;                  // 0x00
    Vfx::IVfxOwner* owner;   // 0x08
    Eva::EmVector position;  // 0x10
    int bone;                // 0x20
    unsigned __int64 value30;
    unsigned int screen;     // 0x30
    int value3c;
};
static_assert(sizeof(ActorParam) == 0x40, "Pe::ActorParam size");

// Interface of the actors, from vtable 0x141105dd8 (all slots pure but the last).
class IActor {
public:
    virtual void vf00() = 0;
    virtual void vf01() = 0;
    virtual void vf02() = 0;
    virtual void vf03() = 0;
    virtual void Apply() = 0;                       // [4] GUESS
    virtual unsigned short GetPriority() = 0;       // [5] GUESS
    virtual int IsPlaying() = 0;                    // [6] GUESS
    virtual ~IActor() {}                            // [7]
};

// One effect. Size 0x170; the rest of the class is declared as opaque data.
class Actor : public IActor, public Job::Helper {
public:
    Actor();            // 0x140799da0
    virtual ~Actor();   // 0x140799ea0
    virtual void vf00() override;
    virtual void vf01() override;
    virtual void vf02() override;
    virtual void vf03() override;
    virtual void Apply() override;
    virtual unsigned short GetPriority() override;
    virtual int IsPlaying() override;

    void SetResource(Resource* resource);           // folded
    void Start(const ActorParam& param);            // 0x140799fd0
    void Stop(Vfx::IVfxOwner* owner);               // 0x14079a1e0
    int GetScreens();                               // 0x14079a210 GUESS: a mask
    void sub_14079a220(Vfx::IVfxOwner* owner);
    void Detach(Vfx::IVfxOwner* owner);             // 0x14079a240
    void Reset();                                   // 0x14079a280
    void RegisterJobs(Job::QueuePrefix* queue0, Job::QueuePrefix* queue1);  // 0x14079a350
    void SetActive(int active) { m_active = active; }

private:
    Resource* m_resource;                // 0x20
    unsigned char m_unk28[8];
    Eva::EmVector m_unk30[19];
    int m_active;                        // 0x160
    int m_unk164[3];
};
static_assert(sizeof(Actor) == 0x170, "Pe::Actor size");

}  // namespace Pe
}  // namespace Game
}  // namespace XG
