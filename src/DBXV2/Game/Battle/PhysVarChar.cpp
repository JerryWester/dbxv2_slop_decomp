#include <map>

#include "Eva/Skeleton.h"
#include "Game/Battle/FpfMath.h"
#include "Game/Battle/Mob.h"
#include "Game/Battle/PhysCharHavok.h"
#include "Game/Common/FrameTiming.h"
#include "Game/SystemResourceManager.h"
#include "XG/HavokCommand.h"
#include "XG/MapBodyInfo.h"

namespace XG {

void sub_1403082d0(MapPhysicsWorld* physics, MapBodyId body, const MapVector4& position, const MapVector4& rotation,
                   float seconds);  // queues a move of a body

// The materials of the world.
struct PhysMaterials : MapPhysicsWorld {
    MapMaterialId sub_140305320(int kind) const;
};
void* sub_140c84270(MapPhysicsWorld* physics, int event, MapBodyId body);  // the signal of a body

namespace Game {

extern SystemResourceManager* g_141568308;

namespace Battle {

void NormalizeVector(Eva::EmVector* v);  // 0x140077b10

// Sizes of a costume, a row of the costume table. All are factors; 0 keeps the usual one.
struct CharaBodySizes {
    unsigned char m_unknown00[0x18];
    float m_height18;
    float m_radius1c;
    float m_outerHeight20;
    float m_outerRadius24;
    float m_outerLow28;
    float m_outerPart2c;
};
const CharaBodySizes* sub_14085c850(const void* table, int charaCode, int costume);

extern unsigned char* g_1415681c0;  // the battle

// Which bodies a fighter has, from its BCS file.
struct PhysBodyParam {
    short m_unknown00[2];
    short m_kind04;  // 0: box, 1: sphere, 2: cylinder, 3: capsule
    short m_unknown06;
    int m_unknown08;
    float m_position0c[3];
    float m_angles18[3];
    float m_size24[3];
    unsigned int m_name30;  // offset of the name of the node

    const char* GetName() const {
        return m_name30 != 0 ? reinterpret_cast<const char*>(this) + m_name30 : nullptr;
    }
};
static_assert(sizeof(PhysBodyParam) == 0x34, "PhysBodyParam size");
struct PhysBodyGroup {
    unsigned short m_unknown00;
    unsigned short m_count02;
    unsigned int m_offset04;

    const PhysBodyParam* Get(int index) const {
        if (index >= m_count02) {
            return nullptr;
        }
        unsigned int offset = index * static_cast<unsigned int>(sizeof(PhysBodyParam)) + m_offset04;
        return offset != 0 ? reinterpret_cast<const PhysBodyParam*>(reinterpret_cast<const char*>(this) + offset)
                           : nullptr;
    }
};
struct PhysBodyFile {
    unsigned char m_unknown00[0x12];
    unsigned short m_groups12;
    unsigned char m_unknown14[0x10];
    unsigned int m_offset24;

