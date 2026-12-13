#include "Game/Quest/Cate/QuestSubjugationRaidCategory.h"
#include "XG/Heap.h"

void xv2p_DprintfPatched2(const char* format, ...);

namespace XG {
namespace Game {
namespace Quest {

// GUESS: names. Views of the objects the subjugation raid category touches.
struct RaidTarget {
    unsigned char m_unknown00[0x20];
    unsigned int m_defeatLimit20;
};

struct RaidCast {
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
    virtual long long GetId() = 0;  // [86]

    int GetIndex();  // sub_1407de420

    unsigned char m_unknown008[0x2f8 - 8];
    unsigned char m_flags2f8;
};

struct RaidMap {
    RaidCast* GetCast(int index);  // sub_1407e3530
    unsigned int GetCastCount();   // sub_1407e35b0
};

struct RaidServer {
    RaidTarget* GetTarget();                     // 0x140022660
    void Finish();                               // sub_140807d80
    void SendDefeat(long long id, unsigned int count);  // sub_140807fa0
    void Commit();                               // sub_140808060
};

struct RaidSession {
    int IsActive();   // sub_1408064f0
    int IsOffline();  // sub_140806580
};

struct RaidFlags {
    void Set(int flag);  // sub_14081a630
};

struct RaidQuestSystem {
    unsigned char m_unknown000[0x930];
    RaidSession* m_session930;
    RaidServer* m_server938;
    unsigned char m_unknown940[0x950 - 0x940];
    RaidFlags* m_flags950;
    unsigned char m_unknown958[0x960 - 0x958];
    RaidMap* m_map960;
};
extern RaidQuestSystem* g_1415681b8;

struct RaidDefeatRecord {
    unsigned char m_unknown00[0x3c];
    unsigned short m_defeats3c;
};
struct RaidDefeatTable {
    int Contains(int index);           // sub_1407f9e80
    RaidDefeatRecord* Get(int index);  // sub_1407f9d20
};
extern RaidDefeatTable* g_14157f958;

namespace Cate {

QuestSubjugationRaidCategory::QuestSubjugationRaidCategory(int type) : QuestCateInterface(type) {
}

void QuestSubjugationRaidCategory::vf02() {
    RaidQuestSystem* quest = g_1415681b8;
    if (quest == nullptr) {
        return;
    }
    RaidServer* server = quest->m_server938;
    if (server != nullptr && server->GetTarget() == nullptr) {
        server->Finish();
    }
}

void QuestSubjugationRaidCategory::vf14() {
    RaidQuestSystem* quest = g_1415681b8;
    if (quest == nullptr) {
        return;
    }
    if (quest->m_flags950 != nullptr) {
        quest->m_flags950->Set(8);
        quest = g_1415681b8;
    }
    if (quest == nullptr) {
        return;
    }
    RaidServer* server = quest->m_server938;
    if (server == nullptr || !quest->m_session930->IsActive()) {
        return;
    }
    if (quest->m_map960 != nullptr) {
        unsigned int count = quest->m_map960->GetCastCount();
        for (unsigned int i = 0; i < count; ++i) {
            Defeat& entry = m_defeats18[i];
            entry.m_active = 0;
            entry.m_id = -1;
            entry.m_count = 0;
            RaidCast* cast;
            if (quest->m_map960 != nullptr && (cast = quest->m_map960->GetCast(i)) != nullptr &&
                (cast->m_flags2f8 & 0x20)) {
                int index = cast->GetIndex();
                if (index >= 0) {
                    m_defeats18[index].m_id = -1;
                    m_defeats18[index].m_count = 0;
                    RaidQuestSystem* current = g_1415681b8;
                    RaidTarget* target;
                    RaidCast* owner;
                    if (current != nullptr && current->m_server938 != nullptr &&
                        (target = current->m_server938->GetTarget()) != nullptr && current->m_map960 != nullptr &&
                        (owner = current->m_map960->GetCast(index)) != nullptr) {
                        m_defeats18[index].m_active = 1;
                        m_defeats18[index].m_id = owner->GetId();
                        RaidDefeatTable* table = g_14157f958;
                        unsigned int defeats;
                        if (table->Contains(owner->GetIndex())) {
                            unsigned int limit = target->m_defeatLimit20;
                            unsigned int recorded = g_14157f958->Get(index)->m_defeats3c;
                            defeats = recorded < limit ? recorded : limit;
                            m_defeats18[index].m_count = defeats;
                        } else {
                            defeats = m_defeats18[index].m_count;
                        }
                        xv2p_DprintfPatched2("SubjugationRaidInfo:Defeat(Cast:%d)(Defeat:%d)", index, defeats);
                    }
                }
            }
            if (!quest->m_session930->IsOffline() && entry.m_active != 0) {
                server->SendDefeat(entry.m_id, entry.m_count);
            }
        }
    }
    if (!quest->m_session930->IsOffline()) {
        server->Commit();
    }
}

}  // namespace Cate
}  // namespace Quest
}  // namespace Game
}  // namespace XG
