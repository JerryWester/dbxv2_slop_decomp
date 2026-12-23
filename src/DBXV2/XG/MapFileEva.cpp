// XG::MapFileEva: a map file read through the Eva file system.
#include "XG/Heap.h"
#include "XG/MapFileEva.h"

#include "Eva/IEmFileSystem.h"

namespace XG {

MapFileEva::MapFileEva(const char* path, int flag) {
    unsigned int flags = flag ? 0x5001 : 0x4001;
    m_file = Eva::IEmFileSystem::GetInstance()->Load(path, flags);
    if (m_file) m_path = path;
}

MapFile* MapFileEva::vf01(const char* path) { return new (nullptr, -1, nullptr) MapFileEva(path, 0); }

int MapFileEva::vf06() {
    if (!m_file) return 0;
    return m_file->vf30();
}

const char* MapFileEva::vf07() {
    if (!m_file) return m_path.c_str();
    return m_file->vf38();
}

int MapFileEva::vf08() {
    if (!m_file) return 0;
    return m_file->GetStatus();
}

int MapFileEva::vf09() {
    if (!m_file) return 0;
    return m_file->GetError();
}

int MapFileEva::vf10() {
    if (!m_file) {
        const char* path = m_path.c_str();
        m_file = Eva::IEmFileSystem::GetInstance()->Load(path, 0x4001);
        if (m_file) m_path = std::string();
        return 0;
    }
    return m_file->IsComplete() ? 1 : 0;
}

}  // namespace XG