    const PhysBodyGroup* Get(unsigned int index) const {
        if (index < m_groups12) {
            const char* start = reinterpret_cast<const char*>(this);
            const unsigned int* offsets =
                m_offset24 != 0 ? reinterpret_cast<const unsigned int*>(start + m_offset24) : nullptr;
            unsigned int offset = offsets[index];
            if (offset != 0) {
                return reinterpret_cast<const PhysBodyGroup*>(reinterpret_cast<const char*>(this) + offset);
            }
        }
        return nullptr;
    }
};

typedef void (PhysChar::*PhysContactSlot)(const PhysCharInputEvent& input, const PhysCharContactEvent& event);
void sub_140140fe0(void* signal, PhysChar* character, PhysContactSlot slot, const char* name);

struct PhysListAllocator {
    virtual void vf00();
    virtual void* BlockAlloc(int size);
    virtual void vf02();
    virtual void vf03();
    virtual void BlockFree(void* data, int size);
};
PhysListAllocator* sub_140ab7dc0();
void sub_140ab7df0(void* object);  // counts a reference
void sub_140ab8440(PhysListAllocator* allocator, void* array, int size);  // makes room for one more

extern const MapVector4 g_1414c6b90[4];  // the unit transform
extern const MapVector4 dat_1414c69f0;   // a scale of one

struct PhysVector {
    PhysVector() {}
    PhysVector(const PhysVector& other) { _mm_storeu_ps(reinterpret_cast<float*>(this), other.v); }
    __m128 v;
};
struct PhysTransform {
    PhysTransform() {}
    PhysTransform(const PhysTransform& other) {
        const __m128 r0 = other.r[0].v;
        const __m128 r1 = other.r[1].v;
        const __m128 r2 = other.r[2].v;
        const __m128 r3 = other.r[3].v;
        _mm_storeu_ps(reinterpret_cast<float*>(&r[0]), r0);
        _mm_storeu_ps(reinterpret_cast<float*>(&r[1]), r1);
        _mm_storeu_ps(reinterpret_cast<float*>(&r[2]), r2);
        _mm_storeu_ps(reinterpret_cast<float*>(&r[3]), r3);
    }
    PhysVector r[4];
};
// Holds a reference to a shape.
struct PhysShapeRef {
    PhysShapeRef() {}
    PhysShapeRef(const PhysShapeRef& other) : m_object(other.m_object) {
        if (other.m_object != nullptr) {
            sub_140ab7df0(other.m_object);
        }
    }
    ~PhysShapeRef() {
        if (m_object != nullptr) {
            sub_140ab7e60(m_object);
        }
    }
    void* m_object;
};

// One part of a compound shape.
struct PhysShapePart {
    explicit PhysShapePart(void* shape) {
        m_transform00.r[0].v = g_1414c6b90[0].v;
        m_transform00.r[1].v = g_1414c6b90[1].v;
        m_transform00.r[2].v = g_1414c6b90[2].v;
        m_transform00.r[3].v = g_1414c6b90[3].v;
        m_scale40.v = dat_1414c69f0.v;
        m_shape50.m_object = nullptr;
        m_unk58 = 0xffff;
        m_unk5a = 0xffff;
        reinterpret_cast<unsigned int*>(&m_transform00)[3] = 0x3f000040;
        sub_140ab9340(&m_unknown5c, 0, sizeof(m_unknown5c));
        sub_140c8d050(shape);
        sub_140c8d090(g_1414c6b90);
    }
    PhysShapePart(const PhysShapePart& other)
        : m_transform00(other.m_transform00), m_scale40(other.m_scale40), m_shape50(other.m_shape50),
          m_unk58(other.m_unk58), m_unk5a(other.m_unk5a), m_unknown5c(other.m_unknown5c) {}
    static void* operator new(size_t, void* memory) { return memory; }
    static void operator delete(void*, void*) {}
    static void sub_140ab9340(void* data, int value, int size);  // fills
    void sub_140c8d050(void* shape);
    void sub_140c8d090(const MapVector4* transform);

    PhysTransform m_transform00;
    PhysVector m_scale40;
    PhysShapeRef m_shape50;
    unsigned short m_unk58;  // GUESS: the filter
    unsigned short m_unk5a;
    struct Rest {
        unsigned char bytes[0x1e];
    } m_unknown5c;
};
static_assert(sizeof(PhysShapePart) == 0x80, "PhysShapePart size");

struct PhysShapeList {
    PhysShapeList() : m_data(nullptr), m_size(0), m_capacity(0x80000000) {}
    ~PhysShapeList() {
        PhysListAllocator* allocator = sub_140ab7dc0();
        PhysShapePart* parts = m_data;
        for (int i = m_size - 1; i >= 0; --i) {
            parts[i].~PhysShapePart();
        }
        m_size = 0;
        if (static_cast<int>(m_capacity) >= 0) {
            int size = static_cast<int>(m_capacity & 0x3fffffff) * static_cast<int>(sizeof(PhysShapePart));
            allocator->BlockFree(m_data, size);
        }
    }
    void Add(const PhysShapePart& part) {
        PhysListAllocator* allocator = sub_140ab7dc0();
        if (m_size == static_cast<int>(m_capacity & 0x3fffffff)) {
            sub_140ab8440(allocator, this, sizeof(PhysShapePart));
        }
        void* memory = m_data + m_size;
        new (memory) PhysShapePart(part);
        m_size = m_size + 1;
    }

    PhysShapePart* m_data;
    int m_size;
    unsigned int m_capacity;
};

struct PhysCompoundInfo {
    PhysCompoundInfo(const PhysShapePart* parts, int num, int arg3);  // 0x140c8d310

