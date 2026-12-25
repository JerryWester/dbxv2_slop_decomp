// The game's own functions around the physics library: threads that take part
// in its work, commands that add and remove bodies, and the release of shapes.
// Names are GUESSES; the library stays opaque and is called by address.
#define NOMINMAX
#include <windows.h>
#include <xmmintrin.h>

#include <vector>

#include "Eva/EmMath.h"
#include "XG/HavokWorld.h"
#include "XG/MapNode.h"
#include "XG/Monitor.h"
#include "XG/Thread.h"

namespace XG {

struct HavokBodyArgCommand {
    HavokBodyArgCommand(HavokWorld* world, MapBodyId body, int arg);

    HavokWorld* world;
    MapBodyId body;
    int arg;
};
// What the list of commands keeps for the ones below; here the world is seen as in the map files.
struct PhysicsBodyCommand {
    MapPhysicsWorld* world;
    MapBodyId body;
    int arg;
};
struct PhysicsShapeCommand {
    MapPhysicsWorld* world;
    MapShape* shape;
};

void sub_140307ef0(MapPhysicsWorld* physics, MapBodyId body);  // HavokWorld::RemoveBody
void sub_140c819c0(MapPhysicsWorld* physics, const MapBodyId* body, int num, int arg4);
void sub_140c83240(MapPhysicsWorld* physics, MapBodyId body);

// 0x140309210
HavokBodyArgCommand::HavokBodyArgCommand(HavokWorld* world, MapBodyId body, int arg)
    : world(world), body(body), arg(arg) {}

// 0x140309230 The inverse of a matrix that only turns and moves.
void sub_140309230(Eva::EmMatrix* out, const Eva::EmMatrix* matrix) {
    Eva::EmVector position;
    position.x = matrix->m[3][0];
    position.y = matrix->m[3][1];
    position.z = matrix->m[3][2];
    position.w = matrix->m[3][3];
    const float m00 = matrix->m[0][0], m01 = matrix->m[0][1], m02 = matrix->m[0][2], m03 = matrix->m[0][3];
    const float m10 = matrix->m[1][0], m11 = matrix->m[1][1], m12 = matrix->m[1][2], m13 = matrix->m[1][3];
    const float m20 = matrix->m[2][0], m21 = matrix->m[2][1], m22 = matrix->m[2][2], m23 = matrix->m[2][3];
    out->m[0][0] = m00;
    out->m[0][1] = m10;
    out->m[0][2] = m20;
    out->m[0][3] = m03;
    out->m[1][0] = m01;
    out->m[1][1] = m11;
    out->m[1][2] = m21;
    out->m[1][3] = m13;
    out->m[2][0] = m02;
    out->m[2][1] = m12;
    out->m[2][2] = m22;
    out->m[2][3] = m23;
    out->r[3] = position.v;
    out->m[3][0] = -(m00 * position.x + m01 * position.y + m02 * position.z);
    out->m[3][1] = -(m10 * position.x + m11 * position.y + m12 * position.z);
    out->m[3][2] = -(m20 * position.x + m21 * position.y + m22 * position.z);
}

// 0x140309bb0
void RunBodyCommand9bb0(const PhysicsBodyCommand* command) {
    if (command->world->HasBody(command->body)) sub_140c83240(command->world, command->body);
}

// 0x140309bf0 Takes a body away for good, with or without its joints.
void RunDeleteBody(const PhysicsBodyCommand* command) {
    if (command->world->HasBody(command->body)) {
        if (command->arg) {
            sub_140303920(command->world, command->body);
        } else {
            sub_140c819c0(command->world, &command->body, 1, 0);
        }
    }
}

static inline bool IsSimulated(const MapPhysicsWorld* world, MapBodyId body) {
    return world->HasBody(body) && world->m_bodies[body.value & 0xffffff].m_unknown78 + 1 != 0;
}

// 0x140309c50 Takes a body out of the simulation, with or without its joints.
void RunRemoveBody(const PhysicsBodyCommand* command) {
    if (IsSimulated(command->world, command->body)) {
        if (command->arg) {
            sub_140307ef0(command->world, command->body);
        } else {
            sub_140c815a0(command->world, &command->body, 1, 0);
        }
    }
}

static inline void* FindShapeObject(const MapShapeTable* shapes, MapShape* shape) {
    void* key = shape;
    int index = shapes->m_map.FindKey(&key);
    return index <= shapes->m_map.m_last ? shapes->m_map.m_entries[index].value : nullptr;
}

static __forceinline void RemoveShape(MapShapeTable* shapes, MapShape* shape) {
    void* object = FindShapeObject(shapes, shape);
    shapes->Remove(shape);
    if (object) sub_140ab7e60(object);
}

// 0x140309cf0 Drops a reference to the object of a shape, then takes the shape out of the table.
void RunReleaseShape(const PhysicsShapeCommand* command) {
    void* object = FindShapeObject(command->world->m_shapes, command->shape);
    if (object) sub_140ab7e60(object);
    MapShapeTable* shapes = command->world->m_shapes;
    RemoveShape(shapes, command->shape);
}

// 0x14030ae00
void sub_14030ae00(MapShapeTable* shapes, MapShape* shape) { RemoveShape(shapes, shape); }

// 0x140309f50 How many worker threads to use: the processors but `spare`, 1 to 12.
int sub_140309f50(int spare) {
    SYSTEM_INFO info;
    GetSystemInfo(&info);
    int count = static_cast<int>(info.dwNumberOfProcessors) - spare;
    count = count > 1 ? count : 1;
    return count < 12 ? count : 12;
}

extern unsigned long g_1418873e4;  // TLS index

namespace Game {

struct PhysicsResult {
    PhysicsResult() {}
    int value;
};
struct PhysicsMemorySystem {
    virtual void vf00();
    virtual void vf01();
    virtual void vf02();
    virtual void EnterThread(void* memory, const char* name, int flags);  // [3]
    virtual void LeaveThread(void* memory, int flags);                    // [4]
};
struct PhysicsFrameInfo {
    PhysicsFrameInfo(int size, int temp_size);  // 0x140af1750
    int size;
    int temp_size;
};
typedef void (*PhysicsReport)(const char* text, void* user);

PhysicsMemorySystem* sub_140af1830();  // the memory system
void* sub_140af1890(void* heap, const PhysicsFrameInfo& info, int arg3, int arg4);
PhysicsResult sub_140af1ad0();
PhysicsResult sub_140ad1fd0();
PhysicsResult sub_140ad1f30(void* memory);
PhysicsResult sub_140ad1f80();
PhysicsResult sub_140ad1e00(void* memory, PhysicsReport report, void* user);
void sub_140309b90(const char* text, void* user);
extern void* g_1414dbff0;

struct PhysicsThreadMemory {
    unsigned char m_unknown00[0x80];
};
PhysicsThreadMemory g_141585700[64];
std::vector<unsigned long> g_141587780;  // the threads that take part; the first is the one that started the library
Monitor g_141587798;

// 0x140309db0 Ends the library.
void sub_140309db0() {
    if (g_141587780.size() == 0) return;
    sub_140ad1fd0();
    sub_140af1ad0();
    std::vector<unsigned long>().swap(g_141587780);
    g_141587780 = std::vector<unsigned long>();
}

// 0x140309e80 Called by a worker thread before it ends.
void sub_140309e80() {
    MonitorLock lock(g_141587798);
    void* memory = TlsGetValue(g_1418873e4);
    if (memory) {
        unsigned long id;
        ThreadGetID(id);
        for (unsigned int i = 1; i < g_141587780.size(); ++i) {
            if (g_141587780[i] == id) {
                g_141587780[i] = 0;
                sub_140ad1f80();
                sub_140af1830()->LeaveThread(memory, 3);
                break;
            }
        }
    }
}

// 0x14030a1b0 Starts the library; without a function for its messages it gets one that drops them.
void sub_14030a1b0(int temp_size, PhysicsReport report) {
    _MM_SET_FLUSH_ZERO_MODE(_MM_FLUSH_ZERO_ON);
    if (g_141587780.size() > 0) return;
    void* memory = sub_140af1890(g_1414dbff0, PhysicsFrameInfo(temp_size, 0x8000), 0, 5);
    if (!report) {
        sub_140ad1e00(memory, sub_140309b90, nullptr);
    } else {
        sub_140ad1e00(memory, report, nullptr);
    }
    g_141587780.reserve(64);
    unsigned long id;
    ThreadGetID(id);
    g_141587780.push_back(id);
}

// 0x14030a2b0 Called by a worker thread when it starts.
void sub_14030a2b0() {
    _MM_SET_FLUSH_ZERO_MODE(_MM_FLUSH_ZERO_ON);
    MonitorLock lock(g_141587798);
    if (TlsGetValue(g_1418873e4)) return;
    if (g_141587780.size() == 0) return;
    unsigned long id;
    ThreadGetID(id);
    unsigned int slot = 0;
    const unsigned int num = static_cast<unsigned int>(g_141587780.size());
    for (unsigned int i = 0; i < num; ++i) {
        if (g_141587780[i] == id) return;
        if (slot == 0 && g_141587780[i] == 0) slot = i;
    }
    if (slot) {
        g_141587780[slot] = id;
    } else {
        slot = num;
        g_141587780.push_back(id);
    }
    PhysicsMemorySystem* system = sub_140af1830();
    system->EnterThread(&g_141585700[slot], "subThread", 3);
    sub_140ad1f30(&g_141585700[slot]);
}

}  // namespace Game
}  // namespace XG
