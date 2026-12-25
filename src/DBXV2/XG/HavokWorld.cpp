// XG::HavokWorld: the game's side of the physics world. Most members put a command
// into a list that is worked off before the next step.
#include "XG/HavokWorld.h"

#include <intrin.h>
#include <stddef.h>
#include <string.h>

#include "XG/Heap.h"
#include "XG/MapBodyInfo.h"

__declspec(dllimport) void* operator new[](size_t size, const char* name, int line, const char* file);
#define HAVOK_NEW new (nullptr, -1, nullptr)

// Called, not expanded, in the game.
extern template std::string& std::string::assign(const char* const text);
extern template void std::deque<unsigned int*>::clear() noexcept;

namespace XG {

// Bodies of the physics library; the names carry the address.
void sub_140ab7df0(void* object);  // adds a reference
void sub_140ab7e60(void* object);  // drops a reference
void sub_140ab94f0(const char** string);
void sub_140ab9540(const char** string, const char* const* source);
struct HavokLibraryWorld {
    MapBodyId CreateBody(const MapBodyInfo& info, int arg2, int arg3);      // 0x140c808d0
    MapConstraintId CreateConstraint(const MapConstraintInfo& info, int arg2);  // 0x140c82e80
    void RemoveBodies(const MapBodyId* bodies, int num, int arg3);              // 0x140c815a0
    void DestroyBodies(const MapBodyId* bodies, int num, int arg3);             // 0x140c819c0
    void RemoveConstraints(const unsigned int* ids, int num, int arg3);         // 0x140c830e0
};
void sub_140ca9570(void* object);
struct HavokLibraryBodies {
    void GetInfo(MapBodyId body, MapBodyInfo* info) const;  // 0x140c9ae10
};
void sub_140303690(void* object, int arg2, int arg3, int arg4, int arg5);
void sub_140c80680(HavokWorld* world, void* tasks);
int sub_140ad0440(const MapVector4& quaternion, float limit);  // whether it is a rotation
bool sub_140ad18d0(const MapVector4* rotation);                // whether the three rows are good
bool sub_140ace750(const MapVector4* transform);               // whether the four rows are good
// Carries out one command and gives the number of its words. `released` counts the references to give back.
int sub_140303e00(HavokWorld* world, const unsigned int* command, int* released);

struct HavokMaterialTable {
    HavokMaterialId Add(const void* material);  // 0x140ca83d0
    void Set(unsigned short id, const void* material);  // 0x140ca8620
    void Remove(unsigned short id);             // 0x140ca8710
};
struct HavokMotionPropertiesTable {
    HavokMotionPropertiesId Add(const void* properties);  // 0x140caa070
    void Set(unsigned short id, const void* properties);  // 0x140caa1c0
    void Remove(unsigned short id);                       // 0x140caa2b0

    unsigned char m_unknown00[0x28];
    unsigned char* m_entries;  // +0x28, 0x40 bytes each
};

// A material of the library; its pieces are called by address.
struct HavokBaseObject {  // hkBaseObject
    virtual ~HavokBaseObject();  // 0x140ab7dd0
};
struct HavokObject : HavokBaseObject {  // hkReferencedObject
    virtual ~HavokObject() {}

    unsigned int m_size_and_references;  // +0x08
};
struct HavokMaterialName {
    ~HavokMaterialName();  // 0x140ab94f0

    const char* m_text;
};
struct HavokMaterial : HavokObject {
    HavokMaterial();                                          // 0x140ca6ec0
    HavokMaterial& operator=(const HavokMaterial& other);  // 0x140302660

    HavokMaterialName m_name;  // +0x10
    int m_unknown18;           // +0x18, 1 for a material that has a name here
    unsigned char m_unknown1c[0x44];
};
static_assert(sizeof(HavokMaterial) == 0x60, "HavokMaterial");
struct HavokMotionProperties {
    int m_unknown00;  // 1 for a set that has a name here
    int m_unknown04[3];
    __m128 m_unknown10[3];
};

// The number of a joint (MapConstraintId), empty unless it is set.
struct HavokJointId {
    HavokJointId() : value(0x7fffffff) {}  // none

    unsigned int value;
};

// The first joint of each body.
struct HavokBodyJoints {
    HavokJointId GetFirst(MapBodyId body) const {
        if ((body.value & 0xffffff) >= m_num) return HavokJointId();
        return m_first[body.value & 0xffffff];
    }

