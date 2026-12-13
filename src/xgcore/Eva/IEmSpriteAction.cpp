#include <string.h>
#include <math.h>
#include <new>
#include "Eva/IEmSpriteAction.h"
#include "Eva/EmSpriteWork.h"
#include "Eva/EmTexture.h"
#include "Eva/EmTextureContainer.h"
#include "Eva/EmDrawContext.h"
#include "Eva/EmHandlePool.h"
#include "GE/Resource.h"

namespace XG {
namespace Eva {

// Out of line helpers of the sprite code that no unit owns yet. GUESS: what
// they do, from the call sites.
extern "C" void sub_180078b40(EMS_ACTION_TRANS* out, const EMS_ACTION_TRANS* v0, const EMS_ACTION_TRANS* v1,
                              const EMS_ACTION_TRANS* v2, const EMS_ACTION_TRANS* v3, float t);  // spline
extern "C" void sub_1800787b0(EMS_ACTION_MATERIAL* out, const EMS_ACTION_MATERIAL* a, const EMS_ACTION_MATERIAL* b,
                              float t);  // material lerp
extern "C" void sub_18002a2f0(EmColor* color, const EmColor* target, float t);       // color lerp
extern "C" void sub_180078810(EmColor32* fade, const EmColor32* target, float t);    // fade lerp
extern "C" void sub_1800789b0(EMS_ACTION_MATERIAL* out, const EMS_ACTION_MATERIAL* a, const EMS_ACTION_MATERIAL* b,
                              EMS_ACTION_MATERIAL_EX* out_ex, const EMS_ACTION_MATERIAL_EX* a_ex,
                              const EMS_ACTION_MATERIAL_EX* b_ex, float t);  // four-corner material lerp

// Action record of an EMS file (header relative offsets). GUESS: names.
struct EMS_ACTION {
    unsigned int flags;         // 0x00: initial action flags
    unsigned int group_base;    // 0x04: translation and motion tracks
    unsigned int group_cell;    // 0x08: cell and material tracks
    unsigned int group_local;   // 0x0c: local translation, motion and material tracks
    unsigned int group_func;    // 0x10: function track
    unsigned int group_coll;    // 0x14: collision track
    unsigned int unk18[2];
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

class EmSpriteAction;

// Fixed pool of sprite objects inside the sprite system. GUESS: name.
template <class T>
struct EmSpriteObjectPool {
    void* m_unk00;
    T* m_data;                // 0x08
    T** m_free;               // 0x10
    unsigned char* m_used;    // 0x18
    unsigned int m_capacity;  // 0x20
    unsigned int m_count;     // 0x24
    unsigned int m_peak;      // 0x28
    CRITICAL_SECTION m_cs;    // 0x30

    __declspec(noinline) T* Alloc() {
        EmScopedLock lock(m_cs);
        if (m_count >= m_capacity) return nullptr;
        T* object = new (m_free[m_count++]) T;
        m_used[static_cast<size_t>(reinterpret_cast<char*>(object) - reinterpret_cast<char*>(m_data)) / sizeof(T)] = 1;
        if (m_peak < m_count) m_peak = m_count;
        return object;
    }

