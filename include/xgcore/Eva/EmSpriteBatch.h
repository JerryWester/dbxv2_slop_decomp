#pragma once
#include "Eva/EmSpriteAction.h"
#include "Eva/IEmSpriteBatch.h"
#include "Eva/IEmSpriteNode.h"

// The concrete sprite batch and the draw queue behind it. Internal to xgcore;
// class and member names are GUESSES (no RTTI).

namespace XG {
namespace Eva {

// One node of a batch, linked between two sentinels. Pooled by the sprite system.
struct __declspec(align(16)) EmSpriteBatchEntry {
    typedef Sfix<SfixPolicy64> Fix;

    EmSpriteBatchEntry() : next(0), prev(0), index(0), node(0), flags(0), time(Fix::FromRaw(0)), delay(Fix::FromRaw(0)) {}

    static void operator delete(void* p);

    void Unlink() {
        EmSpriteBatchEntry* before = prev;
        EmSpriteBatchEntry* after = next;
        before->next = after;
        after->prev = before;
    }
    void Link(EmSpriteBatchEntry* before, EmSpriteBatchEntry* after) {
        next = after;
        prev = before;
        before->next = this;
        after->prev = this;
    }

    EmSpriteBatchEntry* next;  // 0x00
    EmSpriteBatchEntry* prev;  // 0x08
    unsigned int index;        // 0x10
    IEmSpriteNode* node;       // 0x18
    unsigned int flags;        // 0x20
    Fix time;                  // 0x28: counts up to delay before the node runs
    Fix delay;                 // 0x30
};
static_assert(sizeof(EmSpriteBatchEntry) == 0x40, "sprite batch entry pool stride");

IEmSpriteBatch* CreateSpriteBatch(const char* name, int line, const char* file, void* allocator);  // sub_180079490

class EmSpriteBatch : public IEmSpriteBatch {
public:
    EmSpriteBatch();
    ~EmSpriteBatch();

    void Uninstantiate();
    void SetNode(IEmSpriteNode* node, unsigned int index, int flags, float delay);
    void Remove(unsigned int index, int eval);
    void RemoveNode(IEmSpriteNode* node);
    void Reset(unsigned int index, int eval);
    void Update(unsigned int index, int eval);
    void Draw(EmDrawContext* context, unsigned int index, int eval, int sort);
    void SetTechniqueByName(const char* name, int slot, unsigned int index, int eval);
    void SetTechnique(int technique, int slot, unsigned int index, int eval);
    void AddFrameFix(const Fix& frame, unsigned int index, int eval);
    void AddFrameInt(int frame, unsigned int index, int eval);
    void AddFramePer(float per, unsigned int index, int eval);
    void AddFrameFloat(float frame, unsigned int index, int eval);
    void SetFrameFix(const Fix& frame, unsigned int index, int eval);
    void SetFrameInt(int frame, unsigned int index, int eval);
    void SetFramePer(float per, unsigned int index, int eval);
    void SetFrameFloat(float frame, unsigned int index, int eval);
    void SetStepFix(const Fix& step, unsigned int index, int eval);
    void SetStepInt(int step, unsigned int index, int eval);
    void SetStepCount(int count, unsigned int index, int eval);
    void SetStepFloat(float step, unsigned int index, int eval);
    int IsFinished(unsigned int index, int eval) const;
    void SetFlag(unsigned int flag, int on, unsigned int index, int eval);
    int Contains(IEmSpriteNode* node) const;
    int GetCount() const;

private:
    // What forEach does with an entry.
    struct RemoveFunction;
    struct ResetFunction;
    struct UpdateFunction;
    struct CollectFunction;
    struct SetTechniqueFunction;
    struct AddFrameFixFunction;
    struct AddFramePerFunction;
    struct SetFrameFixFunction;
    struct SetFramePerFunction;
    struct SetStepFixFunction;
    struct SetStepCountFunction;
    struct IsFinishedFunction;
    struct SetFlagFunction;

    template <class Function>
    void forEach(Function& function, unsigned int index, int eval) const;

    EmSpriteBatchEntry* m_head;  // 0x08: sentinel before the first entry
    EmSpriteBatchEntry* m_tail;  // 0x10: sentinel after the last entry
};

}  // namespace Eva
}  // namespace XG
