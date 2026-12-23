// XG::HavokWorld: the game's side of the physics world. Most members put a command
// into a list that is worked off before the next step.
#include "XG/HavokWorld.h"

#include <intrin.h>
#include <stddef.h>
#include <string.h>

#include "XG/Heap.h"

__declspec(dllimport) void* operator new[](size_t size, const char* name, int line, const char* file);
#define HAVOK_NEW new (nullptr, -1, nullptr)

namespace XG {

// Bodies of the physics library; the names carry the address.
void sub_140ab7df0(void* object);  // adds a reference
void sub_140ab7e60(void* object);  // drops a reference
void sub_140ab94f0(const char** string);
void sub_140ab9540(const char** string, const char* const* source);
struct HavokLibraryWorld {
    MapBodyId CreateBody(const MapBodyInfo& info, int arg2, int arg3);      // 0x140c808d0
    MapConstraintId CreateConstraint(const MapConstraintInfo& info, int arg2);  // 0x140c82e80
};
void sub_140ca9570(void* object);
void sub_140303690(void* object, int arg2, int arg3, int arg4, int arg5);
void sub_140c80680(HavokWorld* world, void* tasks);

struct HavokMaterialTable {
    HavokMaterialId Add(const void* material);  // 0x140ca83d0
};
struct HavokMotionPropertiesTable {
    HavokMotionPropertiesId Add(const void* properties);  // 0x140caa070

    unsigned char m_unknown00[0x28];
    unsigned char* m_entries;  // +0x28, 0x40 bytes each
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
struct HavokShapeCommand {
    HavokWorld* world;
    void* shape;
};

template <class T>
__forceinline void HavokWorld::Queue(unsigned int kind, const T& body) {
    unsigned int* command = AllocCommand(sizeof(T) / 4 + 1);
    if (command) {
        *command = kind << 16 | sizeof(T) / 4;
        *reinterpret_cast<T*>(command + 1) = body;
    }
}

// Whether x, y and z are numbers.
static inline bool IsNumber(const __m128& v) { return (_mm_movemask_ps(_mm_cmpord_ps(v, v)) & 7) == 7; }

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
        if (g_1415852b8->IsRunning()) {
            if (!g_1415852b0->IsEmpty()) return;
            g_1415852b8->Wait();
        }
        g_1415852b0->Reset();
        g_1415852b8->Process(g_1415852b0);
    } else {
        g_1415852b0->Reset();
    }
}

void HavokWorld::RemoveReference() { sub_140ab7e60(this); }

void HavokWorld::QueueRemoveBody(MapBodyId body) {
    HavokBodyCommand command;
    command.world = this;
    command.body = body;
    Queue(7, command);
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
