#include "Game/Event/System.h"
#include "Eva/EmDrawContext.h"

namespace XG {
namespace Game {
namespace Event {

System::System() : m_table(nullptr), m_table_size(0), m_phase(nullptr), m_flags(0) {
    m_unknown24 = -1;
    m_unknown28 = -1;
    m_request = -1;
}

void System::Request(int phase) {
    m_flags |= 1;
    m_request = phase;
}

void System::Update() {
    if (m_table != nullptr) {
        ChangePhase();
        if (m_phase != nullptr) {
            m_phase->Update();
        }
    }
}

void System::Clear() {
    if (m_phase != nullptr) {
        m_phase->Finish();
        if (m_phase != nullptr) {
            delete m_phase;
            m_phase = nullptr;
        }
    }
}

void System::SetTable(const Entry* table, int count) {
    m_table = table;
    m_table_size = count;
    Eva::EmDraw* draw = Eva::EmDraw::GetInstance();
    if (draw != nullptr) {
        Eva::EmGeDeviceContext* device = draw->GetGeDeviceContext(0);
        if (device != nullptr) {
            Eva::EmResBuffer* resources = device->GetResBuffer();
            if (resources != nullptr) {
                m_sizes.m_textures = resources->m_textures.m_capacity;
                m_sizes.m_vertex_buffers = resources->m_vertex_buffers.m_capacity;
                m_sizes.m_index_buffers = resources->m_index_buffers.m_capacity;
                m_sizes.m_canvases = resources->m_canvases.m_capacity;
                m_sizes.m_objects = resources->m_objects.m_capacity;
            }
        }
    }
}

}  // namespace Event
}  // namespace Game
}  // namespace XG
