#pragma once
#include <string>
#include <vector>
#include "Game/Battle/CharacterFileTable.h"
#include "Game/System/UserLog/Subscriber.h"

namespace XG {
namespace Game {
namespace Common {
namespace Message {
struct MsgData;
}
}
namespace System {
namespace UserLog {

class RichPresenceServer : public Singleton<RichPresenceServer>, public Subscriber {
public:
    virtual ~RichPresenceServer() {}
};

namespace Detail {

class RichPresenceServer : public UserLog::RichPresenceServer {
public:
    RichPresenceServer() : m_file_table(1), m_unkd8(0) {}
    virtual ~RichPresenceServer() {
        Battle::ReleaseCharacterFiles(&m_file_table);
    }

    virtual void OnLog(const Record& record);

    static void Create();
    static void Destroy();

private:
    void LoadMessages(const Common::Message::MsgData* msg);
    void SetLevelPresence(unsigned int level);
    void SetPresence(int id);

    Battle::CharacterFileTable m_file_table;  // +0xb8..+0xd7
    int m_unkd8;                              // +0xd8
    std::vector<std::string> m_messages;      // +0xe0..+0xf7
};

}  // namespace Detail
}  // namespace UserLog
}  // namespace System
}  // namespace Game
}  // namespace XG
