#include "Game/Quest/Cate/QuestLobbyEventCategory.h"
#include "XG/Heap.h"

void sub_1406a3b90();
void sub_1406a3f20();

namespace XG {
namespace Game {

// GUESS: names. The obfuscated resistance-point counter.
void AddResistancePoints(unsigned int points);  // sub_1402a8e10
unsigned int GetResistancePoints();             // 0x1402a8e70

namespace Quest {

// GUESS: name. Scoped reference to the save data, as in LobbyMenu.
struct LobbyEventSaveReference {
    LobbyEventSaveReference() { sub_1406a3b90(); }
    ~LobbyEventSaveReference() { sub_1406a3f20(); }
};

// GUESS: names. The event-rate record looked up in the save data.
struct LobbyEventRate {
    unsigned char m_unknown00[0x10];
    float m_rate10;
};
struct LobbyEventPosition {
    unsigned char m_unknown00[0x10];
};
struct LobbyEventKey {
    LobbyEventKey();                                       // sub_14071ae50
    LobbyEventRate* Find(LobbyEventPosition* position);    // sub_140723db0

    unsigned char m_unknown00[0xe8];
};
struct LobbyEventSave {
    int Contains(LobbyEventKey* key);  // sub_14072f600
};
extern LobbyEventSave* g_14158d110;

// GUESS: names. The reward summary the result screen shows.
struct LobbyEventResult {
    unsigned char m_unknown00[0x20];
    unsigned int m_gained20;
    unsigned int m_before24;
};
LobbyEventResult* GetLobbyEventResult();  // sub_14023fcd0

struct LobbyEventQuestData {
    unsigned char m_unknown00[0xa4];
    int m_points0a4;
};

struct LobbyEventView {
    virtual void vf00() = 0;
    virtual void vf01() = 0;
    virtual void vf02() = 0;
    virtual void vf03() = 0;
    virtual void vf04() = 0;
    virtual void vf05() = 0;
    virtual void vf06() = 0;
    virtual void vf07() = 0;
    virtual void vf08() = 0;
    virtual void vf09() = 0;
    virtual void vf10() = 0;
    virtual void vf11() = 0;
    virtual void vf12() = 0;
    virtual void vf13() = 0;
    virtual void vf14() = 0;
    virtual void vf15() = 0;
    virtual void vf16() = 0;
    virtual void vf17() = 0;
    virtual void vf18() = 0;
    virtual void vf19() = 0;
    virtual void vf20() = 0;
    virtual void vf21() = 0;
    virtual void vf22() = 0;
    virtual void vf23() = 0;
    virtual void vf24() = 0;
    virtual void vf25() = 0;
    virtual void vf26() = 0;
    virtual void vf27() = 0;
    virtual void vf28() = 0;
    virtual void vf29() = 0;
    virtual void vf30() = 0;
    virtual void vf31() = 0;
    virtual void vf32() = 0;
    virtual void vf33() = 0;
    virtual void vf34() = 0;
    virtual void vf35() = 0;
    virtual void vf36() = 0;
    virtual void vf37() = 0;
    virtual void vf38() = 0;
    virtual void vf39() = 0;
    virtual void vf40() = 0;
    virtual void vf41() = 0;
    virtual void vf42() = 0;
    virtual void vf43() = 0;
    virtual void vf44() = 0;
    virtual void vf45() = 0;
    virtual void vf46() = 0;
    virtual void vf47() = 0;
    virtual void vf48() = 0;
    virtual void vf49() = 0;
    virtual void vf50() = 0;
    virtual void vf51() = 0;
    virtual void vf52() = 0;
    virtual void vf53() = 0;
    virtual void vf54() = 0;
    virtual void vf55() = 0;
    virtual void vf56() = 0;
    virtual void vf57() = 0;
    virtual void vf58() = 0;
    virtual void vf59() = 0;
    virtual void vf60() = 0;
    virtual void vf61() = 0;
    virtual void vf62() = 0;
    virtual void vf63() = 0;
    virtual void vf64() = 0;
    virtual void vf65() = 0;
    virtual void vf66() = 0;
    virtual void vf67() = 0;
    virtual void vf68() = 0;
    virtual void vf69() = 0;
    virtual void vf70() = 0;
    virtual void vf71() = 0;
    virtual void vf72() = 0;
    virtual void vf73() = 0;
    virtual void vf74() = 0;
    virtual void vf75() = 0;
    virtual void vf76() = 0;
    virtual void vf77() = 0;
    virtual void vf78() = 0;
    virtual void vf79() = 0;
    virtual void vf80() = 0;
    virtual void vf81() = 0;
    virtual void vf82() = 0;
    virtual void vf83() = 0;
    virtual void vf84() = 0;
    virtual void vf85() = 0;
    virtual void* GetOwner() = 0;  // [86]
};

struct LobbyEventServer {
    void SendReward(void* owner, unsigned int points);  // sub_140807ea0
    void Commit();                                      // sub_140808060
};

struct LobbyEventMap {
    LobbyEventView* GetView();  // sub_1407e3290
};

struct LobbyEventQuestSystem {
    LobbyEventQuestData* GetQuestData();  // sub_14080dbc0
    int IsSubjugation() const { return (m_flagsC8 >> 4) & 1; }

    unsigned char m_unknown000[0xc8];
    unsigned long long m_flagsC8;
    unsigned char m_unknown0d0[0x938 - 0xd0];
    LobbyEventServer* m_server938;
    unsigned char m_unknown940[0x960 - 0x940];
    LobbyEventMap* m_map960;
};
extern LobbyEventQuestSystem* g_1415681b8;
extern void* g_1415681c0;

namespace Cate {

QuestLobbyEventCategory::QuestLobbyEventCategory(int type) : QuestCateInterface(type) {
}

int QuestLobbyEventCategory::vf15() {
    LobbyEventQuestSystem* quest = g_1415681b8;
    if (quest == nullptr) {
        return 1;
    }
    LobbyEventServer* server = quest->m_server938;
    if (server == nullptr || g_1415681c0 == nullptr || quest->m_map960 == nullptr) {
        return 1;
    }
    LobbyEventView* view = quest->m_map960->GetView();
    if (view == nullptr) {
        return 1;
    }
    LobbyEventQuestData* data = quest->GetQuestData();
    if (data == nullptr) {
        return 1;
    }
    LobbyEventSaveReference save;
    LobbyEventKey key;
    float rate = 1.0f;
    if (g_14158d110->Contains(&key)) {
        LobbyEventPosition position;
        rate = key.Find(&position)->m_rate10;
    }
    unsigned int points = quest->IsSubjugation()
                              ? static_cast<unsigned int>(static_cast<float>(data->m_points0a4) * rate)
                              : 0;
    AddResistancePoints(points);
    server->SendReward(view->GetOwner(), points);
    server->Commit();
    LobbyEventResult* result = GetLobbyEventResult();
    result->m_gained20 = points;
    result->m_before24 = GetResistancePoints() - points;
    return 1;
}

}  // namespace Cate
}  // namespace Quest
}  // namespace Game
}  // namespace XG
