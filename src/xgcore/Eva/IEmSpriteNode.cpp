#include "Eva/EmSpriteNode.h"
#include "Eva/EmSpriteImpl.h"
#include <string.h>
#include "XG/Heap.h"

namespace XG {
namespace Eva {

IEmSpriteNode::IEmSpriteNode(const IEmSpriteNode&) {}

IEmSpriteNode::~IEmSpriteNode() {}

__declspec(noinline) IEmSpriteNode* IEmSpriteNode::Instantiate(const char* name, int line, const char* file,
                                          const EMS_HEADER* header, int node_index,
                                          EmTextureContainer* textures) {
    EmSpriteNode* node = GetSpriteWork()->m_node_pool.Alloc();
    if (!node) return nullptr;
    if (node->Initialize(header, node_index, textures) < 0) {
        node->Uninstantiate();
        return nullptr;
    }
    return node;
}

IEmSpriteNode* IEmSpriteNode::Instantiate(const char* name, int line, const char* file,
                                          const EMS_HEADER* header, const char* node_name,
                                          EmTextureContainer* textures) {
    EmSpriteNode* node = GetSpriteWork()->m_node_pool.Alloc();
    if (!node) return nullptr;
    int node_index = FindSpriteNodeIndex(header, node_name);
    if (node->Initialize(header, node_index, textures) < 0) {
        node->Uninstantiate();
        return nullptr;
    }
    return node;
}

EmSpriteNode::EmSpriteNode()
    : m_header(nullptr),
      m_record(nullptr),
      m_flags(0),
      m_child(nullptr),
      m_next(nullptr),
      m_parent(nullptr),
      m_action(nullptr),
      m_user_value(0),
      m_user_pointer(nullptr) {}

EmSpriteNode::~EmSpriteNode() {
    EmSpriteNode* child = m_child;
    while (child) {
        EmSpriteNode* next = child->m_next;
        child->Uninstantiate();
        child = next;
    }
    if (m_action) {
        m_action->Uninstantiate();
        m_action = nullptr;
    }
}

void EmSpriteNode::Uninstantiate() { GetSpriteWork()->m_node_pool.Free(this); }

IEmSpriteNode* EmSpriteNode::Clone() {
    EmSpriteNode* node = GetSpriteWork()->m_node_pool.Alloc();
    if (!node) return nullptr;
    node->m_header = m_header;
    node->m_record = m_record;
    node->m_flags = m_flags;
    node->m_child = nullptr;
    node->m_next = nullptr;
    node->m_parent = nullptr;
    node->m_action = nullptr;
    node->m_accum = m_accum;
    if (m_action) node->m_action = static_cast<EmSpriteAction*>(m_action->Clone());
    // The original sets the source node, not the clone, as the parent.
    EmSpriteNode* child = m_child;
    if (child) {
        node->m_child = static_cast<EmSpriteNode*>(child->Clone());
        node->m_child->m_parent = this;
        EmSpriteNode* last = node->m_child;
        for (child = child->m_next; child; child = child->m_next) {
            last->m_next = static_cast<EmSpriteNode*>(child->Clone());
            last->m_next->m_parent = this;
            last = last->m_next;
        }
    }
    node->m_user_value = m_user_value;
    node->m_user_pointer = m_user_pointer;
    return node;
}

// The original inlines EmSpriteAccum::SetDefaultValue here.
static __forceinline void SetDefaultAccum(EmSpriteAccum& accum) {
    accum.m_flags = 0;
    accum.m_translate_x = 0.0f;
    accum.m_translate_y = 0.0f;
    accum.m_translate_z = 0.0f;
    accum.m_offset_x = 0.0f;
    accum.m_offset_y = 0.0f;
    accum.m_trans_scale_x = 1.0f;
    accum.m_trans_scale_y = 1.0f;
    accum.m_rotate = 0.0f;
    accum.m_scale_x = 1.0f;
    accum.m_scale_y = 1.0f;
    accum.m_fade.value = 0;
    accum.m_color[0].Set(1.0f, 1.0f, 1.0f, 1.0f);
    accum.m_color[1].Set(1.0f, 1.0f, 1.0f, 1.0f);
    accum.m_color[2].Set(1.0f, 1.0f, 1.0f, 1.0f);
    accum.m_color[3].Set(1.0f, 1.0f, 1.0f, 1.0f);
}

void EmSpriteNode::Reset() {
    m_flags = m_record->flags;
    SetDefaultAccum(m_accum);
    PushSpriteAccum();
    if (m_action) {
        m_action->Reset();
        m_action->Accumulate();
    }
    for (EmSpriteNode* child = m_child; child; child = child->m_next) child->Reset();
    PopSpriteAccum();
}

void EmSpriteNode::Update() {
    PushSpriteAccum();
    EmSpriteAccum* accum = GetTopSpriteAccum();
    if (m_flags & FLAG_ACCUMULATE) accum->Accumulate(&m_accum);

    const EmSpriteOrigin* origins = GetSpriteWork()->m_origins;
    float x, y;
    if (m_flags & FLAG_ORIGIN_X0) x = origins[0].x;
    else if (m_flags & FLAG_ORIGIN_X1) x = origins[1].x;
    else x = origins[2].x;
    if (m_flags & FLAG_ORIGIN_Y0) y = origins[0].y;
    else if (m_flags & FLAG_ORIGIN_Y1) y = origins[1].y;
    else y = origins[2].y;
    accum->m_offset_x = x;
    accum->m_offset_y = y;

    // The user data is lent to the parts that have none of their own.
    if (m_action) {
        int lent = 0;
        if (GetUserValue() && !m_action->GetUserValue()) {
            m_action->SetUserData(1, GetUserPointer());
            lent = 1;
        }
        m_action->Update();
        if (lent) m_action->SetUserData(0, nullptr);
        m_action->Accumulate();
    }
    for (EmSpriteNode* child = m_child; child; child = child->m_next) {
        int lent = 0;
        if (GetUserValue() && !child->GetUserValue()) {
            child->SetUserData(1, GetUserPointer());
            lent = 1;
        }
        child->Update();
        if (lent) child->SetUserData(0, nullptr);
    }
    PopSpriteAccum();
}

void EmSpriteNode::Draw(EmDrawContext* context) {
    GetSpriteWork()->Begin(context);
    draw(context);
    GetSpriteWork()->End(context);
}

void EmSpriteNode::SetUserData(int value, void* pointer) {
    m_user_value = value;
    m_user_pointer = pointer;
}
int EmSpriteNode::GetUserValue() const { return m_user_value; }
void* EmSpriteNode::GetUserPointer() const { return m_user_pointer; }

void EmSpriteNode::draw(EmDrawContext* context) {
    EmSpriteContext first;
    first.SetInvalidValue();
    const EmSpriteContext* prev = &first;
    if (!(m_flags & FLAG_HIDE_ACTION) && m_action && m_action->IsVisible()) {
        m_action->Draw(context, &first);
        prev = m_action->GetContext();
    }
    for (EmSpriteNode* child = m_child; child; child = child->m_next) prev = child->draw(context, prev);
}

__declspec(noinline) const EmSpriteContext* EmSpriteNode::draw(EmDrawContext* context, const EmSpriteContext* prev) {
    if (!(m_flags & FLAG_HIDE_ACTION) && m_action && m_action->IsVisible()) {
        m_action->Draw(context, prev);
        prev = m_action->GetContext();
    }
    for (EmSpriteNode* child = m_child; child; child = child->m_next) prev = child->draw(context, prev);
    return prev;
}

void EmSpriteNode::Collect() {
    if (!(m_flags & FLAG_HIDE_ACTION) && m_action && m_action->IsVisible()) {
        EmSpriteAction* action = m_action;
        GetSpriteWork()->m_draw_queue.Add(action);
    }
    for (EmSpriteNode* child = m_child; child; child = child->m_next) child->Collect();
}

int EmSpriteNode::GetChildCount() const {
    int count = 0;
    for (const EmSpriteNode* child = m_child; child; child = child->m_next) ++count;
    return count;
}

IEmSpriteNode* EmSpriteNode::GetChild(unsigned int index) {
    EmSpriteNode* child = m_child;
    for (unsigned int i = 0; i < index && child; ++i) child = child->m_next;
    return child;
}
const IEmSpriteNode* EmSpriteNode::GetChildConst(unsigned int index) const {
    const EmSpriteNode* child = m_child;
    for (unsigned int i = 0; i < index && child; ++i) child = child->m_next;
    return child;
}

IEmSpriteNode* EmSpriteNode::GetChildByName(const char* name) {
    EmSpriteNode* child = m_child;
    while (child && strncmp(name, child->GetName(), sizeof(m_record->name)) != 0) child = child->m_next;
    return child;
}
const IEmSpriteNode* EmSpriteNode::GetChildByNameConst(const char* name) const {
    const EmSpriteNode* child = m_child;
    while (child && strncmp(name, child->GetName(), sizeof(m_record->name)) != 0) child = child->m_next;
    return child;
}

IEmSpriteNode* EmSpriteNode::Find(const char* name) {
    for (EmSpriteNode* child = m_child; child; child = child->m_next) {
        if (strncmp(name, child->GetName(), sizeof(m_record->name)) == 0) return child;
        IEmSpriteNode* node = child->Find(name);
        if (node) return node;
    }
    return nullptr;
}
const IEmSpriteNode* EmSpriteNode::FindConst(const char* name) const {
    for (EmSpriteNode* child = m_child; child; child = child->m_next) {
        if (strncmp(name, child->GetName(), sizeof(m_record->name)) == 0) return child;
        const IEmSpriteNode* node = child->Find(name);
        if (node) return node;
    }
    return nullptr;
}

const char* EmSpriteNode::GetName() const { return m_record->name; }

void EmSpriteNode::SetTextureContainer(EmTextureContainer* textures) {
    if (m_action) m_action->SetTextureContainer(textures);
    for (EmSpriteNode* child = m_child; child; child = child->m_next) child->SetTextureContainer(textures);
}

void EmSpriteNode::SetTechniqueByName(const char* name, int slot) {
    EmTechniqueContainer* techniques = EmTechniqueContainer::GetInstance();
    int technique = techniques->GetIndex(name);
    SetTechnique(technique, slot);
}
void EmSpriteNode::SetTechnique(int technique, int slot) {
    if (m_action) m_action->SetTechnique(technique, slot);
    for (EmSpriteNode* child = m_child; child; child = child->m_next) child->SetTechnique(technique, slot);
}

void EmSpriteNode::AddFrameFix(const Fix& frame) {
    if (m_action) m_action->AddFrameFix(Fix(frame));
    for (EmSpriteNode* child = m_child; child; child = child->m_next) child->AddFrameFix(Fix(frame));
}
void EmSpriteNode::AddFrameInt(int frame) { AddFrameFix(Fix::FromInt(frame)); }
void EmSpriteNode::AddFramePer(float per) {
    if (m_action) m_action->AddFramePer(per);
    for (EmSpriteNode* child = m_child; child; child = child->m_next) child->AddFramePer(per);
}
void EmSpriteNode::AddFrameFloat(float frame) { AddFrameFix(Fix::FromFloat(frame)); }

void EmSpriteNode::SetFrameFix(const Fix& frame) {
    if (m_action) m_action->SetFrameFix(Fix(frame));
    for (EmSpriteNode* child = m_child; child; child = child->m_next) child->SetFrameFix(Fix(frame));
}
void EmSpriteNode::SetFrameInt(int frame) { SetFrameFix(Fix::FromInt(frame)); }
void EmSpriteNode::SetFramePer(float per) {
    if (m_action) m_action->SetFramePer(per);
    for (EmSpriteNode* child = m_child; child; child = child->m_next) child->SetFramePer(per);
}
void EmSpriteNode::SetFrameFloat(float frame) { SetFrameFix(Fix::FromFloat(frame)); }

void EmSpriteNode::SetStepFix(const Fix& step) {
    if (m_action) m_action->SetStepFix(Fix(step));
    for (EmSpriteNode* child = m_child; child; child = child->m_next) child->SetStepFix(Fix(step));
}
void EmSpriteNode::SetStepInt(int step) { SetStepFix(Fix::FromInt(step)); }
void EmSpriteNode::SetStepCount(int count) {
    if (m_action) m_action->SetStepCount(count);
    for (EmSpriteNode* child = m_child; child; child = child->m_next) child->SetStepCount(count);
}
void EmSpriteNode::SetStepFloat(float step) { SetStepFix(Fix::FromFloat(step)); }

int EmSpriteNode::IsFinished() const {
    if (m_action && !m_action->IsFinished()) return 0;
    for (const EmSpriteNode* child = m_child; child; child = child->m_next) {
        if (!child->IsFinished()) return 0;
    }
    return 1;
}

void EmSpriteNode::SetFlag(unsigned int flag, int on) {
    if (on) OnFlag(flag);
    else OffFlag(flag);
}
void EmSpriteNode::OnFlag(unsigned int flag) { m_flags |= flag; }
void EmSpriteNode::OffFlag(unsigned int flag) { m_flags &= ~flag; }

int EmSpriteNode::Initialize(const EMS_HEADER* header, int index, EmTextureContainer* textures) {
    if (index < 0 || index >= header->node_count) return -4;
    const char* base = reinterpret_cast<const char*>(header);
    m_header = header;
    m_record = reinterpret_cast<const EMS_NODE*>(
        base + reinterpret_cast<const unsigned int*>(base + header->name_offsets)[index]);
    m_flags = m_record->flags;
    m_child = nullptr;
    m_next = nullptr;
    m_parent = nullptr;
    m_action = nullptr;
    m_accum.SetDefaultValue();

    PushSpriteAccum();
    if (m_record->action) {
        const EMS_ACTION* action =
            reinterpret_cast<const EMS_ACTION*>(reinterpret_cast<const char*>(m_header) + m_record->action);
        m_action = CreateSpriteAction(m_header, action->index, textures);
        m_action->Accumulate();
    }
    if (m_record->child) {
        const EMS_NODE* record =
            reinterpret_cast<const EMS_NODE*>(reinterpret_cast<const char*>(m_header) + m_record->child);
        m_child = static_cast<EmSpriteNode*>(
            IEmSpriteNode::Instantiate(nullptr, -1, nullptr, m_header, record->index, textures));
        m_child->m_parent = this;
        EmSpriteNode* last = m_child;
        while (record->next) {
            record = reinterpret_cast<const EMS_NODE*>(reinterpret_cast<const char*>(m_header) + record->next);
            last->m_next = static_cast<EmSpriteNode*>(
                IEmSpriteNode::Instantiate(nullptr, -1, nullptr, m_header, record->index, textures));
            last->m_next->m_parent = this;
            last = last->m_next;
        }
    }
    PopSpriteAccum();
    return 0;
}

}  // namespace Eva
}  // namespace XG