    unsigned char m_unknown00[0x50];
    HavokJointId* m_first;  // +0x50
    unsigned int m_num;     // +0x58
};
class HavokOwnedObject {
public:
    virtual ~HavokOwnedObject();
};
struct HavokObjectList {
    void Remove(HavokOwnedObject* object);                      // 0x140caa9c0
    void Add(int arg1, HavokOwnedObject* object, int arg3);  // 0x140caa880
};
struct HavokJointCommand {
    HavokJointCommand(unsigned short kind, unsigned int id) : size(0x10), unknown02(0), unknown03(4), kind(kind), id(id) {}

    unsigned short size;
    unsigned char unknown02;
    unsigned char unknown03;
    unsigned short kind;
    unsigned int id;  // +0x08
};
// What the listener gets beside the command. Only the world is set here.
// GUESS: the size, from the stack frame of DestroyBody.
struct HavokListenerInput {
    HavokWorld* world;
    void* m_unknown08;
    void* m_unknown10;
    void* m_unknown18;
    void* m_unknown20;
};
class HavokCommandListener {
public:
    virtual void vf00();
    virtual void OnCommand(const HavokListenerInput& input, const HavokJointCommand& command);  // +0x08
};

// A counted reference and a string of the library.
struct HavokReference {
    HavokReference() : object(nullptr) {}
    ~HavokReference() {
        if (object) sub_140ab7e60(object);
    }
    HavokReference& operator=(const HavokReference& other) {
        if (other.object) sub_140ab7df0(other.object);
        if (object) sub_140ab7e60(object);
        object = other.object;
        return *this;
    }

    void* object;
};
struct HavokString {
    HavokString() : text(nullptr) {}
    ~HavokString() { sub_140ab94f0(&text); }
    HavokString& operator=(const HavokString& other) {
        sub_140ab9540(&text, &other.text);
        return *this;
    }

    const char* text;
};

// What the world needs to add a joint. XG/MapConstraint fills the same record as MapConstraintInfo.
struct HavokConstraintInfo {
    HavokConstraintInfo() : flags(0), id(0x7fffffff) {}

    HavokReference data;   // +0x00
    MapBodyId body_a;      // +0x08
    MapBodyId body_b;      // +0x0c
    unsigned short flags;  // +0x10
    HavokString name;      // +0x18
    unsigned int id;       // +0x20
};

// The task queue and the threads that work on it. Opaque.
struct HavokTaskQueue {
    bool IsEmpty();  // 0x140ad9950, GUESS: name
    void Reset();    // 0x140ad9960, GUESS: name
    void Close();    // 0x140ad98d0, GUESS: name

    unsigned char m_unknown00[0x10];
    unsigned char m_tasks[1];  // +0x10
};
class HavokThreads {
public:
    virtual void vf00();
    virtual void vf01();
    virtual void vf02();
    virtual void vf03();
    virtual void Process(HavokTaskQueue* queue);  // +0x20
    virtual bool IsRunning();                     // +0x28
    virtual void vf06();
    virtual void vf07();
    virtual void Wait();  // +0x40
};
extern HavokTaskQueue* g_1415852b0;
extern HavokThreads* g_1415852b8;

// Commands. A word with the kind and the number of the words that follow comes first.
struct HavokBodyCommand {
    HavokWorld* world;
    MapBodyId body;
    int unknown0c;
};
struct HavokBodyFloatCommand {
    HavokWorld* world;
    MapBodyId body;
    float value;
};
struct HavokBodyByteCommand {
    HavokWorld* world;
    MapBodyId body;
    unsigned char value;
};
struct HavokBodyArgCommand {
    HavokBodyArgCommand(HavokWorld* world, MapBodyId body, int arg);  // 0x140309210

