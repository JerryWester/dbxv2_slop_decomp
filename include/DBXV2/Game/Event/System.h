#pragma once
#include "Game/Event/IPhase.h"
#include "XG/Heap.h"
#include "XG/Singleton.h"

namespace XG {
namespace Game {
namespace Event {

// Runs the event phases one after the other. RTTI: Event::System derives from
// Singleton<System> (vtables 0x140fdb990 and 0x140fdb980, instance
// dat_1415681f8). GUESS: member and method names.
class System : public Singleton<System> {
public:
    // Entry of the phase table (0x140fd9010 and following).
    struct Entry {
        IPhase* (*m_create)(int mode);
        int m_mode;
    };
    // Capacities of the drawing context's release queues when the table was set.
    struct QueueSizes {
        QueueSizes() : m_textures(0), m_vertex_buffers(0), m_index_buffers(0), m_canvases(0), m_objects(0) {}

        unsigned int m_textures;
        unsigned int m_vertex_buffers;
        unsigned int m_index_buffers;
        unsigned int m_canvases;
        unsigned int m_objects;
    };

    System();
    virtual ~System() {
        if (m_phase != nullptr) {
            m_phase->Finish();
            if (m_phase != nullptr) {
                delete m_phase;
                m_phase = nullptr;
            }
        }
    }

    void Request(int phase);                        // 0x1403afa30
    void Update();                                  // 0x1403afa40
    void Clear();                                   // 0x1403afa70
    void SetTable(const Entry* table, int count);   // 0x1403afab0

private:
    void ChangePhase();  // 0x1403afb70: reaches the save system, not written

    const Entry* m_table;     // +0x08
    int m_table_size;         // +0x10
    IPhase* m_phase;          // +0x18
    int m_flags;              // +0x20, bit 0: a phase was requested
    int m_unknown24;          // +0x24, -1
    int m_unknown28;          // +0x28, -1
    int m_request;            // +0x2c, requested phase or -1
    QueueSizes m_sizes;       // +0x30
};

}  // namespace Event
}  // namespace Game
}  // namespace XG