    void* m_unknown00[5];
};
struct PhysCompoundShape {
    static void* operator new(size_t size) { return AllocPhysics(static_cast<int>(size)); }
    static void operator delete(void*, size_t) {}
    PhysCompoundShape(const PhysCompoundInfo& info);  // 0x140c8ea90

    unsigned char m_unknown00[0xe0];
};

namespace {

inline PhysPoint OnAxis(float y) {
    PhysPoint p;
    p.v = _mm_setr_ps(0.0f, y, 0.0f, 0.0f);
    return p;
}

inline float Max(float a, float b) { return a > b ? a : b; }

// A capsule on the y axis.
inline PhysCapsuleShape* MakeCapsule(const PhysPoint& top, const PhysPoint& bottom, float radius) {
    const int size = sub_140c899e0(8, 6, 0x18, 0x80);
    void* memory = AllocPhysics(size);
    PhysCapsuleShape* shape = new (memory) PhysCapsuleShape(top, bottom, radius);
    shape->m_size08 = static_cast<unsigned short>(size);
    return shape;
}

struct PhysSphereShape {
    static void* operator new(size_t, void* memory) { return memory; }
    static void operator delete(void*, void*) {}
    PhysSphereShape(const PhysPoint& center, float radius);  // 0x140c7de00

    unsigned char m_unknown00[8];
    unsigned short m_size08;
    unsigned char m_unknown0a[0x46];
};
static_assert(sizeof(PhysSphereShape) == 0x50, "allocation size");
inline Eva::EmVector MakePoint(float x, float y, float z) {
    Eva::EmVector p;
    p.v = _mm_setr_ps(x, y, z, 0.0f);
    return p;
}
inline PhysSphereShape* MakeSphere(const PhysPoint& center, float radius) {
    const int size = sizeof(PhysSphereShape);
    void* memory = AllocPhysics(size);
    PhysSphereShape* shape = new (memory) PhysSphereShape(center, radius);
    shape->m_size08 = static_cast<unsigned short>(size);
    return shape;
}

__forceinline __m128 MultiplyRow(Eva::EmVector row, __m128 x, __m128 y, __m128 z, __m128 w) {
    __m128 rw = _mm_mul_ps(w, _mm_set1_ps(row.w));
    __m128 rz = _mm_mul_ps(z, _mm_set1_ps(row.z));
    rz = _mm_add_ps(rz, rw);
    __m128 ry = _mm_mul_ps(y, _mm_set1_ps(row.y));
    __m128 rx = _mm_mul_ps(x, _mm_set1_ps(row.x));
    rx = _mm_add_ps(rx, ry);
    rx = _mm_add_ps(rx, rz);
    return rx;
}
__forceinline Eva::EmMatrix Multiply(const Eva::EmMatrix& a, const Eva::EmMatrix& b) {
    const __m128 x = b.r[0];
    const __m128 y = b.r[1];
    const __m128 z = b.r[2];
    const __m128 w = b.r[3];
    const Eva::EmVector a0 = a.Row(0);
    const Eva::EmVector a1 = a.Row(1);
    const Eva::EmVector a2 = a.Row(2);
    const Eva::EmVector a3 = a.Row(3);
    Eva::EmMatrix result;
    result.r[0] = MultiplyRow(a0, x, y, z, w);
    result.r[1] = MultiplyRow(a1, x, y, z, w);
    result.r[2] = MultiplyRow(a2, x, y, z, w);
    result.r[3] = MultiplyRow(a3, x, y, z, w);
    return result;
}

inline Eva::EmVector Divide(Eva::EmVector a, float b) {
    a.v = _mm_div_ps(a.v, _mm_set1_ps(b));
    return a;
}

// Makes the length one; a zero quaternion becomes no rotation.
inline void NormalizeRotation(Eva::EmVector& q) {
    float square = q.y * q.y + q.x * q.x + q.z * q.z + q.w * q.w;
    if (square == 0.0f) {
        q.v = Eva::EmMathConst::qIdentity.v;
    } else {
        q = Divide(q, sqrtf(square));
    }
}

inline Eva::EmVector DivideAll(const Eva::EmVector& q, float divisor) {
    const __m128 v = _mm_load_ps(&q.x);
    Eva::EmVector result;
    _mm_store_ps(&result.x, _mm_div_ps(v, _mm_set1_ps(divisor)));
    return result;
}
inline void NormalizeTurn(Eva::EmVector& q) {
    const float square = q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w;
    if (square == 0.0f) {
        q.v = Eva::EmMathConst::qIdentity.v;
    } else {
        q = DivideAll(q, sqrtf(square));
    }
}

// Listens to the contacts of a body.
inline void AddContactSlot(MapPhysicsWorld* world, MapBodyId body, PhysChar* character, PhysContactSlot slot,
                           const char* name) {
    MonitorLock lock(world->m_monitor);
    sub_140140fe0(sub_140c84270(world, 0, body), character, slot, name);
}

// Turns around x, then y, then z. The same formula as in Game/Battle/CameraEvent.
inline void SetRotationXYZ(Eva::EmMatrix* m, float x, float y, float z) {
    const Eva::EmMatrix& identity = Eva::EmMathConst::mIdentity;
    m->Row(0) = identity.Row(0);
    m->Row(1) = identity.Row(1);
    m->Row(2) = identity.Row(2);
    m->Row(3) = identity.Row(3);
    const float sx = sinf(x);
    const float cx = cosf(x);
    const float sy = sinf(y);
    const float cy = cosf(y);
    const float sz = sinf(z);
    const float cz = cosf(z);
    m->m[0][0] = cz * cy;
    m->m[0][1] = sz * cy;
    m->m[0][2] = -sy;
    m->m[1][0] = sy * sx * cz - sz * cx;
    m->m[1][1] = sy * sx * sz + cz * cx;
    m->m[1][2] = cy * sx;
    m->m[2][0] = sy * cx * cz + sz * sx;
    m->m[2][1] = sz * sy * cx - cz * sx;
    m->m[2][2] = cy * cx;
}

}  // namespace

void PhysVarChar::SetFilterPart(int on, int index) {
    if (m_filter68 != nullptr && index < m_filter68->m_count78) {
        bool enable = on != 0;
        if (static_cast<bool>((m_filter68->m_parts70[static_cast<short>(index)].m_flags0c >> 6) & 1) != enable) {
            m_filter68->sub_140c8d3c0(PhysPartIndex(index), enable);
            QueueHavokCallback<PhysChar>(m_world08, 0, this, &PhysChar::OnSnapToGround, nullptr);
        }
    }
}

PhysVarChar::PhysVarChar(void* world, Mob* owner) : PhysChar(world, owner), m_value110(-1) {}

// Takes the bodies out of the world and forgets them.
__forceinline void PhysVarChar::RemoveBodies() {
    std::list<PhysVarCharBody>::iterator end = m_bodies100.end();
    for (std::list<PhysVarCharBody>::iterator it = m_bodies100.begin(); it != end; ++it) {
        MapBodyId body(MapBodyId::NoInit{});
        body.value = it->m_body04;
        if (m_world08 != nullptr) {
            if (body.IsValid() && HasBody(m_world08, body)) {
                GetHavok(m_world08)->QueueUnknown86f0(body, 1);
                GetHavok(m_world08)->QueueUnknown8560(body, 1);
            }
        }
    }
    m_bodies100.clear();
}

inline PhysVarChar::~PhysVarChar() {
    m_world08->m_monitor.Lock();
    RemoveBodies();
    m_world08->m_monitor.Unlock();
    PhysChar::vf03();
}

void PhysVarChar::Func141230(int value) { SetFilterPart(value, 0); }

void PhysVarChar::Func141240(int value) {
    SetFilterPart(value, 0);
    SetFilterPart(value, 1);
}

void PhysVarChar::Func141280(int value) {
    SetFilterPart(value, 2);
    SetFilterPart(value, 3);
}

void PhysVarChar::Func1412C0(int value) { SetFilterPart(value, 4); }

void PhysVarChar::Func1412D0(int a, int b) {
    SetBodyGroup(a);
    m_owner10->Func0D57F0();
    if (m_owner10->m_body4d8 != nullptr) {
        m_owner10->m_body4d8->vf150(b);
    }
}

void PhysVarChar::vf03() {
    m_world08->m_monitor.Lock();
    RemoveBodies();
    m_world08->m_monitor.Unlock();
    PhysChar::vf03();
}

void PhysVarChar::Activate() {
    PhysChar::Activate();
    SetFilterPart(0, 2);
    SetFilterPart(0, 3);
    SetFilterPart(0, 4);
    if ((m_owner10->m_stats0b0.m_flags00 & 1) == 0) {
        SetBodyGroup(0);
    }
}

int PhysVarChar::Func141500() { return IsPartOn(2); }

void PhysVarChar::vf06(int* frames) {
    int time = *frames;
    PhysChar::vf06(&time);
    m_world08->m_monitor.Lock();
    const int now = *frames;
    float seconds = (static_cast<float>(now & 0xffff) * (1.0f / 65536.0f) + static_cast<float>(now >> 16)) /
                    Common::GetNominalFrameRate();
    if (seconds > 0.0f) {
        MobBody* model = m_owner10->m_body4d8;
        if (model != nullptr) {
            Eva::Skeleton* skeleton = model->GetSkeleton();
            if (skeleton != nullptr) {
                Eva::EmMatrix place = Eva::EmMathConst::mIdentity;
                model->vf74(&place);
                std::list<PhysVarCharBody>::iterator end = m_bodies100.end();
                for (std::list<PhysVarCharBody>::iterator it = m_bodies100.begin(); it != end; ++it) {
                    MapBodyId body(MapBodyId::NoInit{});
                    body.value = it->m_body04;
                    if (!m_world08->IsBody(body.value & 0xffffff, body.value)) {
                        continue;
                    }
                    MapVector4 position;
                    position.v = _mm_setzero_ps();
                    MapVector4 rotation;
                    const Eva::EmMatrix& node = skeleton->GetNodeGlobalMatrix(it->m_node00);
                    Eva::EmMatrix local = it->m_local10;
                    const Eva::EmMatrix& bone = *PostMultiplyMatrix(&local, &node);
                    Eva::EmMatrix world = Multiply(bone, place);
                    Normalize(world.Row(0));
                    Normalize(world.Row(1));
                    Normalize(world.Row(2));
                    Eva::EmVector turn;
                    SetRotationFromBasis(&turn, &world);
                    NormalizeRotation(turn);
                    rotation.v = _mm_setr_ps(turn.x, turn.y, turn.z, turn.w);
                    position.v = world.r[3];
                    sub_1403082d0(m_world08, body, position, rotation, seconds);
                }
            }
        }
    }
    m_world08->m_monitor.Unlock();
}

// Makes one body at its node, with the shape from the file.
void PhysVarChar::MakeBody(const void* data) {
    const PhysBodyParam* param = static_cast<const PhysBodyParam*>(data);
    if (m_world08 == nullptr || param == nullptr) {
        return;
    }
    MobBody* model = m_owner10->m_body4d8;
    if (model == nullptr) {
        return;
    }
    Eva::Skeleton* skeleton = model->GetSkeleton();
    if (skeleton == nullptr) {
        return;
    }
    const char* name = param->GetName();
    if (name == nullptr) {
        return;
    }
    const int node = skeleton->FindNodeIndex(name);
    MapBodyInfo info;
    const Eva::EmMatrix identity = Eva::EmMathConst::mIdentity;
    {
        Eva::EmMatrix place = identity;
        model->vf74(&place);
        const Eva::EmMatrix& global = skeleton->GetNodeGlobalMatrix(node);
        Eva::EmMatrix local = identity;
        local = Multiply(*PostMultiplyMatrix(&local, &global), place);
        NormalizeVector(&local.Row(0));
        NormalizeVector(&local.Row(1));
        NormalizeVector(&local.Row(2));
        Eva::EmVector turn;
        SetRotationFromBasis(&turn, &local);
        NormalizeTurn(turn);
        info.m_position.v = _mm_setr_ps(local.m[3][0], local.m[3][1], local.m[3][2], 0.0f);
        info.m_rotation.v = _mm_setr_ps(turn.x, turn.y, turn.z, turn.w);
    }
    Eva::EmMatrix local;
    SetRotationXYZ(&local, param->m_angles18[0], param->m_angles18[1], param->m_angles18[2]);
    local.r[3] = _mm_setr_ps(param->m_position0c[0], param->m_position0c[1], param->m_position0c[2], 1.0f);

    const Eva::EmVector& scale = skeleton->GetNodeGlobalTransform(node).scale;
    const float average = (scale.x + scale.y + scale.z) * (1.0f / 3.0f);
    switch (param->m_kind04) {
        case 0: {
            Eva::EmVector half = MakePoint(param->m_size24[0] * 0.5f * scale.x, param->m_size24[1] * 0.5f * scale.y,
                                           param->m_size24[2] * 0.5f * scale.z);
            info.m_shape = sub_140ca06d0(half, 0.01f, MapShapeConfig());
            break;
        }
        case 1: {
            PhysPoint center;
            center.v = _mm_setzero_ps();
            info.m_shape = MakeSphere(center, average * param->m_size24[0]);
            break;
        }
        case 2: {
            Eva::EmVector point;
            const float radius = average * param->m_size24[0];
            point.v = _mm_setr_ps(radius, param->m_size24[1] * 0.5f * average, radius, 0.0f);
            info.m_shape = sub_140ca0b10(point, 8, 0.01f, MapShapeConfig());
            break;
        }
        case 3: {
            PhysPoint top = OnAxis(param->m_size24[1] * 0.5f * average);
            PhysPoint bottom = OnAxis(param->m_size24[1] * -0.5f * average);
            info.m_shape = MakeCapsule(bottom, top, average * param->m_size24[0]);
            break;
        }
    }
    info.m_unknown10 = GetLayers(0xe);
    info.m_motion_type = 1;
    info.m_unknown16 = 5;
    info.m_mass = 10.0f;
    *reinterpret_cast<unsigned int*>(info.m_unknown08) |= 0x10;
    info.m_material = static_cast<PhysMaterials*>(m_world08)->sub_140305320(1).value;

    MapBodyId body = GetHavok(m_world08)->AddBody(info, 0, 0);
    AddContactSlot(m_world08, body, this, &PhysChar::OnContact, "VariableCharInit");
    sub_140c80c50(m_world08, &body, 1, 2, 0);
    sub_14013e5f0(reinterpret_cast<char*>(m_world08) + 0x10, body, 100, &m_owner10);

    PhysVarCharBody entry;
    entry.m_node00 = node;
    entry.m_body04 = body.value;
    entry.m_local10 = local;
    m_bodies100.push_back(entry);
    XG::sub_140ab7e60(info.m_shape);
}

// Makes the bodies of the group the fighter has now.
void PhysVarChar::MakeBodies(MapPhysicsWorld* world, int arg, void* user) {
    if (m_world08 == nullptr || m_owner10->m_files4d0 == nullptr || m_owner10->m_files4d0->GetBcs() == nullptr) {
        return;
    }
    const PhysBodyFile* file = reinterpret_cast<const PhysBodyFile*>(m_owner10->m_files4d0->GetBcs()->m_header08);
    if (file != nullptr) {
        const PhysBodyGroup* group = file->Get(m_value110);
        if (group != nullptr) {
            for (unsigned short i = 0; i < group->m_count02; ++i) {
                const PhysBodyParam* param = group->Get(i);
                if (param != nullptr) {
                    MakeBody(param);
                }
            }
        }
    }
}

void PhysVarChar::SetBodyGroup(int group) {
    if (m_world08 == nullptr) {
        return;
    }
    if (group < 0 && (m_owner10->m_stats0b0.m_flags00 & 1) == 0) {
        group = 0;
    }
    if (m_value110 != group) {
        m_value110 = group;
        m_world08->m_monitor.Lock();
        RemoveBodies();
        MapPhysicsWorld* world = m_world08;
        SendHavokCommand(HavokCallbackCommand(
            world, 0,
            new (nullptr, -1, nullptr) HavokCommandCallbackFunctor<PhysVarChar>(this, &PhysVarChar::MakeBodies),
            nullptr));
        m_world08->m_monitor.Unlock();
    }
}

void* PhysVarChar::vf10() {
    PhysShapeList shapes;
    AddBodyShapes(&shapes);
    PhysPoint top = OnAxis(6.0f);
    PhysPoint bottom = OnAxis(3.8f);
    PhysCapsuleShape* capsule = MakeCapsule(top, bottom, 1.0f);
    AddShape(0xe, capsule, &shapes);
    sub_140ab7e60(capsule);
    void* cylinder = MakeCylinder(11.0f, 0.0f, 4.0f, 2.0f, 9.0f);
    AddShape(0x14, cylinder, &shapes);
    sub_140ab7e60(cylinder);
    AddFormShape(&shapes);
    PhysCompoundInfo info(shapes.m_data, shapes.m_size, 0);
    return new PhysCompoundShape(info);
}

// The capsule of the fighter and the wider cylinder around it.
void PhysVarChar::AddBodyShapes(void* shapes) {
    Mob* owner = m_owner10;
    float height = GetHeight(owner->m_stats0b0);
    float radius = GetRadius(owner->m_stats0b0);
    PhysPoint top = OnAxis(height - radius);
    PhysPoint bottom = OnAxis(radius + 0.25f);
    if (top.f[1] < bottom.f[1]) {
        top.f[1] = bottom.f[1] + 0.01f;
    }
    PhysCapsuleShape* capsule = MakeCapsule(top, bottom, radius);
    AddShape(0xe, capsule, shapes);
    sub_140ab7e60(capsule);

    float heightFactor = 1.2f;
    float radiusFactor = 1.2f;
    float low = 0.25f;
    float part = 0.4f;
    int model = owner->m_stats0b0.m_model0c;
    int costume = owner->m_stats0b0.m_bodyPartSet14;
    if (g_141568308 != nullptr) {
        const void* table = g_141568308->GetCostumeTable();
        if (table != nullptr) {
            const CharaBodySizes* sizes = sub_14085c850(table, model, costume >= 0 ? costume : 0);
            if (sizes != nullptr) {
                if (sizes->m_outerHeight20 > 0.0f) {
                    heightFactor = sizes->m_outerHeight20;
                }
                if (sizes->m_outerRadius24 > 0.0f) {
                    radiusFactor = sizes->m_outerRadius24;
                }
                if (sizes->m_outerLow28 > 0.0f) {
                    low = sizes->m_outerLow28;
                }
                if (sizes->m_outerPart2c > 0.0f) {
                    part = sizes->m_outerPart2c;
                }
            }
        }
    }
    heightFactor = Max(heightFactor * height, 2.3f);
    radiusFactor = Max(radiusFactor * radius, 0.6f);
    void* cylinder =
        MakeCylinder(heightFactor, 0.0f, radiusFactor, heightFactor * part, (1.0f - low) * heightFactor);
    AddShape(0x14, cylinder, shapes);
    sub_140ab7e60(cylinder);
}

void PhysVarChar::AddShape(int layer, void* shape, void* shapes) {
    if (shape != nullptr) {
        PhysShapePart part(shape);
        int group = (layer & 0x3f) << 8;
        part.m_unk58 = static_cast<unsigned short>(group) | 0xff;
        static_cast<PhysShapeList*>(shapes)->Add(part);
    }
}

// A capsule with the sizes of the first other form.
void PhysVarChar::AddFormShape(void* shapes) {
    Mob* owner = m_owner10;
    int model = owner->m_stats0b0.m_model0c;
    float height = GetHeight(owner->m_stats0b0);
    float radius = GetRadius(owner->m_stats0b0);
    if (g_1415681c0 != nullptr && static_cast<unsigned int>(owner->m_index44) < 14) {
        std::map<int, MobCharacterFiles*>& forms =
            reinterpret_cast<std::map<int, MobCharacterFiles*>*>(g_1415681c0 + 0x3978)[owner->m_index44];
        std::map<int, MobCharacterFiles*>::iterator it = forms.find(1);
        if (it != forms.end() && it->second != nullptr) {
            const MobBcsFile* file = it->second->GetBcs();
            if (file != nullptr && file->m_header08 != nullptr) {
                const float* sizes = reinterpret_cast<const float*>(file->m_header08);
                model = *reinterpret_cast<const int*>(reinterpret_cast<const char*>(file) + 0xd0);
                if (sizes[0x3c / 4] > 0.0f) {
                    height = sizes[0x3c / 4];
                }
                if (sizes[0x40 / 4] > 0.0f) {
                    radius = sizes[0x40 / 4];
                }
            }
        }
    }
    if (g_141568308 != nullptr) {
        const void* table = g_141568308->GetCostumeTable();
        if (table != nullptr) {
            const CharaBodySizes* sizes = sub_14085c850(table, model, 0);
            if (sizes != nullptr) {
                if (sizes->m_height18 > 0.0f) {
                    height *= sizes->m_height18;
                }
                if (sizes->m_radius1c > 0.0f) {
                    radius *= sizes->m_radius1c;
                }
            }
        }
    }
    PhysPoint top = OnAxis(height - radius);
    PhysPoint bottom = OnAxis(radius + 0.25f);
    if (top.f[1] < bottom.f[1]) {
        top.f[1] = bottom.f[1] + 0.01f;
    }
    PhysCapsuleShape* capsule = MakeCapsule(top, bottom, radius);
    AddShape(0xe, capsule, shapes);
    sub_140ab7e60(capsule);
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