    __declspec(noinline) void Free(T* object) {
        if (!object) return;
        EnterCriticalSection(&m_cs);
        if (m_count > 0) {
            object->~T();
            m_free[--m_count] = object;
            m_used[static_cast<size_t>(reinterpret_cast<char*>(object) - reinterpret_cast<char*>(m_data)) / sizeof(T)] = 0;
        }
        LeaveCriticalSection(&m_cs);
    }
};

static __forceinline EmSpriteObjectPool<EmSpriteAction>* GetActionPool() {
    return reinterpret_cast<EmSpriteObjectPool<EmSpriteAction>*>(reinterpret_cast<char*>(GetSpriteWork()) + 8);
}

static __forceinline EmSpriteAccum* GetTopAccum() {
    EmSpriteWork* work = GetSpriteWork();
    if (work->m_accum_stack.m_count == 0) return GetDefaultSpriteAccum();
    return &work->m_accum_stack.m_data[work->m_accum_stack.m_count - 1];
}

static __forceinline void ApplyMotionInline(const EmSpriteAccum* accum, float& scale_x, float& scale_y,
                                            float& rotate) {
    if (accum->m_flags & EmSpriteAccum::FLAG_NO_APPLY_MOTION) return;
    if (accum->m_flags & EmSpriteAccum::FLAG_REPLACE_MOTION) {
        scale_x = accum->m_scale_x;
        scale_y = accum->m_scale_y;
        rotate = accum->m_rotate;
    } else {
        scale_x *= accum->m_scale_x;
        scale_y *= accum->m_scale_y;
        rotate += accum->m_rotate;
    }
}

static __forceinline void SetAccumDefault(EmSpriteAccum& accum) {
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
    for (int i = 0; i < 4; ++i) {
        accum.m_color[i].r = 1.0f;
        accum.m_color[i].g = 1.0f;
        accum.m_color[i].b = 1.0f;
        accum.m_color[i].a = 1.0f;
    }
}

static inline float AbsFloat(float value) {
    float result = value;
    *reinterpret_cast<unsigned int*>(&result) &= 0x7fffffff;
    return result;
}

static __forceinline void SetPolygonUV(EmSpritePolygon& polygon, const EMS_RECT& rect) {
    polygon.m_vertex[0].u = polygon.m_vertex[2].u = rect.left;
    polygon.m_vertex[1].u = polygon.m_vertex[3].u = rect.right;
    polygon.m_vertex[0].v = polygon.m_vertex[1].v = rect.top;
    polygon.m_vertex[2].v = polygon.m_vertex[3].v = rect.bottom;
}

// Sampler work and draw-hook parameters of the function track.
struct EmSpriteActionUserWork {
    EMS_FUNCTION function;        // 0x00
    unsigned char buffer[32];     // 0x10
};

static const EMS_ACTION_TRANS kDefaultTrans = {{{0.0f, 0.0f, 0.0f, 1.0f}}, {{0.0f, 0.0f, 0.0f, 0.0f}}};
static const EMS_ACTION_MOTION kDefaultMotion = {1.0f, 1.0f, 1.0f, 1.0f, 0.0f, {1.0f, 1.0f, 1.0f}};
static const EMS_ACTION_CELL kDefaultCell = {-1, 0, 1.0f, 0, {0.0f, 0.0f, 1.0f, 1.0f}};
static EMS_ACTION_MATERIAL s_default_material = {{{1.0f, 1.0f, 1.0f, 1.0f}}, EmColor32(0), 1, {1.0f, 1.0f}};
static const EMS_ACTION_MATERIAL_EX kDefaultMaterialEx = {
    {{{1.0f, 1.0f, 1.0f, 1.0f}}, {{1.0f, 1.0f, 1.0f, 1.0f}}, {{1.0f, 1.0f, 1.0f, 1.0f}}}, 0, 0, {1.0f, 0.0f}};
static const EMS_ACTION_FUNCTION kDefaultFunction = {{0, {0, 0, 0}}, {1.0f, 0.0f, 0.0f, 0.0f}};
static const EMS_ACTION_COLLISION kDefaultCollision = {0, 0, {0.0f, 0.0f}, {{0.0f, 0.0f, 0.0f, 0.0f}},
                                                       {{0.0f, 0.0f, 0.0f, 1.0f}}};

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

// ---------------------------------------------------------------------------

IEmSpriteAction::IEmSpriteAction() {}
IEmSpriteAction::IEmSpriteAction(const IEmSpriteAction&) {}
IEmSpriteAction::~IEmSpriteAction() {}

IEmSpriteAction* IEmSpriteAction::Instantiate(const char* name, int line, const char* file,
                                              const EMS_HEADER* header, int action_index,
                                              EmTextureContainer* textures) {
    EmSpriteAction* action = GetActionPool()->Alloc();
    if (!action) return nullptr;
    if (action->Initialize(action_index, header) < 0) {
        action->Uninstantiate();
        return nullptr;
    }
    action->SetTextureContainer(textures);
    return action;
}

IEmSpriteAction* IEmSpriteAction::Instantiate(const char* name, int line, const char* file,
                                              const EMS_HEADER* header, const char* action_name,
                                              EmTextureContainer* textures) {
    EmSpriteAction* action = GetActionPool()->Alloc();
    if (!action) return nullptr;
    if (action->InitializeByName(action_name, header) < 0) {
        action->Uninstantiate();
        return nullptr;
    }
    action->SetTextureContainer(textures);
    return action;
}

EmSpriteAction::EmSpriteAction()
    : m_header(0), m_record(0), m_textures(0), m_flags(0), m_state(0), m_user_value(0), m_user_pointer(0) {
    m_rect.left = 0.0f;
    m_rect.top = 0.0f;
    m_rect.right = 0.0f;
    m_rect.bottom = 0.0f;
    for (int i = 0; i < 3; ++i) m_technique[i] = -1;
}

EmSpriteAction::~EmSpriteAction() {}

void EmSpriteAction::Uninstantiate() { GetActionPool()->Free(this); }

IEmSpriteAction* EmSpriteAction::Clone() {
    EmSpriteAction* action = GetActionPool()->Alloc();
    if (!action) return nullptr;
    action->m_header = m_header;
    action->m_record = m_record;
    action->m_textures = m_textures;
    action->m_rect = m_rect;
    action->m_polygon = m_polygon;
    action->m_context = m_context;
    for (int i = 0; i < 9; ++i) action->m_controls[i] = m_controls[i];
    for (int i = 0; i < 3; ++i) action->m_technique[i] = m_technique[i];
    action->m_user_work = m_user_work;
    action->m_collision.m_color = m_collision.m_color;
    action->m_collision.m_type = m_collision.m_type;
    action->m_collision.m_unk08 = m_collision.m_unk08;
    action->m_collision.m_rect = m_collision.m_rect;
    action->m_collision.m_circle = m_collision.m_circle;
    action->m_collision.m_translate_x = m_collision.m_translate_x;
    action->m_collision.m_translate_y = m_collision.m_translate_y;
    action->m_collision.m_scale_x = m_collision.m_scale_x;
    action->m_collision.m_scale_y = m_collision.m_scale_y;
    action->m_collision.m_rotate = m_collision.m_rotate;
    action->m_accum = m_accum;
    action->m_flags = m_flags;
    action->m_state = m_state;
    action->m_user_value = m_user_value;
    action->m_user_pointer = m_user_pointer;
    return action;
}

void EmSpriteAction::Reset() {
    m_flags = 0;
    m_flags = m_record->flags;
    m_state = 1;
    for (int i = 0; i < 9; ++i) m_controls[i].Clear();

    if (m_record->group_base) {
        const EMS_ACTION_GROUP2* group = reinterpret_cast<const EMS_ACTION_GROUP2*>(data(m_record->group_base));
        if (group->keys0) {
            m_controls[0].Setup(data(group->keys0), group->count0, group->frames0, group->flags & 2);
            m_state |= 0x10000;
        }
        if (group->keys1) {
            m_controls[1].Setup(data(group->keys1), group->count1, group->frames1, group->flags & 1);
            m_state |= 0x20000;
        }
    }
    if (m_record->group_cell) {
        const EMS_ACTION_GROUP2* group = reinterpret_cast<const EMS_ACTION_GROUP2*>(data(m_record->group_cell));
        if (group->keys0) {
            m_controls[2].Setup(data(group->keys0), group->count0, group->frames0, group->flags & 2);
            m_state |= 0x40000;
        }
        if (group->keys1) {
            m_controls[3].Setup(data(group->keys1), group->count1, group->frames1, group->flags & 1);
            m_state |= 0x80000;
        }
    }
    if (m_record->group_local) {
        const EMS_ACTION_GROUP_LOCAL* group =
            reinterpret_cast<const EMS_ACTION_GROUP_LOCAL*>(data(m_record->group_local));
        if (group->flags & 0x10) {
            m_state |= 0x2100000;
        } else if (group->trans_keys) {
            m_controls[4].Setup(data(group->trans_keys), group->trans_count, group->trans_frames, group->flags & 2);
            m_state |= 0x100000;
        }
        if (group->flags & 8) {
            m_state |= 0x4200000;
        } else if (group->motion_keys) {
            m_controls[5].Setup(data(group->motion_keys), group->motion_count, group->motion_frames,
                                group->flags & 1);
            m_state |= 0x200000;
        }
        if (group->flags & 0x20) {
            m_state |= 0x8400000;
        } else if (group->material_keys) {
            m_controls[6].Setup(data(group->material_keys), group->material_count, group->material_frames,
                                group->flags & 4);
            m_state |= 0x400000;
        }
    }
    if (m_record->group_func) {
        const EMS_ACTION_GROUP1* group = reinterpret_cast<const EMS_ACTION_GROUP1*>(data(m_record->group_func));
        if (group->keys) {
            m_controls[7].Setup(data(group->keys), group->count, group->frames, group->flags & 1);
            m_state |= 0x800000;
        }
    }
    if (m_record->group_coll) {
        const EMS_ACTION_GROUP1* group = reinterpret_cast<const EMS_ACTION_GROUP1*>(data(m_record->group_coll));
        if (group->keys) {
            m_controls[8].Setup(data(group->keys), group->count, group->frames, group->flags & 1);
            m_state |= 0x1000000;
        }
    }

    m_rect = m_record->rect;
    SetAccumDefault(m_accum);
    for (int i = 0; i < 3; ++i) {
        if (m_technique[i] < 0) m_technique[i] = GetSpriteWork()->GetDefaultTechnique(i);
    }
    m_user_work.function.id = -1;
    m_user_work.function.parameters[0] = 0;
    m_user_work.function.parameters[1] = 0;
    m_user_work.function.parameters[2] = 0;
    memset(m_user_work.buffer, 0, sizeof(m_user_work.buffer));
    m_collision.m_type = EmSpriteCollision::NONE;
    m_collision.m_unk08 = 0;
    m_collision.m_rect.Set(0.0f, 0.0f, 0.0f, 1.0f);
    m_collision.m_circle.Set(0.0f, 0.0f, 0.0f, 1.0f);
    m_collision.m_translate_x = 0.0f;
    m_collision.m_translate_y = 0.0f;
    m_collision.m_scale_x = 1.0f;
    m_collision.m_scale_y = 1.0f;
    m_collision.m_rotate = 0.0f;
    m_collision.m_color.value = 0xffff00ff;
    evaluate();
    if (!(m_flags & 0x1000) && m_rect.left == 0.0f && m_rect.right == 0.0f && m_rect.top == 0.0f &&
        m_rect.bottom == 0.0f) {
        m_state &= ~1u;
    }
}

void EmSpriteAction::Update() {
    if (!(m_flags & 0x200)) {
        Fix scale = GetSpriteWork()->m_step_scale;
        for (int i = 0; i < 9; ++i) {
            if (m_controls[i].m_keys) m_controls[i].Step(scale);
        }
    }
    for (int i = 0; i < 9; ++i) {
        if (!m_controls[i].m_loop_count) goto playing;
    }
    if (m_flags & 0x100) {
        Fix length = Fix::FromInt(m_record->frame_count);
        for (int i = 0; i < 9; ++i) {
            if (m_controls[i].m_keys) m_controls[i].m_frame -= length;
        }
    } else {
        m_state |= 2;
        goto update;
    }
playing:
    m_state &= ~2u;
update:
    for (int i = 0; i < 9; ++i) {
        if (m_controls[i].m_keys) m_controls[i].UpdateKey();
    }
    evaluate();
}

void EmSpriteAction::Draw(EmDrawContext* context) {
    GetSpriteWork()->Begin(context);
    draw(context);
    GetSpriteWork()->End(context);
}

void EmSpriteAction::draw(EmDrawContext* context) {
    int id = m_user_work.function.id;
    IEmSpriteFunction* function = GetSpriteWork()->FindFunction(id);
    if (function) {
        m_context.Apply(context);
        function->PreDraw(this, context);
        m_polygon.Draw(context);
        function->PostDraw(this, context);
    } else {
        m_context.Apply(context);
        m_polygon.Draw(context);
    }
}

void EmSpriteAction::Draw(EmDrawContext* context, const EmSpriteContext* prev) {
    int id = m_user_work.function.id;
    IEmSpriteFunction* function = GetSpriteWork()->FindFunction(id);
    if (function) {
        m_context.Apply(context, prev);
        function->PreDraw(this, context);
        m_polygon.Draw(context);
        function->PostDraw(this, context);
    } else {
        m_context.Apply(context, prev);
        m_polygon.Draw(context);
    }
}

int EmSpriteAction::InitializeByName(const char* name, const EMS_HEADER* header) {
    if (!header) header = m_header;
    const char* base = reinterpret_cast<const char*>(header);
    const unsigned int* table = reinterpret_cast<const unsigned int*>(base + header->reserved18[1]);
    int index;
    for (index = 0; index < static_cast<int>(header->reserved18[0]); ++index) {
        if (!strncmp(name, reinterpret_cast<const EMS_ACTION*>(base + table[index])->name, 32)) goto found;
    }
    index = -1;
found:
    return Initialize(index, header);
}

int EmSpriteAction::Initialize(int index, const EMS_HEADER* header) {
    if (!header) header = m_header;
    if (index < 0 || index >= static_cast<int>(header->reserved18[0])) return -4;
    m_header = header;
    const char* base = reinterpret_cast<const char*>(header);
    m_record = reinterpret_cast<const EMS_ACTION*>(
        base + reinterpret_cast<const unsigned int*>(base + header->reserved18[1])[index]);
    Reset();
    return 0;
}

void EmSpriteAction::SetTechniqueByName(const char* name, int slot) {
    int technique = EmTechniqueContainer::GetInstance()->GetIndex(name);
    SetTechnique(technique, slot);
}

void EmSpriteAction::SetTechnique(int technique, int slot) {
    EmTechniqueContainer::GetInstance();
    m_technique[slot] = technique;
}

void EmSpriteAction::AddFrameFix(const Fix& frame) {
    for (int i = 0; i < 9; ++i) m_controls[i].m_frame += frame;
}
void EmSpriteAction::AddFrameInt(int frame) { AddFrameFix(Fix::FromInt(frame)); }
void EmSpriteAction::AddFramePer(float per) {
    AddFrameFix(Fix::FromFloat(static_cast<float>(m_record->frame_count) * per));
}
void EmSpriteAction::AddFrameFloat(float frame) { AddFrameFix(Fix::FromFloat(frame)); }

void EmSpriteAction::SetFrameFix(const Fix& frame) {
    for (int i = 0; i < 9; ++i) m_controls[i].m_frame = frame;
}
void EmSpriteAction::SetFrameInt(int frame) { SetFrameFix(Fix::FromInt(frame)); }
void EmSpriteAction::SetFramePer(float per) {
    SetFrameFix(Fix::FromFloat(static_cast<float>(m_record->frame_count) * per));
}
void EmSpriteAction::SetFrameFloat(float frame) { SetFrameFix(Fix::FromFloat(frame)); }

void EmSpriteAction::SetStepFix(const Fix& step) {
    for (int i = 0; i < 9; ++i) m_controls[i].m_step = step;
}
void EmSpriteAction::SetStepInt(int step) { SetStepFix(Fix::FromInt(step)); }
void EmSpriteAction::SetStepCount(int count) {
    SetStepFix(Fix::FromRaw(Fix::FromInt(m_record->frame_count).value / count));
}
void EmSpriteAction::SetStepFloat(float step) { SetStepFix(Fix::FromFloat(step)); }

void EmSpriteAction::Accumulate() { GetTopAccum()->Accumulate(&m_accum); }

// --- track evaluation -------------------------------------------------------

static __forceinline void EvalTrans(const EmSpriteActionControl& control, const EMS_ACTION_TRANS* values,
                                    EMS_ACTION_TRANS* out) {
    switch (control.Interpolation()) {
    case 0:
        *out = values[control.KeyId(0)];
        break;
    case 1: {
        short next = control.KeyId(1);
        short current = control.KeyId(0);
        __m128 a = values[current].translate.v;
        float t = control.GetInterpolationRate();
        const EMS_ACTION_TRANS& b = values[next];
        out->translate.v = _mm_add_ps(_mm_mul_ps(_mm_set1_ps(t), _mm_sub_ps(b.translate.v, a)), a);
        break;
    }
    case 2:
    {
        short k3 = control.KeyId(2);
        short k2 = control.KeyId(1);
        short k1 = control.KeyId(0);
        short k0 = control.KeyId(-1);
        float t = control.GetInterpolationRate();
        sub_180078b40(out, &values[k0], &values[k1], &values[k2], &values[k3], t);
    }
        break;
    }
}

static __forceinline void EvalMotion(const EmSpriteActionControl& control, const EMS_ACTION_MOTION* values,
                                     EMS_ACTION_MOTION* out) {
    switch (control.Interpolation()) {
    case 0:
        *out = values[control.KeyId(0)];
        break;
    case 1: {
        short next = control.KeyId(1);
        short current = control.KeyId(0);
        float t = control.GetInterpolationRate();
        const EMS_ACTION_MOTION& b = values[next];
        const EMS_ACTION_MOTION& a = values[current];
        float s = 1.0f - t;
        out->trans_scale_x = a.trans_scale_x * s + b.trans_scale_x * t;
        out->trans_scale_y = a.trans_scale_y * s + b.trans_scale_y * t;
        out->scale_x = a.scale_x * s + b.scale_x * t;
        out->scale_y = a.scale_y * s + b.scale_y * t;
        out->rotate = a.rotate * s + b.rotate * t;
        break;
    }
    }
}

// sub_1800787b0, which LTCG inlined into the evaluators.
static __forceinline void LerpMaterial(EMS_ACTION_MATERIAL* out, const EMS_ACTION_MATERIAL* a,
                                       const EMS_ACTION_MATERIAL* b, float t) {
    out->color.r = a->color.r;
    out->color.g = a->color.g;
    out->color.b = a->color.b;
    out->color.a = a->color.a;
    sub_18002a2f0(&out->color, &b->color, t);
    out->fade = a->fade;
    sub_180078810(&out->fade, &b->fade, t);
    out->blend = a->blend;
}

// Newer files store four corner colors and an alpha test after the material keys.
static __forceinline int HasMaterialEx(const EMS_HEADER* header) {
    const unsigned short* version = reinterpret_cast<const unsigned short*>(header) + 4;
    unsigned short v = version[0];
    if (v < 0x8000) v = static_cast<unsigned short>(((v | 0xfff0) << 5 | (version[1] & 0x1f)) << 6);
    unsigned short major = (v >> 11) & 0xf;
    return major > 2 || (major == 2 && (v & 0x7c0) >= 0x280);
}

static __forceinline void EvalMaterial(const EmSpriteActionControl& control, const EMS_ACTION_MATERIAL* values,
                                       const EMS_ACTION_MATERIAL_EX* ex_values, EMS_ACTION_MATERIAL* out,
                                       EMS_ACTION_MATERIAL_EX* ex) {
    switch (control.Interpolation()) {
    case 0:
        *out = values[control.KeyId(0)];
        if (ex) {
            if (ex_values) {
                *ex = ex_values[control.GetKeyId(0)];
            } else {
                *ex = kDefaultMaterialEx;
                ex->color[0] = ex->color[1] = ex->color[2] = out->color;
            }
        }
        break;
    case 1:
        if (ex) {
            float t = control.GetInterpolationRate();
            if (ex_values) {
                sub_1800789b0(out, &values[control.GetKeyId(0)], &values[control.GetKeyId(1)], ex,
                              &ex_values[control.GetKeyId(0)], &ex_values[control.GetKeyId(1)], t);
            } else {
                const EMS_ACTION_MATERIAL* b = &values[control.GetKeyId(1)];
                const EMS_ACTION_MATERIAL* a = &values[control.GetKeyId(0)];
                LerpMaterial(out, a, b, t);
                ex->color[2] = out->color;
                ex->color[1] = out->color;
                ex->color[0] = out->color;
                ex->alpha_test_enable = 0;
                ex->alpha_test_value = 0;
            }
        } else {
            const EMS_ACTION_MATERIAL* b = &values[control.KeyId(1)];
            const EMS_ACTION_MATERIAL* a = &values[control.KeyId(0)];
            sub_1800787b0(out, a, b, control.GetInterpolationRate());
        }
        break;
    }
}

void EmSpriteAction::GetTrans(EMS_ACTION_TRANS* out) const {
    const EmSpriteActionControl& control = m_controls[0];
    if (!control.m_keys) {
        *out = kDefaultTrans;
        return;
    }
    const EMS_ACTION_GROUP2* group = reinterpret_cast<const EMS_ACTION_GROUP2*>(data(m_record->group_base));
    EvalTrans(control, reinterpret_cast<const EMS_ACTION_TRANS*>(data(group->values0)), out);
}

void EmSpriteAction::GetMotion(EMS_ACTION_MOTION* out) const {
    const EmSpriteActionControl& control = m_controls[1];
    if (!control.m_keys) {
        *out = kDefaultMotion;
        return;
    }
    const EMS_ACTION_GROUP2* group = reinterpret_cast<const EMS_ACTION_GROUP2*>(data(m_record->group_base));
    EvalMotion(control, reinterpret_cast<const EMS_ACTION_MOTION*>(data(group->values1)), out);
}

void EmSpriteAction::GetCell(EMS_ACTION_CELL* out) const {
    const EmSpriteActionControl& control = m_controls[3];
    if (!control.m_keys) {
        *out = kDefaultCell;
        return;
    }
    const EMS_ACTION_GROUP2* group = reinterpret_cast<const EMS_ACTION_GROUP2*>(data(m_record->group_cell));
    const EMS_ACTION_CELL* values = reinterpret_cast<const EMS_ACTION_CELL*>(data(group->values1));
    switch (control.Interpolation()) {
    case 0:
        *out = values[control.KeyId(0)];
        break;
    case 1: {
        short next = control.KeyId(1);
        short current = control.KeyId(0);
        float t = control.GetInterpolationRate();
        const EMS_ACTION_CELL& b = values[next];
        const EMS_ACTION_CELL& a = values[current];
        float s = 1.0f - t;
        out->uv.left = a.uv.left * s + b.uv.left * t;
        out->uv.top = a.uv.top * s + b.uv.top * t;
        out->uv.right = a.uv.right * s + b.uv.right * t;
        out->uv.bottom = a.uv.bottom * s + b.uv.bottom * t;
        out->texture = a.texture;
        out->address = a.address;
        out->filter = a.filter;
        break;
    }
    }
}

void EmSpriteAction::GetMaterial(EMS_ACTION_MATERIAL* out, EMS_ACTION_MATERIAL_EX* ex) const {
    const EmSpriteActionControl& control = m_controls[2];
    if (!control.m_keys) {
        *out = s_default_material;
        if (ex) *ex = kDefaultMaterialEx;
        return;
    }
    const EMS_ACTION_GROUP2* group = reinterpret_cast<const EMS_ACTION_GROUP2*>(data(m_record->group_cell));
    const EMS_ACTION_MATERIAL* values = reinterpret_cast<const EMS_ACTION_MATERIAL*>(data(group->values0));
    const EMS_ACTION_MATERIAL_EX* ex_values =
        HasMaterialEx(m_header) ? reinterpret_cast<const EMS_ACTION_MATERIAL_EX*>(values + group->count0) : 0;
    EvalMaterial(control, values, ex_values, out, ex);
}

void EmSpriteAction::GetLocalTrans(EMS_ACTION_TRANS* out) const {
    const EmSpriteActionControl& control = m_controls[4];
    if (!control.m_keys) {
        *out = kDefaultTrans;
        return;
    }
    const EMS_ACTION_GROUP_LOCAL* group =
        reinterpret_cast<const EMS_ACTION_GROUP_LOCAL*>(data(m_record->group_local));
    EvalTrans(control, reinterpret_cast<const EMS_ACTION_TRANS*>(data(group->trans_values)), out);
}

void EmSpriteAction::GetLocalMotion(EMS_ACTION_MOTION* out) const {
    const EmSpriteActionControl& control = m_controls[5];
    if (!control.m_keys) {
        *out = kDefaultMotion;
        return;
    }
    const EMS_ACTION_GROUP_LOCAL* group =
        reinterpret_cast<const EMS_ACTION_GROUP_LOCAL*>(data(m_record->group_local));
    EvalMotion(control, reinterpret_cast<const EMS_ACTION_MOTION*>(data(group->motion_values)), out);
}

void EmSpriteAction::GetLocalMaterial(EMS_ACTION_MATERIAL* out, EMS_ACTION_MATERIAL_EX* ex) const {
    const EmSpriteActionControl& control = m_controls[6];
    if (!control.m_keys) {
        *out = s_default_material;
        if (ex) *ex = kDefaultMaterialEx;
        return;
    }
    const EMS_ACTION_GROUP_LOCAL* group =
        reinterpret_cast<const EMS_ACTION_GROUP_LOCAL*>(data(m_record->group_local));
    const EMS_ACTION_MATERIAL* values = reinterpret_cast<const EMS_ACTION_MATERIAL*>(data(group->material_values));
    const EMS_ACTION_MATERIAL_EX* ex_values =
        HasMaterialEx(m_header) ? reinterpret_cast<const EMS_ACTION_MATERIAL_EX*>(values + group->material_count)
                                : 0;
    EvalMaterial(control, values, ex_values, out, ex);
}

void EmSpriteAction::GetFunction(EMS_ACTION_FUNCTION* out) const {
    const EmSpriteActionControl& control = m_controls[7];
    if (!control.m_keys) {
        *out = kDefaultFunction;
        return;
    }
    const EMS_ACTION_GROUP1* group = reinterpret_cast<const EMS_ACTION_GROUP1*>(data(m_record->group_func));
    const EMS_ACTION_FUNCTION* values = reinterpret_cast<const EMS_ACTION_FUNCTION*>(data(group->values));
    switch (control.Interpolation()) {
    case 0:
        *out = values[control.KeyId(0)];
        break;
    case 1: {
        short next = control.KeyId(1);
        short current = control.KeyId(0);
        float t = control.GetInterpolationRate();
        const EMS_ACTION_FUNCTION& b = values[next];
        const EMS_ACTION_FUNCTION& a = values[current];
        out->function.id = a.function.id;
        for (int i = 0; i < 3; ++i) {
            out->function.parameters[i] =
                static_cast<int>(a.function.parameters[i] * (1.0 - t) + b.function.parameters[i] * t);
        }
        break;
    }
    }
}

void EmSpriteAction::GetCollisionValue(EMS_ACTION_COLLISION* out) const {
    const EmSpriteActionControl& control = m_controls[8];
    if (!control.m_keys) {
        *out = kDefaultCollision;
        return;
    }
    const EMS_ACTION_GROUP1* group = reinterpret_cast<const EMS_ACTION_GROUP1*>(data(m_record->group_coll));
    const EMS_ACTION_COLLISION* values = reinterpret_cast<const EMS_ACTION_COLLISION*>(data(group->values));
    switch (control.Interpolation()) {
    case 0:
        *out = values[control.KeyId(0)];
        break;
    case 1: {
        short next = control.KeyId(1);
        short current = control.KeyId(0);
        float t = control.GetInterpolationRate();
        const EMS_ACTION_COLLISION& b = values[next];
        const EMS_ACTION_COLLISION& a = values[current];
        if (a.type != b.type) {
            *out = a;
        } else {
            out->type = a.type;
            out->unk04 = a.unk04;
            __m128 s = _mm_set1_ps(t);
            out->rect.v = _mm_add_ps(_mm_mul_ps(_mm_sub_ps(b.rect.v, a.rect.v), s), a.rect.v);
            out->circle.v = _mm_add_ps(_mm_mul_ps(_mm_sub_ps(b.circle.v, a.circle.v), s), a.circle.v);
        }
        break;
    }
    }
}

// --- applying the tracks ----------------------------------------------------

void EmSpriteAction::evaluate() {
    EMS_ACTION_TRANS trans = kDefaultTrans;
    EMS_ACTION_MOTION motion = kDefaultMotion;
    EMS_ACTION_MATERIAL material = s_default_material;
    EMS_ACTION_MATERIAL_EX ex = kDefaultMaterialEx;

    if (m_state & 0x2010000) GetTrans(&trans);
    if (m_state & 0x4020000) GetMotion(&motion);
    if (m_state & 0x8040000) GetMaterial(&material, &ex);

    if (m_state & 0x700000) {
        if (m_state & 0x2000000) {
            m_accum.m_translate_x = trans.translate.x;
            m_accum.m_translate_y = trans.translate.y;
            m_accum.m_translate_z = trans.translate.z;
        } else if (m_state & 0x100000) {
            EMS_ACTION_TRANS local;
            GetLocalTrans(&local);
            m_accum.m_translate_x = local.translate.x;
            m_accum.m_translate_y = local.translate.y;
            m_accum.m_translate_z = local.translate.z;
        }
        if (m_state & 0x4000000) {
            m_accum.m_scale_x = motion.scale_x;
            m_accum.m_scale_y = motion.scale_y;
            m_accum.m_rotate = motion.rotate;
            m_accum.m_trans_scale_x = motion.trans_scale_x;
            m_accum.m_trans_scale_y = motion.trans_scale_y;
        } else if (m_state & 0x100000) {
            EMS_ACTION_MOTION local;
            GetLocalMotion(&local);
            m_accum.m_scale_x = local.scale_x;
            m_accum.m_scale_y = local.scale_y;
            m_accum.m_rotate = local.rotate;
            m_accum.m_trans_scale_x = local.trans_scale_x;
            m_accum.m_trans_scale_y = local.trans_scale_y;
        }
        if (m_state & 0x8000000) {
            m_accum.m_color[0] = material.color;
            m_accum.m_color[1] = ex.color[0];
            m_accum.m_color[2] = ex.color[1];
            m_accum.m_color[3] = ex.color[2];
            m_accum.m_fade = material.fade;
        } else if (m_state & 0x400000) {
            EMS_ACTION_MATERIAL local;
            EMS_ACTION_MATERIAL_EX local_ex;
            GetLocalMaterial(&local, &local_ex);
            m_accum.m_color[0] = local.color;
            m_accum.m_color[1] = local_ex.color[0];
            m_accum.m_color[2] = local_ex.color[1];
            m_accum.m_color[3] = local_ex.color[2];
            m_accum.m_fade = local.fade;
        }
    }

    if (m_state & 1) {
        if (!(m_state & 0x10000)) trans = kDefaultTrans;
        if (!(m_state & 0x20000)) motion = kDefaultMotion;
        if (!(m_state & 0x40000)) {
            material = s_default_material;
            ex = kDefaultMaterialEx;
        }
        EnterCriticalSection(&g_sprite_lock);
        EmSpriteAccum* top = GetTopAccum();
        top->ApplyTrans(trans.translate.x, trans.translate.y, trans.translate.z);
        ApplyMotionInline(top, motion.scale_x, motion.scale_y, motion.rotate);
        top->ApplyMaterial(material.color, ex.color[0], ex.color[1], ex.color[2], material.fade);
        LeaveCriticalSection(&g_sprite_lock);
        EMS_ACTION_CELL cell;
        GetCell(&cell);
        updateContext(&cell, &material, &ex);
        updatePolygon(&trans, &motion);
    }

    if (m_state & 0x800000) {
        EMS_ACTION_FUNCTION function;
        GetFunction(&function);
        m_user_work.function = function.function;
        IEmSpriteFunction* hook = GetSpriteWork()->FindFunction(m_user_work.function.id);
        if (hook) {
            m_state |= 4;
            hook->Attach(this);
        } else {
            m_state &= ~4u;
        }
    }

    if (m_state & 0x1000000) {
        EMS_ACTION_COLLISION collision;
        GetCollisionValue(&collision);
        unsigned int state = m_state;
        if (!(state & 1)) {
            if (!(state & 0x10000)) trans = kDefaultTrans;
            if (!(state & 0x20000)) motion = kDefaultMotion;
            EnterCriticalSection(&g_sprite_lock);
            EmSpriteAccum* top = GetTopAccum();
            top->ApplyTrans(trans.translate.x, trans.translate.y, trans.translate.z);
            ApplyMotionInline(top, motion.scale_x, motion.scale_y, motion.rotate);
            LeaveCriticalSection(&g_sprite_lock);
        }
        m_collision.m_type = collision.type;
        m_collision.m_unk08 = collision.unk04;
        m_collision.m_rect.v = collision.rect.v;
        m_collision.m_circle.x = collision.circle.x;
        m_collision.m_circle.y = collision.circle.y;
        m_collision.m_circle.z = collision.circle.z;
        m_collision.m_translate_x = trans.translate.x;
        m_collision.m_translate_y = trans.translate.y;
        if (state & 1) {
            m_collision.m_scale_x = 1.0f;
            m_collision.m_scale_y = 1.0f;
        } else {
            m_collision.m_scale_x = motion.scale_x;
            m_collision.m_scale_y = motion.scale_y;
        }
        if (state & 2) m_collision.m_rotate = 0.0f;
        else m_collision.m_rotate = motion.rotate;
    }
}

void EmSpriteAction::updatePolygon(const EMS_ACTION_TRANS* trans, const EMS_ACTION_MOTION* motion) {
    float scale_x = motion->scale_x;
    float scale_y = motion->scale_y;
    float left = scale_x * m_rect.left;
    float right = scale_x * m_rect.right;
    float top = scale_y * m_rect.top;
    float bottom = scale_y * m_rect.bottom;
    EmSpriteVertex* v = m_polygon.m_vertex;
    if (motion->rotate != 0.0f) {
        float radian = motion->rotate * (3.14159265f / 180.0f);
        float s = sinf(radian);
        float c = cosf(radian);
        v[0].x = left * c + trans->translate.x - top * s;
        v[0].y = left * s + (top * c + trans->translate.y);
        v[1].x = right * c + trans->translate.x - top * s;
        v[1].y = right * s + (top * c + trans->translate.y);
        v[2].x = left * c + trans->translate.x - bottom * s;
        v[2].y = left * s + (bottom * c + trans->translate.y);
        v[3].x = right * c + trans->translate.x - bottom * s;
        v[3].y = right * s + (bottom * c + trans->translate.y);
    } else {
        v[0].x = v[2].x = left + trans->translate.x;
        v[1].x = v[3].x = right + trans->translate.x;
        v[0].y = v[1].y = top + trans->translate.y;
        v[2].y = v[3].y = bottom + trans->translate.y;
    }
    v[0].z = v[1].z = v[2].z = v[3].z = 0.0f;
    m_polygon.m_center_x = trans->translate.x;
    m_polygon.m_center_y = trans->translate.y;
    m_polygon.m_sort_z = Fix::FromFloat(trans->translate.z);

    if (GetSpriteWork()->IsTransform3DEnable()) {
        const EmSpriteTransform3D* transform = GetSpriteWork()->GetTransform3D();
        m_context.m_matrix_enable = 1;
        m_context.m_matrix = transform->m_matrix;
    } else if (m_user_value && m_user_pointer) {
        m_context.m_matrix_enable = 1;
        m_context.m_matrix = *static_cast<const EmMatrix*>(m_user_pointer);
    } else {
        const EmSpriteWork* work = GetSpriteWork();
        m_context.m_matrix_enable = 1;
        m_context.m_matrix = work->m_matrix;
    }
}

void EmSpriteAction::updateContext(const EMS_ACTION_CELL* cell, const EMS_ACTION_MATERIAL* material,
                                   const EMS_ACTION_MATERIAL_EX* ex) {
    unsigned short technique;
    if (cell->texture >= 0 && m_textures) {
        EmTexture* texture = m_textures->m_textures.m_data[static_cast<unsigned int>(cell->texture)];
        unsigned int width, height;
        if (texture->m_texture) {
            width = texture->m_texture->GetWidth();
            height = texture->m_texture->GetHeight();
        } else {
            width = 0;
            height = 0;
        }
        if (m_flags & 0x1000) {
            const EMS_RECT& rect = m_record->rect;
            float fw = static_cast<float>(width);
            float fh = static_cast<float>(height);
            float w = AbsFloat(rect.right - rect.left);
            float h = AbsFloat(rect.top - rect.bottom);
            if (w == 0.0f) {
                m_rect.right = fw * 0.5f;
                m_rect.left = fw * -0.5f;
            } else {
                float inv = 1.0f / w;
                m_rect.left = inv * rect.left * fw;
                m_rect.right = inv * rect.right * fw;
            }
            if (h == 0.0f) {
                m_rect.bottom = fh * 0.5f;
                m_rect.top = fh * -0.5f;
            } else {
                float inv = 1.0f / h;
                m_rect.top = inv * rect.top * fh;
                m_rect.bottom = inv * rect.bottom * fh;
            }
        }
        if (m_flags & 0xc00) {
            if (m_flags & 0x400) {
                EMS_RECT uv = {0.0f, 0.0f, 1.0f, 1.0f};
                SetPolygonUV(m_polygon, uv);
            } else if (m_flags & 0x800) {
                const float k = 1.0f / 255.0f;
                EMS_RECT uv = {cell->uv.left * k, cell->uv.top * k, cell->uv.right * k, cell->uv.bottom * k};
                SetPolygonUV(m_polygon, uv);
            }
        } else {
            float inv_h = 1.0f / height;
            float inv_w = 1.0f / width;
            EMS_RECT uv = {inv_w * cell->uv.left, inv_h * cell->uv.top, inv_w * cell->uv.right,
                           inv_h * cell->uv.bottom};
            SetPolygonUV(m_polygon, uv);
        }
        m_context.m_texture = texture;
        m_context.m_address_u = (cell->address & 2) | 1;
        m_context.m_address_v = ((cell->address & 1) << 1) | 1;
        m_context.m_filter_mip = 0;
        m_context.m_filter_min = (cell->filter & 2) ? 1 : 2;
        m_context.m_filter_mag = (cell->filter & 1) ? 1 : 2;
        technique = static_cast<unsigned short>(m_technique[0]);
    } else {
        m_context.m_texture = 0;
        technique = static_cast<unsigned short>(m_technique[1]);
    }
    m_context.m_technique = technique;
    if (!ex) m_polygon.SetColor(material->color);
    else m_polygon.SetColor(material->color, ex->color[0], ex->color[1], ex->color[2]);
    m_polygon.m_vertex[0].fade = m_polygon.m_vertex[1].fade = m_polygon.m_vertex[2].fade =
        m_polygon.m_vertex[3].fade = material->fade;
    if (static_cast<unsigned int>(material->blend) <= 3) {
        m_context.m_blend = m_context.m_blend_presets[material->blend];
    }
    if (ex && ex->alpha_test_enable && static_cast<unsigned int>(ex->alpha_test_value) <= 0xff) {
        m_context.m_alpha_test = ex->alpha_test_value;
    } else {
        m_context.m_alpha_test = 0xffffffff;
    }
}

}  // namespace Eva
}  // namespace XG
