#pragma once

namespace XG {
namespace Game {
namespace Quest {

// Members not worked out yet. GUESS: Update.
class QuestCommonTalk {
public:
    QuestCommonTalk();  // 0x1407b8040
    virtual ~QuestCommonTalk();
    void Update();  // 0x1407b8a90

private:
    unsigned char m_unknown08[0x21d0 - 8];
};

}  // namespace Quest
}  // namespace Game
}  // namespace XG
