#include "Game/Lobby/ILobbyNpc.h"

#include <string>

#include "Game/Common/FileSystemAccess.h"

namespace std {
extern template void basic_string<char>::reserve(size_t);  // 0x1402aec60
}

namespace XG {
namespace Game {
namespace Lobby {

namespace {
// GUESS: names. The beginning of LobbyScriptData, as far as the loader reads it.
struct LobbyScriptFileName {
    int m_id00;
    unsigned char m_unk04[0x24];
    std::string m_folder28;
    std::string m_name48;
};
}  // namespace

CLobbyScriptFileLoader::CLobbyScriptFileLoader(const void* script, const void* arg2) : m_unk58(arg2) {
    const LobbyScriptFileName* name = static_cast<const LobbyScriptFileName*>(script);
    m_path08 = name->m_folder28 + "/" + name->m_name48;
    m_file50 = nullptr;
    m_unk48 = 0;
    m_id4c = name->m_id00;
    m_unk28.clear();
}

inline CLobbyScriptFileLoader::~CLobbyScriptFileLoader() {
    if (m_file50 != nullptr) {
        Common::ReleaseFile(m_file50);
        m_file50 = nullptr;
    }
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
