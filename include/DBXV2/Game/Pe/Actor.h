#pragma once
#include "Game/Pe/EffectData.h"
#include "Game/Pe/Player.h"
#include "Game/Pe/Runtime.h"
#include "Game/Vfx/Effect.h"

namespace XG {
namespace Eva { class EmDrawContext; }
namespace Game {
namespace Pe {

class Resource;
typedef Vfx::EffectSfix32 FrameTime;  // 16.16 frames

// What an actor starts from; the same values as EffectParam in another order.
struct ActorParam {
    int id;                  // 0x00
    Vfx::IVfxOwner* owner;   // 0x08
    Eva::EmVector position;  // 0x10
    int bone;                // 0x20
    const EffectFile* file;  // 0x28 the shared file when it is null
    unsigned int screen;     // 0x30
    int value3c;
};
static_assert(sizeof(ActorParam) == 0x40, "Pe::ActorParam size");

// Interface of the actors, from vtable 0x141105dd8 (all slots pure but the last).
class IActor : public Job::Helper {
public:
    virtual void Update() = 0;       // [0] GUESS
    virtual void vf01() = 0;
    virtual void Draw(Eva::EmDrawContext* context) = 0;  // [2] GUESS
    virtual void vf03() = 0;
    virtual void Apply() = 0;                       // [4] GUESS
    virtual unsigned short GetPriority() = 0;       // [5] GUESS
    virtual int IsPlaying() = 0;                    // [6] GUESS
    virtual ~IActor() {}                            // [7]
};

// One effect. Size 0x170; the rest of the class is declared as opaque data.
class Actor : public IActor {
public:
    Actor();            // 0x140799da0
    virtual ~Actor();   // 0x140799ea0
    virtual void Update() override;
    virtual void vf01() override;
    virtual void Draw(Eva::EmDrawContext* context) override;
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

    void SetTime(const FrameTime& time);           // 0x14079a340
    const Eva::EmVector& GetPosition() const { return m_position; }
    const FrameTime& GetTime() const { return m_time; }
    const FrameTime& GetLastTime() const { return m_last_time; }
    int IsLoop() const { return m_flags & FLAG_LOOP; }
    int IsStopping() const { return m_flags & FLAG_STOP; }
    unsigned int GetEdge() const { return m_edge; }

private:
    enum { FLAG_LOOP = 1, FLAG_FOLLOW = 2, FLAG_STOP = 4, FLAG_FIRST = 0x10000, FLAG_RESET = 0x20000 };

    void UpdateJob(Job::HandlePrefix* job);  // 0x14079a7c0
    void DrawJob(Job::HandlePrefix* job);
    void Release();  // GUESS: inlined everywhere

    Resource* m_resource;                // 0x20
    Player m_player;                     // 0x30
    unsigned int m_flags;                // 0x100
    FrameTime m_time;                    // 0x104
    FrameTime m_last_time;               // 0x108
    FrameTime m_length;                  // 0x10c
    Vfx::IVfxOwner* m_owner;             // 0x110
    int m_node;                          // 0x118
    Eva::EmVector m_position;            // 0x120
    Eva::EmVector m_offset;              // 0x130
    unsigned int m_screen;               // 0x140
    unsigned int m_edge;                 // 0x144 index of the effect edge, -1 without one
    int m_playing;                       // 0x148
    Job::QueuePrefix* m_update_queue;    // 0x150
    Job::QueuePrefix* m_draw_queue;      // 0x158
    int m_active;                        // 0x160
    int m_unk164;
};
static_assert(sizeof(Actor) == 0x170, "Pe::Actor size");

}  // namespace Pe
}  // namespace Game
}  // namespace XG
