#pragma once

namespace XG {
namespace Game {
namespace Quest {

// Members not worked out yet. GUESS: Update.
class QuestDialogueTalk {
public:
    QuestDialogueTalk();  // 0x1407bb4e0
    virtual ~QuestDialogueTalk();
    void Update();  // 0x1407bc720

private:
    unsigned char m_unknown08[0x78 - 8];
};

}  // namespace Quest
}  // namespace Game
}  // namespace XG