    HavokWorld* world;
    MapBodyId body;
    int arg;
};
struct HavokBodyDataCommand {
    HavokWorld* world;
    MapBodyId body;
    unsigned short key;
    void* data;
};
struct HavokBodyVectorCommand {
    HavokWorld* world;
    MapBodyId body;
    __m128 vector;
};
struct HavokProxyVectorCommand {
    void* proxy;
    __m128 vector;
};
struct HavokProxyMoveCommand {
    void* proxy;
    __m128 vector;
    float seconds;
};
struct HavokConstraintCommand {
    HavokWorld* world;
    HavokConstraintInfo info;
    unsigned int* id;
    void* owner;
};
struct HavokBodyMoveCommand {
    HavokWorld* world;
    MapBodyId body;
    __m128 position;
    __m128 rotation;
    float seconds;
};
template <int kRows>
struct HavokBodyRowsCommand {
    HavokWorld* world;
    MapBodyId body;
    __m128 rows[kRows];
};
struct HavokBodyTwoVectorsCommand {
    HavokWorld* world;
    MapBodyId body;
    __m128 first;
    __m128 second;
};
struct HavokBodyTransformCommand {
    HavokWorld* world;
    MapBodyId body;
    __m128 rows[4];
    __m128 linear;
    __m128 angular;
};
struct HavokShapeCommand {
    HavokWorld* world;
    void* shape;
};

template <class T>
inline void HavokWorld::Queue(unsigned int kind, const T& body) {
    unsigned int* command = AllocCommand(sizeof(T) / 4 + 1);
    if (command) {
        *command = kind << 16 | sizeof(T) / 4;
        memcpy(command + 1, &body, sizeof(T));
    }
}

// Whether x, y and z are numbers.
static inline bool IsNumber(const __m128& v) { return (_mm_movemask_ps(_mm_cmpord_ps(v, v)) & 7) == 7; }

static inline __m128 Load(const MapVector4& v) { return _mm_loadu_ps(reinterpret_cast<const float*>(&v)); }
// Takes a copy of the row, as the commands with a whole transform do.
static inline __m128 LoadRow(MapVector4 v) { return _mm_loadu_ps(reinterpret_cast<const float*>(&v)); }

unsigned int* HavokWorld::AllocCommand(unsigned int count) {
    unsigned int start = _InterlockedExchangeAdd(&m_command_words, count);
    if (start + count >= COMMAND_WORDS) {
        if (start < COMMAND_WORDS) m_commands[start] = 0;
        MonitorLock lock(m_late_monitor);
        unsigned int* command = HAVOK_NEW unsigned int[count];
        m_late_commands.push_back(command);
        return command;
    }
    return &m_commands[start];
}

int HavokWorld::FinishThreads() {
    int busy = !g_1415852b0->IsEmpty();
    if (busy) {
        g_1415852b0->Close();
        if (g_1415852b8->IsRunning()) g_1415852b8->Wait();
    }
    return busy;
}

MapBodyId HavokWorld::AddBody(const MapBodyInfo& info, int arg2, int arg3) {
    MonitorLock lock(m_monitor);
    return reinterpret_cast<HavokLibraryWorld*>(this)->CreateBody(info, arg2, arg3);
}

MapConstraintId HavokWorld::AddConstraint(const MapConstraintInfo& info) {
    MonitorLock lock(m_monitor);
    return reinterpret_cast<HavokLibraryWorld*>(this)->CreateConstraint(info, 0);
}

HavokMaterialId HavokWorld::AddMaterial(const void* material) {
    MonitorLock lock(m_monitor);
    return m_materials->Add(material);
}

HavokMotionPropertiesId HavokWorld::AddMotionProperties(const void* properties) {
    MonitorLock lock(m_monitor);
    return m_motion_properties->Add(properties);
}

HavokMaterialId HavokWorld::AddMaterial(const char* name, const void* material) {
    HavokMaterialId result;
    if (name == nullptr || name[0] == '\0') {
        result.value = 0xffff;
        return result;
    }
    MonitorLock lock(m_monitor);
    HavokMaterialTable* materials = m_materials;
    HavokMaterial copy;
    copy = *static_cast<const HavokMaterial*>(material);
    copy.m_unknown18 = 1;
    const std::unordered_map<std::string, unsigned short>::iterator it = m_material_names.find(name);
    if (it != m_material_names.end()) {
        materials->Set(it->second, &copy);
        result.value = it->second;
        return result;
    }
    unsigned short id = materials->Add(&copy).value;
    m_material_names[name] = id;
    result.value = id;
    return result;
}

HavokMotionPropertiesId HavokWorld::AddMotionProperties(const char* name, const void* properties) {
    HavokMotionPropertiesId result;
    if (name == nullptr || name[0] == '\0') {
        result.value = 0xffff;
        return result;
    }
    HavokMotionProperties copy = *static_cast<const HavokMotionProperties*>(properties);
    copy.m_unknown00 = 1;
    MonitorLock lock(m_monitor);
    const std::unordered_map<std::string, unsigned short>::iterator it = m_motion_properties_names.find(name);
    if (it != m_motion_properties_names.end()) {
        m_motion_properties->Set(it->second, &copy);
        result.value = it->second;
        return result;
    }
    unsigned short id = m_motion_properties->Add(&copy).value;
    m_motion_properties_names[name] = id;
    result.value = id;
    return result;
}

// Prepares an object of the library and passes four values on. GUESS: arg2 is unused.
void sub_140303820(void* object, void*, int arg3, int arg4, int arg5, int arg6) {
    sub_140ca9570(object);
    sub_140303690(object, arg3, arg4, arg5, arg6);
}

void* HavokWorld::GetMotionProperties(HavokMotionPropertiesId id) const {
    return &m_motion_properties->m_entries[id.value * 0x40ll];
}

HavokMotionPropertiesId HavokWorld::GetMotionPropertiesId(MapBodyId body) const {
    HavokMotionPropertiesId result;
    if (body.IsValid()) {
        int motion = *reinterpret_cast<const int*>(m_bodies[body.value & 0xffffff].m_unknown40);
        if (motion != 0x7fffffff) {
            result.value = *reinterpret_cast<const unsigned short*>(m_motions + motion * 0x80ll + 0x38);
            return result;
        }
    }
    result.value = 0xffff;
    return result;
}

void HavokWorld::StartThreads() {
    if (g_1415852b8) {
        if (!g_1415852b8->IsRunning()) {
            g_1415852b0->Reset();
            g_1415852b8->Process(g_1415852b0);
        } else if (g_1415852b0->IsEmpty()) {
            g_1415852b8->Wait();
            g_1415852b0->Reset();
            g_1415852b8->Process(g_1415852b0);
        }
    } else {
        g_1415852b0->Reset();
    }
}

// Whether the handle still belongs to a body of the world.
static inline bool IsBodyOf(const MapPhysicsBody* bodies, unsigned int num, MapBodyId body) {
    const unsigned int index = body.value & 0xffffff;
    if (index == 0xffffff || index >= num) return false;
    const MapPhysicsBody& entry = bodies[index];
    return (entry.m_flags & 3) && entry.m_id == body.value;
}

// The description of the body holds its shape and its mass properties until the joints are gone.
void HavokWorld::DestroyBody(MapBodyId body) {
    if (!IsBodyOf(m_bodies, m_body_num, body)) return;
    MonitorLock lock(m_monitor);
    MapBodyInfo info;
    reinterpret_cast<const HavokLibraryBodies*>(m_unknown010)->GetInfo(body, &info);
    reinterpret_cast<HavokLibraryWorld*>(this)->DestroyBodies(&body, 1, 0);
    for (;;) {
        const HavokJointId id = m_body_joints->GetFirst(body);
        if (id.value == 0x7fffffff) break;
        const HavokJointCommand command(0x15, id.value);
        HavokListenerInput input;
        input.world = this;
        if (m_listener) {
            m_listener->OnCommand(input, command);
        } else {
            reinterpret_cast<HavokLibraryWorld*>(this)->RemoveConstraints(&command.id, 1, 0);
        }
    }
}

void HavokWorld::RemoveJoints(MapBodyId body) {
    const HavokWorld* world = this;
    if (!IsBodyOf(world->m_bodies, world->m_body_num, body)) return;
    MonitorLock lock(m_monitor);
    for (;;) {
        const HavokJointId id = m_body_joints->GetFirst(body);
        if (id.value == 0x7fffffff) break;
        const HavokJointCommand command(0x15, id.value);
        HavokListenerInput input;
        input.world = this;
        if (m_listener) {
            m_listener->OnCommand(input, command);
        } else {
            reinterpret_cast<HavokLibraryWorld*>(this)->RemoveConstraints(&command.id, 1, 0);
        }
    }
}

// Which of 64 groups collide with which, both ways.
void HavokGroupFilter::Enable(unsigned long long groups_a, unsigned long long groups_b) {
    for (int i = 0; i < 64; ++i) {
        const unsigned long long bit = 1ull << i;
        if (groups_a & bit) m_masks[i] |= groups_b;
        if (groups_b & bit) m_masks[i] |= groups_a;
    }
}

HavokMaterialId HavokWorld::FindMaterial(const char* name) const {
    HavokMaterialId result;
    std::unordered_map<std::string, unsigned short>::const_iterator it;
    it = m_material_names.find(name);
    result.value = it == m_material_names.end() ? 0xffff : it->second;
    return result;
}

HavokMotionPropertiesId HavokWorld::FindMotionProperties(const char* name) const {
    HavokMotionPropertiesId result;
    std::unordered_map<std::string, unsigned short>::const_iterator it;
    it = m_motion_properties_names.find(name);
    result.value = it == m_motion_properties_names.end() ? 0xffff : it->second;
    return result;
}

static const char* const g_trigger_materials[] = {  // 0x141494f20
    "TRIGGER_BROAD_PHASE",
    "TRIGGER_NARROW_PHASE",
    "TRIGGER_CONTACT_SOLVER",
};

HavokMaterialId HavokWorld::FindTriggerMaterial(int kind) const {
    HavokMaterialId result;
    if (kind >= 0 && kind <= 2) {
        std::unordered_map<std::string, unsigned short>::const_iterator it;
        it = m_material_names.find(g_trigger_materials[kind]);
        if (it == m_material_names.end()) {
            result.value = 0xffff;
        } else {
            result.value = it->second;
        }
    } else {
        result.value = 0xffff;
    }
    return result;
}

void HavokWorld::RemoveBody(MapBodyId body) {
    const HavokWorld* world = this;
    if (!IsBodyOf(world->m_bodies, world->m_body_num, body)) return;
    MonitorLock lock(m_monitor);
    if (IsBodyOf(m_bodies, m_body_num, body) && m_bodies[body.value & 0xffffff].m_unknown78 + 1 != 0) {
        reinterpret_cast<HavokLibraryWorld*>(this)->RemoveBodies(&body, 1, 0);
    }
    for (;;) {
        const HavokJointId id = m_body_joints->GetFirst(body);
        if (id.value == 0x7fffffff) break;
        const HavokJointCommand command(0x14, id.value);
        HavokListenerInput input;
        input.world = this;
        if (m_listener) {
            m_listener->OnCommand(input, command);
        } else {
            reinterpret_cast<HavokLibraryWorld*>(this)->RemoveConstraints(&command.id, 1, 0);
        }
    }
}

void HavokWorld::RemoveMaterial(const char* name) {
    std::unordered_map<std::string, unsigned short>::iterator it = m_material_names.find(name);
    if (it != m_material_names.end()) {
        MonitorLock lock(m_monitor);
        m_materials->Remove(it->second);
        m_material_names.erase(it);
    }
}

void HavokWorld::RemoveMotionProperties(const char* name) {
    std::unordered_map<std::string, unsigned short>::iterator it = m_motion_properties_names.find(name);
    if (it != m_motion_properties_names.end()) {
        MonitorLock lock(m_monitor);
        m_motion_properties->Remove(it->second);
        m_motion_properties_names.erase(it);
    }
}

void HavokWorld::RemoveReference() { sub_140ab7e60(this); }

void HavokWorld::QueueRemoveBody(MapBodyId body) {
    HavokBodyCommand command;
    command.world = this;
    command.body = body;
    Queue(7, command);
}

void HavokWorld::QueueMove(MapBodyId body, const MapVector4& position, const MapVector4& rotation, float seconds) {
    if (!body.IsValid() || !IsNumber(Load(position)) || !sub_140ad0440(rotation, 0.001f)) return;
    HavokBodyMoveCommand command;
    command.position = LoadRow(position);
    command.rotation = LoadRow(rotation);
    command.seconds = seconds;
    command.world = this;
    command.body = body;
    Queue(0x24, command);
}

void HavokWorld::QueueImpulse(MapBodyId body, const MapVector4& impulse, const MapVector4& position) {
    HavokBodyTwoVectorsCommand command;
    command.first = Load(impulse);
    if (!IsNumber(command.first)) return;
    command.second = Load(position);
    if (!IsNumber(command.second)) return;
    command.world = this;
    command.body = body;
    Queue(0x15, command);
}

// The copy in the list has its own references, taken by hand after the plain copy.
void HavokWorld::QueueAddConstraint(const HavokConstraintInfo& info, void* owner, unsigned int* id) {
    HavokConstraintCommand command;
    command.world = this;
    command.info = info;
    command.id = id;
    command.owner = owner;
    unsigned int* target = AllocCommand(sizeof(command) / 4 + 1);
    if (target) {
        target[0] = 0x1b << 16 | sizeof(command) / 4;
        memcpy(target + 1, &command, sizeof(command));
        sub_140ab7df0(info.data.object);
    }
}

void HavokWorld::QueueUnknown8560(MapBodyId body, int arg) {
    HavokBodyArgCommand command(this, body, arg);
    Queue(9, command);
}

// Works off the list, then the commands that did not fit, and gives the references back that they held.
void HavokWorld::ProcessCommands() {
    unsigned int i = 0;
    int released = 0;
    const unsigned int max = COMMAND_WORDS;
    const unsigned int num = m_command_words > max ? max : m_command_words;
    while (i < num) {
        const unsigned int* command = m_commands + i;
        if (*command == 0) break;
        i += sub_140303e00(this, command, &released);
    }
    m_command_words = 0;
    {
        MonitorLock lock(m_late_monitor);
        for (std::deque<unsigned int*>::iterator it = m_late_commands.begin(); it < m_late_commands.end(); ++it) {
            unsigned int* command = *it;
            sub_140303e00(this, command, &released);
            delete[] command;
        }
        m_late_commands.clear();
    }
    for (int num_released = released; num_released > 0; --num_released) sub_140ab7e60(this);
}

void HavokWorld::QueueUnknown86f0(MapBodyId body, int arg) {
    HavokBodyArgCommand command(this, body, arg);
    Queue(8, command);
}

void HavokWorld::QueueUnknown8740() { Queue(0x2a, this); }

void HavokWorld::QueueProxyVelocity(void* proxy, const MapVector4& velocity) {
    HavokProxyVectorCommand command;
    command.vector = _mm_loadu_ps(reinterpret_cast<const float*>(&velocity));
    if (!IsNumber(command.vector)) return;
    command.proxy = proxy;
    Queue(0x22, command);
}

void HavokWorld::QueueVelocity(MapBodyId body, const MapVector4& velocity) {
    HavokBodyVectorCommand command;
    command.vector = _mm_loadu_ps(reinterpret_cast<const float*>(&velocity));
    if (!IsNumber(command.vector)) return;
    command.world = this;
    command.body = body;
    Queue(0x10, command);
}

void HavokWorld::QueueUserData(MapBodyId body, unsigned short key, void* data) {
    HavokBodyDataCommand command;
    command.world = this;
    command.body = body;
    command.key = key;
    command.data = data;
    Queue(0x28, command);
}

void HavokWorld::QueueUnknown8870(MapBodyId body, int value) {
    HavokBodyCommand command;
    command.world = this;
    command.body = body;
    command.unknown0c = value;
    Queue(0x16, command);
}

void HavokWorld::QueueVelocities(MapBodyId body, const MapVector4& linear, const MapVector4& angular) {
    HavokBodyTwoVectorsCommand command;
    command.first = Load(linear);
    if (!IsNumber(command.first)) return;
    command.second = Load(angular);
    if (!IsNumber(command.second)) return;
    command.world = this;
    command.body = body;
    Queue(0x11, command);
}

void HavokWorld::QueueProxyMove(void* proxy, const MapVector4& target, float seconds) {
    HavokProxyMoveCommand command;
    command.vector = _mm_loadu_ps(reinterpret_cast<const float*>(&target));
    if (!IsNumber(command.vector) || !(seconds > 0.0f)) return;
    command.proxy = proxy;
    command.seconds = seconds;
    Queue(0x21, command);
}

void HavokWorld::QueueUnknown89a0(MapBodyId body, const MapVector4& value) {
    HavokBodyVectorCommand command;
    command.vector = _mm_loadu_ps(reinterpret_cast<const float*>(&value));
    if (!IsNumber(command.vector)) return;
    command.world = this;
    command.body = body;
    Queue(0xf, command);
}

void HavokWorld::QueueUnknown8a00(MapBodyId body, float value) {
    HavokBodyFloatCommand command;
    command.world = this;
    command.body = body;
    command.value = value;
    Queue(0x27, command);
}

void HavokWorld::QueueMotionType(MapBodyId body, int type) {
    HavokBodyCommand command;
    command.world = this;
    command.body = body;
    command.unknown0c = type;
    Queue(0x17, command);
}

void HavokWorld::QueueProxyPosition(void* proxy, const MapVector4& position) {
    HavokProxyVectorCommand command;
    command.vector = _mm_loadu_ps(reinterpret_cast<const float*>(&position));
    if (!IsNumber(command.vector)) return;
    command.proxy = proxy;
    Queue(0x1f, command);
}

void HavokWorld::QueueUnknown8ad0(MapBodyId body, const MapVector4& value) {
    HavokBodyVectorCommand command;
    command.vector = _mm_loadu_ps(reinterpret_cast<const float*>(&value));
    if (!IsNumber(command.vector)) return;
    command.world = this;
    command.body = body;
    Queue(0xb, command);
}

void HavokWorld::QueueUnknown8b30(MapBodyId body, unsigned char value) {
    HavokBodyByteCommand command;
    command.world = this;
    command.body = body;
    command.value = value;
    Queue(0x18, command);
}

void HavokWorld::QueueRotation(MapBodyId body, const MapVector4* rotation) {
    if (!sub_140ad18d0(rotation)) return;
    HavokBodyRowsCommand<3> command;
    command.rows[0] = LoadRow(rotation[0]);
    command.rows[1] = LoadRow(rotation[1]);
    command.rows[2] = LoadRow(rotation[2]);
    command.world = this;
    command.body = body;
    Queue(0xc, command);
}

void HavokWorld::QueueTransform(MapBodyId body, const MapVector4* transform) {
    if (!sub_140ace750(transform)) return;
    HavokBodyRowsCommand<4> command;
    command.rows[0] = LoadRow(transform[0]);
    command.rows[1] = LoadRow(transform[1]);
    command.rows[2] = LoadRow(transform[2]);
    command.rows[3] = LoadRow(transform[3]);
    command.world = this;
    command.body = body;
    Queue(0xe, command);
}

void HavokWorld::QueueTransformAndVelocities(MapBodyId body, const MapVector4* transform, const MapVector4& linear,
                                             const MapVector4& angular) {
    if (!sub_140ace750(transform)) return;
    HavokBodyTransformCommand command;
    command.linear = LoadRow(linear);
    if (!IsNumber(command.linear)) return;
    command.angular = LoadRow(angular);
    if (!IsNumber(command.angular)) return;
    command.rows[0] = LoadRow(transform[0]);
    command.rows[1] = LoadRow(transform[1]);
    command.rows[2] = LoadRow(transform[2]);
    command.rows[3] = LoadRow(transform[3]);
    command.world = this;
    command.body = body;
    Queue(0x12, command);
}

// Keeps the shape alive until the command has run.
void HavokWorld::QueueReleaseShape(void* shape) {
    HavokShapeCommand command;
    command.world = this;
    command.shape = shape;
    unsigned int* target = AllocCommand(sizeof(command) / 4 + 1);
    if (target) {
        *target = 0x29 << 16 | sizeof(command) / 4;
        *reinterpret_cast<HavokShapeCommand*>(target + 1) = command;
        sub_140ab7df0(shape);
    }
}

void HavokWorld::SetOwnedObject(int arg, HavokOwnedObject* object) {
    if (m_owned_object != object) {
        if (m_owned_object) {
            m_objects->Remove(m_owned_object);
            delete m_owned_object;
            m_owned_object = nullptr;
        }
        if (object) {
            m_objects->Add(arg, object, 1);
            m_owned_object = object;
        }
    }
}

void HavokWorld::Step(float dt) {
    ProcessCommands();
    if (m_steps) {
        Simulate(dt);
        RunTasks();
    }
    ProcessCommands();
}

void HavokWorld::Step(float dt, float max_dt) {
    ProcessCommands();
    if (m_steps) {
        Simulate(dt < max_dt ? dt : max_dt);
        RunTasks();
    }
    ProcessCommands();
}

void HavokWorld::RunTasks() {
    sub_140c80680(this, g_1415852b0 ? g_1415852b0->m_tasks : nullptr);
    FinishThreads();
}

}  // namespace XG
