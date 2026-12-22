#pragma once
#include <new>
#include "Eva/IEmSpriteAction.h"
#include "Eva/EmSpriteWork.h"
#include "Eva/EmHandlePool.h"

// The concrete sprite action behind IEmSpriteAction. Internal to xgcore: the
// sprite system pools it and the sprite batch draws it.

namespace XG {
namespace Eva {

// Action record of an EMS file (header relative offsets). GUESS: names.
struct EMS_ACTION {
    unsigned int flags;         // 0x00: initial action flags
    unsigned int group_base;    // 0x04: translation and motion tracks
    unsigned int group_cell;    // 0x08: cell and material tracks
    unsigned int group_local;   // 0x0c: local translation, motion and material tracks
    unsigned int group_func;    // 0x10: function track
    unsigned int group_coll;    // 0x14: collision track
    int index;                  // 0x18: own index in the file
    unsigned int unk1c;
    int frame_count;            // 0x20
    EMS_RECT rect;              // 0x24
    char name[32];              // 0x34
};

// Two tracks: the first loops with flag 2, the second with flag 1.
struct EMS_ACTION_GROUP2 {
    unsigned int flags;         // 0x00
    short count1, frames1;      // 0x04
    short count0, frames0;      // 0x08
    unsigned int unk0c;
    unsigned int keys1;         // 0x10
    unsigned int values1;       // 0x14
    unsigned int keys0;         // 0x18
    unsigned int values0;       // 0x1c
};

struct EMS_ACTION_GROUP_LOCAL {
    unsigned int flags;         // 0x00: 0x10/8/0x20 take the base track instead
    short motion_count, motion_frames;      // 0x04
    short trans_count, trans_frames;        // 0x08
    short material_count, material_frames;  // 0x0c
    unsigned int unk10[2];
    unsigned int motion_keys;   // 0x18
    unsigned int motion_values; // 0x1c
    unsigned int trans_keys;    // 0x20
    unsigned int trans_values;  // 0x24
    unsigned int material_keys; // 0x28
    unsigned int material_values;  // 0x2c
};

struct EMS_ACTION_GROUP1 {
    unsigned int flags;         // 0x00
    short count, frames;        // 0x04
    unsigned int keys;          // 0x08
    unsigned int values;        // 0x0c
};

// The action's nine tracks. The target keeps a non-trivial empty destructor
// for them (the constructor and destructor iterate with the EH vector
// helpers); the class name is a GUESS.
class EmSpriteActionControl : public EmSpriteControl {
public:
    ~EmSpriteActionControl() {}

    __forceinline void Setup(const void* keys, int key_count, int frame_count, int loop) {
        m_keys = static_cast<const EMS_KEY*>(keys);
        m_key_count = key_count;
        m_frame = Fix::FromRaw(0);
        m_frame_count = Fix::FromInt(frame_count);
        m_step = Fix::FromRaw(Fix::One());
        m_key_id = 0;
        m_loop_count = 0;
        m_loop = loop;
    }
    __forceinline void Clear() {
        if (m_keys) {
            m_keys = 0;
            m_key_count = 0;
            m_frame = Fix::FromRaw(0);
            m_frame_count = Fix::FromRaw(0);
            m_step = Fix::FromRaw(0);
            m_key_id = 0;
            m_loop_count = -1;
            m_loop = 0;
        }
    }
    __forceinline void Step(Fix scale) {
        Fix step = scale * m_step;
        if (s_lock_step_size) step = Fix::FromRaw(Fix::One());
        m_frame += step;
    }
    __forceinline void UpdateKey() {
        calcCurrentFrame();
        int frame = m_frame.ToInt();
        for (;;) {
            if (m_keys[m_key_id].frame <= frame) {
                int next = m_key_id + 1;
                if (m_keys[next].frame > frame) return;
                m_key_id = next;
            } else {
                m_key_id--;
            }
            if (m_key_id <= 0) {
                m_key_id = 0;
                return;
            }
            if (m_key_id >= m_key_count - 1) {
                m_key_id = m_key_count - 1;
                return;
            }
        }
    }
    __forceinline short KeyId(int offset) const { return static_cast<short>(wrapKeyId(m_key_id + offset)); }
    __forceinline unsigned short Interpolation() const { return m_keys[m_key_id].interpolation; }
};

// Sampler work and draw-hook parameters of the function track.
struct EmSpriteActionUserWork {
    EMS_FUNCTION function;        // 0x00
    unsigned char buffer[32];     // 0x10
};

// The concrete action. GUESS: name (the class has no RTTI).
class EmSpriteAction : public IEmSpriteAction {
public:
    EmSpriteAction();
    ~EmSpriteAction();

