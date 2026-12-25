#include "XG/Heap.h"
#include "Game/Quest/QuestInfomation.h"
#include "Game/Quest/QuestInfomationWindow.h"

namespace XG {
namespace Game {
namespace Quest {

// View of the quest, only what this file uses.
struct InfomationQuest {
    unsigned char m_unknown000[0xa28];
    QuestInfomationWindow* m_infomationa28;
};
extern InfomationQuest* g_1415681b8;

int IsInfomationReady() {
    QuestInfomationWindow* window = g_1415681b8->m_infomationa28;
    if (window) {
        return window->IsReady();
    }
    return 0;
}

void AddInfomation(int message, int cast, int without_speaker) {
    QuestInfomationWindow* window = g_1415681b8->m_infomationa28;
    if (window) {
        window->Add(!without_speaker, message, cast);
    }
}

void CloseInfomation() {
    QuestInfomationWindow* window = g_1415681b8->m_infomationa28;
    if (window) {
        window->Close();
    }
}

}  // namespace Quest
}  // namespace Game
}  // namespace XG
