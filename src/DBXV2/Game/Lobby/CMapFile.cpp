#include "XG/Heap.h"
#include "Game/Lobby/CMapFile.h"
#include "Game/Battle/CharacterFileHandle.h"
#include "Game/Common/FileSystemAccess.h"

namespace XG {
namespace Game {
namespace Lobby {

CMapFile::CMapFile(const char* path) : m_file(Common::RequestFile(path, 1, 128)) {}

CMapFile::~CMapFile() {
    Common::ReleaseFile(m_file);
}

int CMapFile::vf09() {
    if (m_file != nullptr) {
        return m_file->vf02() ? -7 : 0;
    }
    return 0;
}

const void* CMapFile::vf04() {
    return m_file != nullptr ? m_file->GetData() : nullptr;
}

const char* CMapFile::vf07() {
    return m_file != nullptr ? m_file->GetPathBuffer() : nullptr;
}

int CMapFile::vf06() {
    return m_file != nullptr ? m_file->GetSize() : 0;
}

int CMapFile::vf08() {
    const Battle::CharacterFileHandle* file = m_file;
    if (file != nullptr) {
        if (file->IsFailed()) {
            return 1;
        }
        return file->IsLoaded() ? 6 : 0;
    }
    return 0;
}

int CMapFile::vf10() {
    return m_file != nullptr ? m_file->IsLoaded() : 0;
}

MapFile* CMapFile::vf01(const char* path) {
    return XG_NEW CMapFile(path);
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