    void Uninstantiate();
    IEmSpriteAction* Clone();
    void Reset();
    void Update();
    void Draw(EmDrawContext* context);
    void SetUserData(int value, void* pointer) {
        m_user_value = value;
        m_user_pointer = pointer;
    }
    int GetUserValue() const { return m_user_value; }
    void* GetUserPointer() const { return m_user_pointer; }
    EmSpriteControl* GetControl(int index) { return &m_controls[index]; }
    const EmSpriteControl* GetControlConst(int index) const { return &m_controls[index]; }
    EmSpritePolygon* GetPolygon() { return &m_polygon; }
    const EmSpritePolygon* GetPolygonConst() const { return &m_polygon; }
    EmSpriteContext* GetContext() { return &m_context; }
    const EmSpriteContext* GetContextConst() const { return &m_context; }
    EmSpriteAccum* GetAccum() { return &m_accum; }
    const EmSpriteAccum* GetAccumConst() const { return &m_accum; }
    EmSpriteUserWork* GetUserWork() { return reinterpret_cast<EmSpriteUserWork*>(&m_user_work); }
    const EmSpriteUserWork* GetUserWorkConst() const {
        return reinterpret_cast<const EmSpriteUserWork*>(&m_user_work);
    }
    EmSpriteCollision* GetCollision() { return &m_collision; }
    const EmSpriteCollision* GetCollisionConst() const { return &m_collision; }
    const EMS_HEADER* GetHeader() const { return m_header; }
    const void* GetRecord() const { return m_record; }
    const char* GetName() const { return m_record->name; }
    EmTextureContainer* GetTextureContainer() const { return m_textures; }
    int InitializeByName(const char* name, const EMS_HEADER* header);
    int Initialize(int index, const EMS_HEADER* header);
    void SetTextureContainer(EmTextureContainer* textures) { m_textures = textures; }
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
    int IsVisible() const { return m_state & 1; }
    int IsLoop() const { return m_flags & 0x100; }
    int IsFinished() const { return (m_state & 2) || (m_flags & 0x200); }
    int IsFunctionActive() const { return m_state & 4; }
    unsigned int GetFlag() const { return m_flags; }
    void SetFlag(unsigned int flag, int on) {
        if (on) m_flags |= flag;
        else m_flags &= ~flag;
    }
    void OnFlag(unsigned int flag) { m_flags |= flag; }
    void OffFlag(unsigned int flag) { m_flags &= ~flag; }
    void Accumulate();
    void GetTrans(EMS_ACTION_TRANS* out) const;
    void GetMotion(EMS_ACTION_MOTION* out) const;
    void GetCell(EMS_ACTION_CELL* out) const;
    void GetMaterial(EMS_ACTION_MATERIAL* out, EMS_ACTION_MATERIAL_EX* ex) const;
    void GetLocalTrans(EMS_ACTION_TRANS* out) const;
    void GetLocalMotion(EMS_ACTION_MOTION* out) const;
    void GetLocalMaterial(EMS_ACTION_MATERIAL* out, EMS_ACTION_MATERIAL_EX* ex) const;
    void GetFunction(EMS_ACTION_FUNCTION* out) const;
    void GetCollisionValue(EMS_ACTION_COLLISION* out) const;
    void SetHide(int on) { SetFlag(0x30000000, on); }

    // Draws with the render state of the previous sprite (sprite batches).
    void Draw(EmDrawContext* context, const EmSpriteContext* prev);

private:
    friend class EmSpriteDrawQueue;

    void draw(EmDrawContext* context);
    void evaluate();
    void updatePolygon(const EMS_ACTION_TRANS* trans, const EMS_ACTION_MOTION* motion);
    void updateContext(const EMS_ACTION_CELL* cell, const EMS_ACTION_MATERIAL* material,
                       const EMS_ACTION_MATERIAL_EX* ex);

    const char* data(unsigned int offset) const { return reinterpret_cast<const char*>(m_header) + offset; }

    const EMS_HEADER* m_header;                 // 0x08
    const EMS_ACTION* m_record;                 // 0x10
    EmTextureContainer* m_textures;             // 0x18
    EMS_RECT m_rect;                            // 0x20
    EmSpritePolygon m_polygon;                  // 0x30
    EmSpriteContext m_context;                  // 0xc0
    EmSpriteActionControl m_controls[9];        // 0x140
    EmSpriteAccum m_accum;                      // 0x340
    EmSpriteActionUserWork m_user_work;         // 0x3b0
    EmSpriteCollision m_collision;              // 0x3e0
    int m_technique[3];                         // 0x430
    unsigned int m_flags;                       // 0x43c
    unsigned int m_state;                       // 0x440: 1 visible, 2 finished, 4 hooked, 0x10000 << track active
    int m_user_value;                           // 0x444
    void* m_user_pointer;                       // 0x448
};
static_assert(sizeof(EmSpriteAction) == 0x450, "sprite action pool stride");

// Inline body of IEmSpriteAction::Instantiate: the original inlines it in the
// sprite node (link-time inlining).
__forceinline EmSpriteAction* CreateSpriteAction(const EMS_HEADER* header, int index, EmTextureContainer* textures) {
    EmSpriteAction* action = GetSpriteWork()->m_action_pool.Alloc();
    if (!action) return nullptr;
    if (action->Initialize(index, header) < 0) {
        action->Uninstantiate();
        return nullptr;
    }
    action->SetTextureContainer(textures);
    return action;
}

}  // namespace Eva
}  // namespace XG
