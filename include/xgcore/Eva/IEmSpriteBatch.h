#pragma once
#include "XG/Api.h"
#include "Eva/Sfix.h"

namespace XG {
namespace Eva {

class IEmSpriteNode;
class EmDrawContext;

// Which entries of a batch a call applies to, compared with the entry's id.
// GUESS: names; the task system has a similar enum.
enum EmSpriteBatchEval {
    kBatchEval_Any = 0,    // any bit of the id
    kBatchEval_All = 1,    // every bit of the entry's id
    kBatchEval_Equal = 2,  // the same id
    kBatchEval_Every = 3,  // every entry
};

// Draws of the entries after they were collected.
enum EmSpriteBatchSort {
    kBatchSort_None = 0,
    kBatchSort_Descending = 1,  // sort depth, largest first
    kBatchSort_Ascending = 2,   // sort depth, smallest first
    kBatchSort_Texture = 3,
};

// A list of sprite nodes that are updated and drawn together. The slot order
// is the exported table's (0x18034f080, 25 pure slots, then the destructor).
// Names are GUESSES from the bodies and the RoomSearchBg call sites (DBXV2
// 0x14067fda0, 0x1406803e0, 0x140680300).
class XGCORE_API IEmSpriteBatch {
public:
    typedef Sfix<SfixPolicy64> Fix;

    enum {
        FLAG_RELEASE_FINISHED = 1,  // Update drops the entry once its node has finished
        FLAG_UNIQUE = 2,            // SetNode does nothing when the node is already listed
    };

    IEmSpriteBatch(const IEmSpriteBatch& other);
    static IEmSpriteBatch* Instantiate(const char* name, int line, const char* file, void* allocator);

    virtual void Uninstantiate() = 0;                                                                // 0
    virtual void SetNode(IEmSpriteNode* node, unsigned int index, int flags, float delay) = 0;       // 1
    virtual void Remove(unsigned int index, int eval) = 0;                                           // 2
    virtual void RemoveNode(IEmSpriteNode* node) = 0;                                                // 3
    virtual void Reset(unsigned int index, int eval) = 0;                                            // 4
    virtual void Update(unsigned int index, int eval) = 0;                                           // 5
    virtual void Draw(EmDrawContext* context, unsigned int index, int eval, int sort) = 0;           // 6
    virtual void SetTechniqueByName(const char* name, int slot, unsigned int index, int eval) = 0;   // 7
    virtual void SetTechnique(int technique, int slot, unsigned int index, int eval) = 0;            // 8
    virtual void AddFrameFix(const Fix& frame, unsigned int index, int eval) = 0;                    // 9
    virtual void AddFrameInt(int frame, unsigned int index, int eval) = 0;                           // 10
    virtual void AddFramePer(float per, unsigned int index, int eval) = 0;                           // 11
    virtual void AddFrameFloat(float frame, unsigned int index, int eval) = 0;                       // 12
    virtual void SetFrameFix(const Fix& frame, unsigned int index, int eval) = 0;                    // 13
    virtual void SetFrameInt(int frame, unsigned int index, int eval) = 0;                           // 14
    virtual void SetFramePer(float per, unsigned int index, int eval) = 0;                           // 15
    virtual void SetFrameFloat(float frame, unsigned int index, int eval) = 0;                       // 16
    virtual void SetStepFix(const Fix& step, unsigned int index, int eval) = 0;                      // 17
    virtual void SetStepInt(int step, unsigned int index, int eval) = 0;                             // 18
    virtual void SetStepCount(int count, unsigned int index, int eval) = 0;                          // 19
    virtual void SetStepFloat(float step, unsigned int index, int eval) = 0;                         // 20
    virtual int IsFinished(unsigned int index, int eval) const = 0;                                  // 21
    virtual void SetFlag(unsigned int flag, int on, unsigned int index, int eval) = 0;               // 22
    virtual int Contains(IEmSpriteNode* node) const = 0;                                             // 23
    virtual int GetCount() const = 0;                                                                // 24

protected:
    IEmSpriteBatch() {}
    virtual ~IEmSpriteBatch();  // 25
};

}  // namespace Eva
}  // namespace XG
