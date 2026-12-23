#include "Game/LobbyPreload.h"

#include "Game/Common/FileSystemAccess.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {

void LobbyPreload::Create() {
    if (s_instance) {
        delete s_instance;
        s_instance = nullptr;
    }
    s_instance = XG_NEW LobbyPreload();
}

void LobbyPreload::Destroy() {
    if (s_instance) {
        delete s_instance;
        s_instance = nullptr;
    }
}

LobbyPreload* LobbyPreload::GetInstance() {
    return s_instance;
}

void LobbyPreload::ReleaseFiles() {
    for (size_t i = 0; i < m_files.size(); ++i) {
        if (m_files[i]) {
            Common::ReleaseFile(m_files[i]);
            m_files[i] = nullptr;
        }
    }
    std::vector<Battle::CharacterFileHandle*>().swap(m_files);
}

}  // namespace Game
}  // namespace XG
