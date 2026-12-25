#pragma once

#include "Eva/EmMath.h"
#include "Job/Helper.h"
#include "Game/Quest/QuestHudObject.h"

namespace XG {
namespace Eva { class EmDrawContext; }
namespace Game {
namespace Quest {

// RTTI (vtable dat_14110a528): the polymorphic layout-fixer base at +0x00.
class QlocQuestObjectLayoutFixer {
public:
    virtual ~QlocQuestObjectLayoutFixer() {}
};

// RTTI QuestObject (vtable dat_14110a538, Job::Helper at +0x08): the base of
// quest field objects. It owns six job slots, registers draw and update jobs
// on request and forwards render-pass subscenes to its virtuals.
// GUESS: method names.
class QuestObject : public Job::Helper, public QlocQuestObjectLayoutFixer {
public:
    QuestObject();           // 0x1407c3ac0
    virtual ~QuestObject();  // 0x1407c3b40; deleting 0x1407c3ca0
    virtual void Create();   // [1] 0x1407c3f00
    virtual void Release();  // [2] 0x1407c3df0
    virtual void vf03() {}
    virtual void Update(float elapsed) {}
    virtual void Draw(Eva::EmDrawContext* ctx) {}
    virtual void DrawSubScene7(Eva::EmDrawContext* ctx) {}
    virtual void DrawSubScene1(Eva::EmDrawContext* ctx) {}
    virtual int vf08() { return 1; }
    virtual void SetFlags(int flags, int enable);  // [9] 0x1407c3fb0
    virtual int TestFlags(int flags);              // [10] 0x1407c3ef0
    virtual void SetPosition(const Eva::EmVector& position) { m_position60 = position; }
    virtual void vf12() {}
    virtual void SetState(int state);  // [13] 0x1407c3fd0
    virtual void OnPickUp(int player) {}  // [14] GUESS: name (QuestPickUpObject)
    virtual void vf15(int arg) {}

    int IsChildFlag2();  // 0x1407c3f90
    // Out-of-line accessors in other units (identical-code folded).
    int GetKind();                           // ICF 0x14021c260 (m_unk80)
    void SetKind(int kind);                  // ICF 0x14047e8c0 (m_unk80)
    int GetState();                          // ICF 0x1401c87c0 (m_state84)
    const Eva::EmVector* GetPosition();      // ICF 0x1403d0e40 (&m_position60)
    const Eva::EmVector* GetAxis();          // ICF 0x1400476b0 (&m_axis70)

    void RegisterDrawJob(int section);           // 0x1407c3fe0
    void RegisterSubScene21Job(int section);     // 0x1407c4040
    void RegisterSubScene1Job(int section);      // 0x1407c40a0
    void RegisterSubScene7Job(int section);      // 0x1407c4100
    void RegisterUpdateJob(int section);         // 0x1407c4160

protected:
    void DrawJob(Job::HandlePrefix* job);           // 0x1407c41c0
    void UpdateJob(Job::HandlePrefix* job);         // 0x1407c42b0
    void SubScene1Job(Job::HandlePrefix* job);      // 0x1407c4320
    void SubScene21Job(Job::HandlePrefix* job);     // 0x1407c43b0
    void SubScene7Job(Job::HandlePrefix* job);      // 0x1407c4440
    static void CallDrawSubScene7(Eva::EmDrawContext* ctx, void* user);  // 0x1407c4300
    static void CallDrawSubScene1(Eva::EmDrawContext* ctx, void* user);  // 0x1407c44d0


    Job::HandlePrefix* m_jobs20[6];  // +0x20
    int m_flags50;                   // +0x50
    QuestHudObject* m_child58;        // +0x58
    Eva::EmVector m_position60;      // +0x60
    Eva::EmVector m_axis70;          // +0x70
    int m_unk80;                     // +0x80
    int m_state84;                   // +0x84
};

}  // namespace Quest
}  // namespace Game
}  // namespace XG
