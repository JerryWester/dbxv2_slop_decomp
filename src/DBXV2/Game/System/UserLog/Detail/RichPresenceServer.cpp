#include "Game/System/UserLog/RichPresenceServer.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace System {
namespace UserLog {
namespace Detail {

extern const char* sub_1402b9940();

void RichPresenceServer::Destroy() {
    UserLog::RichPresenceServer* inst = UserLog::RichPresenceServer::GetInstancePtr();
    if (inst != nullptr) {
        delete inst;
    }
}

void RichPresenceServer::Create() {
    if (UserLog::RichPresenceServer::GetInstancePtr() != nullptr) {
        return;
    }
    RichPresenceServer* inst = XG_NEW RichPresenceServer();
    if (inst == nullptr) {
        return;
    }
    inst->m_messages.resize(0x1d);
    std::string path("data/msg/system_message_");
    path += sub_1402b9940();
    path += ".msg";
    Battle::SetCharacterFile(&inst->m_file_table, 0, path.c_str(), 1, 0x80);
}

}  // namespace Detail
}  // namespace UserLog
}  // namespace System
}  // namespace Game
}  // namespace XG
