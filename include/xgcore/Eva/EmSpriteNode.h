#pragma once
#include "Eva/EmSpriteAction.h"
#include "Eva/EmSpriteWork.h"
#include "Eva/IEmSpriteNode.h"

// The concrete sprite node behind IEmSpriteNode. Internal to xgcore: the
// sprite system pools it and the sprite batch collects its actions.

namespace XG {
namespace Eva {

// Node record of an EMS file (header relative offsets). GUESS: names.
struct EMS_NODE {
    unsigned int flags;   // 0x00: initial node flags
    unsigned int child;   // 0x04: first child's record
    unsigned int next;    // 0x08: next sibling's record
    unsigned int unk0c;
    unsigned int action;  // 0x10: action record
    int index;            // 0x14: own index in the file
    unsigned int unk18[2];
    char name[32];        // 0x20
};

// GUESS: name (the class has no RTTI).
class EmSpriteNode : public IEmSpriteNode {
public:
    enum {
        FLAG_ORIGIN_X0 = 0x100,
        FLAG_ORIGIN_X1 = 0x200,
        FLAG_ORIGIN_Y0 = 0x400,
        FLAG_ORIGIN_Y1 = 0x800,
        FLAG_HIDE_ACTION = 0x10000,
        FLAG_ACCUMULATE = 0x20000,  // the node's own m_accum applies
    };

    EmSpriteNode();
    ~EmSpriteNode();

    void Uninstantiate();
    IEmSpriteNode* Clone();
    void Reset();
    void Update();
    void Draw(EmDrawContext* context);
    void SetUserData(int value, void* pointer);
    int GetUserValue() const;
    void* GetUserPointer() const;
    int GetChildCount() const;
    IEmSpriteNode* GetChild(unsigned int index);
    const IEmSpriteNode* GetChildConst(unsigned int index) const;
    IEmSpriteNode* GetChildByName(const char* name);
    const IEmSpriteNode* GetChildByNameConst(const char* name) const;
    IEmSpriteNode* Find(const char* name);
    const IEmSpriteNode* FindConst(const char* name) const;
    IEmSpriteNode* GetNext() { return m_next; }
    const IEmSpriteNode* GetNextConst() const { return m_next; }
    IEmSpriteNode* GetParent() { return m_parent; }
    const IEmSpriteNode* GetParentConst() const { return m_parent; }
    IEmSpriteAction* GetAction() { return m_action; }
    const IEmSpriteAction* GetActionConst() const { return m_action; }
    EmSpriteAccum* GetAccum() { return &m_accum; }
    const EmSpriteAccum* GetAccumConst() const { return &m_accum; }
    const char* GetName() const;
    const EMS_HEADER* GetHeader() const { return m_header; }
    const void* GetRecord() const { return m_record; }
    void SetTextureContainer(EmTextureContainer* textures);
    void SetTechniqueByName(const char* name, int slot);
    void SetTechnique(int technique, int slot);
    void AddFrameFix(const Fix& frame);
    void AddFrameInt(int frame);
    void AddFramePer(float per);
    void AddFrameFloat(float frame);
    void SetFrameFix(const Fix& frame);
    void SetFrameInt(int frame);
    void SetFramePer(float per);
    void SetFrameFloat(float frame);
    void SetStepFix(const Fix& step);
    void SetStepInt(int step);
    void SetStepCount(int count);
    void SetStepFloat(float step);
    int IsFinished() const;
    unsigned int GetFlag() const { return m_flags; }
    void SetFlag(unsigned int flag, int on);
    void OnFlag(unsigned int flag);
    void OffFlag(unsigned int flag);

    int Initialize(const EMS_HEADER* header, int index, EmTextureContainer* textures);
    // Adds the visible actions of this tree to the sprite system's draw queue.
    void Collect();

private:
    void draw(EmDrawContext* context);
    // Returns the render state of the last action drawn.
    const EmSpriteContext* draw(EmDrawContext* context, const EmSpriteContext* prev);

    const EMS_HEADER* m_header;  // 0x08
    const EMS_NODE* m_record;    // 0x10
    unsigned int m_flags;        // 0x18
    EmSpriteNode* m_child;       // 0x20
    EmSpriteNode* m_next;        // 0x28
    EmSpriteNode* m_parent;      // 0x30
    EmSpriteAction* m_action;    // 0x38
    EmSpriteAccum m_accum;       // 0x40
    int m_user_value;            // 0xb0
    void* m_user_pointer;        // 0xb8
};
static_assert(sizeof(EmSpriteNode) == 0xc0, "sprite node pool stride");

// Inline body of IEmSpriteNode::Instantiate: the original inlines it in the
// sprite container (link-time inlining).
__forceinline EmSpriteNode* CreateSpriteNode(const EMS_HEADER* header, int index, EmTextureContainer* textures) {
    EmSpriteNode* node = GetSpriteWork()->m_node_pool.Alloc();
    if (!node) return nullptr;
    if (node->Initialize(header, index, textures) < 0) {
        node->Uninstantiate();
        return nullptr;
    }
    return node;
}

}  // namespace Eva
}  // namespace XG
