// XG::Game::Battle::ResultStatsProc
#include "Game/Battle/ResultStatsProc.h"
#include "Game/Quest/QxdProc.h"
#include "Game/Quest/QuestVoice.h"
#include <cstddef>
#include "XG/Singleton.h"

namespace XG {
namespace Game {
namespace Battle {

// External battle/quest/save/network services (borrowed ABI views). GUESS: names.
struct ResultStatEntry {
    unsigned char m_pad00[0x1c];
    int m_condOffset1c;
    unsigned char m_pad20[0x4c];
};
static_assert(sizeof(ResultStatEntry) == 0x6c, "ResultStatEntry size");

struct ResultStatTable {
    unsigned char m_pad00[0x08];
    int m_count08;
    unsigned int m_offset0c;
};

struct ResultStatCond {
    int m_val00;
    int m_val04;
    int m_val08;
};

struct ResultBonusTableEntry {
    int m_val00;
    int m_key04;
    int m_sub08;
    unsigned int m_flags0c;
    int m_pad10;
};
static_assert(sizeof(ResultBonusTableEntry) == 0x14, "ResultBonusTableEntry size");

struct ResultBonusTable {
    unsigned char m_pad00[0x08];
    unsigned short m_count08;
    unsigned short m_pad0a;
    int m_offset0c;
};

struct ResultStatsData {
    unsigned char m_pad00[0x10];
    int m_damage10;                            // +0x10
    int m_damage14;                            // +0x14
    unsigned char m_pad18[0x40];
    int m_voiceId58;                           // +0x58
    int m_dropCount5c;                         // +0x5c
    unsigned char m_pad60[0x70];
    std::vector<ResultDropItem20> m_vecD0;     // +0xd0
    std::vector<ResultDropItem20> m_vecE8;     // +0xe8
    unsigned char m_pad100[0x18];
    std::vector<ResultDropEquip30> m_vec118;   // +0x118
    std::vector<ResultDropEquip30> m_vec130;   // +0x130
    std::vector<ResultDropItem20> m_vec148;    // +0x148
    std::vector<ResultDropItem20> m_vec160;    // +0x160
    std::vector<ResultDropItem20> m_vec178;    // +0x178
    std::vector<ResultDropItem20> m_vec190;    // +0x190
};

struct ResultStatsHolder {
    ResultBonusTable* Func231410();   // 0x140231410
    void Func231440(int arg);         // 0x140231440
    ResultStatsData* GetData();       // 0x140231450
    void* GetNetworkProc();           // 0x140231460
    void* Func231480();               // 0x140231480
    void Func231490(int arg);         // 0x140231490
    int* GetStatArray();              // 0x1402314b0
    void* Func2314C0();               // 0x1402314c0
    void Func2315B0();                // 0x1402315b0
    void* Func248F0();                // 0x1400248f0
    ResultStatTable* GetStatsTable(); // 0x14018b820
};

struct BattleTimer {
    float GetMaxTime();  // 0x14017aa90
    float GetCurTime();  // 0x14017aaa0
    unsigned char m_data[0x08];
};

struct BattleSlot7C {
    int GetId();  // 0x140092050
    unsigned char m_data[0x04];
};

struct BattleHud4A58 {
    void ShowToast(const wchar_t* msg);  // 0x1401b7340
};

struct BattleDropNotifyF3B8 {
    int GetId(int arg);  // 0x14019e530
    unsigned char m_data[0x04];
};

struct BattleDropNotifyD5E0 {
    void Notify(int arg1, int arg2, int arg3, int arg4, unsigned char arg5, unsigned char arg6);  // 0x1401a0a80
    unsigned char m_data[0x04];
};

class BattleMgr : public XG::Singleton<BattleMgr> {
public:
    ResultStatsHolder* GetResultStats() const { return m_resultStats4a88; }
    int IsGbbMode();  // 0x140086cb0
    unsigned char m_pad08[0x50];
    BattleTimer m_timer58;                // +0x58
    unsigned char m_pad60[0x1c];
    BattleSlot7C m_slot7c;                // +0x7c
    unsigned char m_pad80[0x49d8];
    BattleHud4A58* m_hud4a58;             // +0x4a58
    unsigned char m_pad4a60[0x28];
    ResultStatsHolder* m_resultStats4a88; // +0x4a88
    unsigned char m_pad4a90[0x8b50];
    BattleDropNotifyD5E0 m_notifyD5E0;    // +0xd5e0
    unsigned char m_padD5E4[0x1dd4];
    BattleDropNotifyF3B8 m_notifyF3B8;    // +0xf3b8
};
static_assert(offsetof(BattleMgr, m_timer58) == 0x58, "m_timer58");
static_assert(offsetof(BattleMgr, m_slot7c) == 0x7c, "m_slot7c");
static_assert(offsetof(BattleMgr, m_hud4a58) == 0x4a58, "m_hud4a58");
static_assert(offsetof(BattleMgr, m_resultStats4a88) == 0x4a88, "m_resultStats4a88");
static_assert(offsetof(BattleMgr, m_notifyD5E0) == 0xd5e0, "m_notifyD5E0");
static_assert(offsetof(BattleMgr, m_notifyF3B8) == 0xf3b8, "m_notifyF3B8");

struct QuestCastView {
#define XG_RSP_CV_SLOT(n) virtual void vf##n() = 0;
    XG_RSP_CV_SLOT(00) XG_RSP_CV_SLOT(01) XG_RSP_CV_SLOT(02) XG_RSP_CV_SLOT(03) XG_RSP_CV_SLOT(04)
    XG_RSP_CV_SLOT(05) XG_RSP_CV_SLOT(06) XG_RSP_CV_SLOT(07) XG_RSP_CV_SLOT(08) XG_RSP_CV_SLOT(09)
    XG_RSP_CV_SLOT(10) XG_RSP_CV_SLOT(11) XG_RSP_CV_SLOT(12) XG_RSP_CV_SLOT(13) XG_RSP_CV_SLOT(14)
    XG_RSP_CV_SLOT(15) XG_RSP_CV_SLOT(16) XG_RSP_CV_SLOT(17) XG_RSP_CV_SLOT(18) XG_RSP_CV_SLOT(19)
    XG_RSP_CV_SLOT(20) XG_RSP_CV_SLOT(21) XG_RSP_CV_SLOT(22) XG_RSP_CV_SLOT(23) XG_RSP_CV_SLOT(24)
    XG_RSP_CV_SLOT(25) XG_RSP_CV_SLOT(26) XG_RSP_CV_SLOT(27) XG_RSP_CV_SLOT(28) XG_RSP_CV_SLOT(29)
    XG_RSP_CV_SLOT(30) XG_RSP_CV_SLOT(31) XG_RSP_CV_SLOT(32) XG_RSP_CV_SLOT(33) XG_RSP_CV_SLOT(34)
    XG_RSP_CV_SLOT(35) XG_RSP_CV_SLOT(36) XG_RSP_CV_SLOT(37) XG_RSP_CV_SLOT(38) XG_RSP_CV_SLOT(39)
    XG_RSP_CV_SLOT(40) XG_RSP_CV_SLOT(41) XG_RSP_CV_SLOT(42) XG_RSP_CV_SLOT(43) XG_RSP_CV_SLOT(44)
    XG_RSP_CV_SLOT(45) XG_RSP_CV_SLOT(46) XG_RSP_CV_SLOT(47) XG_RSP_CV_SLOT(48) XG_RSP_CV_SLOT(49)
    XG_RSP_CV_SLOT(50) XG_RSP_CV_SLOT(51) XG_RSP_CV_SLOT(52) XG_RSP_CV_SLOT(53) XG_RSP_CV_SLOT(54)
    XG_RSP_CV_SLOT(55) XG_RSP_CV_SLOT(56) XG_RSP_CV_SLOT(57) XG_RSP_CV_SLOT(58) XG_RSP_CV_SLOT(59)
    XG_RSP_CV_SLOT(60) XG_RSP_CV_SLOT(61) XG_RSP_CV_SLOT(62) XG_RSP_CV_SLOT(63) XG_RSP_CV_SLOT(64)
    XG_RSP_CV_SLOT(65) XG_RSP_CV_SLOT(66) XG_RSP_CV_SLOT(67) XG_RSP_CV_SLOT(68) XG_RSP_CV_SLOT(69)
    XG_RSP_CV_SLOT(70) XG_RSP_CV_SLOT(71) XG_RSP_CV_SLOT(72) XG_RSP_CV_SLOT(73) XG_RSP_CV_SLOT(74)
    XG_RSP_CV_SLOT(75) XG_RSP_CV_SLOT(76) XG_RSP_CV_SLOT(77) XG_RSP_CV_SLOT(78) XG_RSP_CV_SLOT(79)
    virtual int vf80(int playerIndex) = 0;  // +0x280
    XG_RSP_CV_SLOT(81) XG_RSP_CV_SLOT(82) XG_RSP_CV_SLOT(83) XG_RSP_CV_SLOT(84)
    virtual int vf85() = 0;                 // +0x2a8
#undef XG_RSP_CV_SLOT

    int GetPlayerIndex();  // 0x1407de420
    int Func7DE8C0();      // 0x1407de8c0

    unsigned char m_pad08[0x2f0];
    unsigned char m_flags2f8;  // +0x2f8
};

struct QuestCastMgrView {
    QuestCastView* GetCast(int idx);  // 0x1407e2e30
    int GetCastCount();               // 0x1407e2eb0
    QuestCastView* GetPlayerCast();   // 0x1407e3290
};

struct QuestRngView {
    virtual void vf00() = 0;
    virtual void vf01() = 0;
    virtual void vf02() = 0;
    virtual unsigned int Next() = 0;  // +0x18
};

struct QxdDropTableItem {
    short m_unk00;
    short m_type02;
    short m_id04;
    short m_count06;
};

struct QxdDropEntry20 {
    int m_type00;
    int m_id04;
    int m_trigger08;
    int m_param0c;
    int m_cond10;
    int m_unk14;
    float m_rate18;
    int m_unk1c;
};
static_assert(sizeof(QxdDropEntry20) == 0x20, "QxdDropEntry20 size");

struct QxdEquipDropEntry14 {
    int m_category00;
    int m_id04;
    int m_trigger08;
    int m_param0c;
    float m_rate10;
};
static_assert(sizeof(QxdEquipDropEntry14) == 0x14, "QxdEquipDropEntry14 size");

struct QxdQuestExt : Quest::QxdQuest {
    int GetDropCountAC() const { return *reinterpret_cast<const int*>(reinterpret_cast<const char*>(this) + 0xa8); }
    int GetDropCountB4() const { return *reinterpret_cast<const int*>(reinterpret_cast<const char*>(this) + 0xb0); }
    const char* GetName() const { return reinterpret_cast<const char*>(this); }
};

struct QxdProcExt : Quest::QxdProc {
    QxdDropTableItem* RollSubTable(int id, float* rate, QuestRngView* rng);  // 0x140808830
};

struct QuestProgressView {
    int Func8064F0();  // 0x1408064f0
};

struct QuestSystemView {
    int Func80F4E0();  // 0x14080f4e0

    unsigned char m_pad00[0xa0];
    int m_questTypeA0;             // +0xa0
    int m_questIdA4;               // +0xa4
    unsigned char m_padA8[0x20];
    unsigned int m_flagsC8;        // +0xc8
    unsigned char m_padCC[0x0c];
    int m_flagsD8[64];             // +0xd8
    unsigned char m_pad1D8[0x208];
    int m_mode3E0;                 // +0x3e0
    unsigned char m_pad3E4[0x36c];
    QuestRngView* m_rngVptr750;    // +0x750
    QuestRngView* GetRng() { return reinterpret_cast<QuestRngView*>(&m_rngVptr750); }
    unsigned char m_pad758[0x1d0];
    QxdProcExt* m_qxdProc928;      // +0x928
    QuestProgressView* m_prog930;  // +0x930
    unsigned char m_pad938[0x10];
    Quest::QuestVoice* m_voice948; // +0x948
    unsigned char m_pad950[0x10];
    QuestCastMgrView* m_castMgr960;// +0x960
};

struct BattleMobDamage40 {
    int GetStatA();  // 0x14029e010
    int GetStatB();  // 0x14029e000
    unsigned char m_data[0x04];
};

struct BattleMobView {
    unsigned char m_pad00[0x40];
    BattleMobDamage40 m_dmg40;  // +0x40
    unsigned char m_pad44[0x2c4];
    float m_hp308;              // +0x308
    unsigned char m_pad30c[0x08];
    float m_maxHp314;           // +0x314
};
static_assert(offsetof(BattleMobView, m_dmg40) == 0x40, "m_dmg40");
static_assert(offsetof(BattleMobView, m_hp308) == 0x308, "m_hp308");
static_assert(offsetof(BattleMobView, m_maxHp314) == 0x314, "m_maxHp314");

struct SaveAccSubF4 {
    int Func7CE70();   // 0x14007ce70
    int Func43140();   // 0x140043140
    int Func431A0();   // 0x1400431a0
    int Func433D0();   // 0x1400433d0
    int Func17AAE0();  // 0x14017aae0
    int Func431E0();   // 0x1400431e0
};

struct SaveAccObj {
    SaveAccObj* GetSelf();  // 0x140020b50
    unsigned char m_pad00[0xf4];
    SaveAccSubF4 m_subF4;   // +0xf4
};

struct SaveBagView {
    int GetMaxCount(int type, int id);        // 0x14083b420
    int GetCount(int type, int id, int arg3); // 0x14083b450
    int HasItem(int id);                      // 0x14083bb40
};

struct SaveBagMgrView {
    SaveBagView* GetBag(int type);  // 0x14083b400
};

struct SaveEquipEntry {
    int IsInvalid();        // 0x1400ba720
    unsigned char m_pad00[0x04];
    int m_val04;            // +0x04
    int m_val08;            // +0x08
    int m_val0c;            // +0x0c
    int m_val10;            // +0x10
    int m_pad14;
    std::string m_str18;    // +0x18
};

struct SaveEquipCatView {
    SaveEquipEntry* GetEntry(int id);  // 0x14084c780
};

struct SaveEquipMgrView {
    SaveEquipCatView* GetCategory(int cat);  // 0x14084c8c0
};

struct SaveQuestRecordView {
    virtual void vf00() = 0;
    virtual void vf01() = 0;
    virtual void vf02() = 0;
    virtual int GetClearState() = 0;  // +0x18
};

struct SaveQuestMgrView {
    SaveQuestRecordView* GetQuestRecord(int type, int id);  // 0x140841b30
};

struct SaveDataMgrView {
    SaveAccObj* GetAccessory(int slot);         // 0x140828b40
    SaveBagMgrView* GetBagMgr();                // 0x140828bb0
    SaveQuestMgrView* GetQuestMgr(int slot);    // 0x140828c10
    SaveEquipMgrView* GetEquipMgr();            // 0x140828c50
};

struct BattleRecordInfo {
    int Func177250();                          // 0x140177250
    int Func177280(int a, int b, int c);       // 0x140177280
};

struct BattleRecordMgr {
    BattleRecordInfo* GetInfo(int id);  // 0x140177050
};

struct OnlineCampaignInfo {
    int m_val00;
    int m_expActive04;
    int m_scoreActive08;
    int m_zeniActive0c;
    float m_rate10;
};

struct OnlineCampaignPayload {
    OnlineCampaignPayload();                       // 0x14071ae50
    int IsValid();                                 // 0x140725930
    void GetCampaign(OnlineCampaignInfo* out);     // 0x140723ac0
    unsigned char m_data[0xd8];
};
static_assert(sizeof(OnlineCampaignPayload) == 0xd8, "OnlineCampaignPayload size");

struct OnlineSessionMgr {
    int FetchCampaign(OnlineCampaignPayload* out);  // 0x14072fc00
};

struct VoiceOptionMgr {
    virtual void vf00() = 0;
    virtual void vf01() = 0;
    virtual int vf02() = 0;  // +0x10
};

extern QuestSystemView* g_1415681b8;
extern SaveDataMgrView* g_141568310;
extern BattleRecordMgr* g_14157f0b8;
extern OnlineSessionMgr* g_14158d110;

int sub_140086cb0();
BattleMobView* sub_140814790(int mobId);
int sub_140814f90(int category);
const wchar_t* sub_140815750(int type, int id);
const wchar_t* sub_140815b00(int msgId);
const wchar_t* sub_140816b30(int a, int b);
int sub_1408171f0();
int sub_140817920();
int sub_140818df0(int flag);
void sub_1408564f0(int idx, int* outA, int* outB);
unsigned int sub_140856d00(int type, int id, int arg3);
unsigned int sub_1408590d0(int statIdx);
void sub_1401be840(wchar_t* buf, size_t count, const wchar_t* fmt, const wchar_t* arg);
VoiceOptionMgr* sub_140778840();
void sub_1406a3b90();
void sub_1406a3f20();

struct ResultStatsLock {
    ResultStatsLock() { sub_1406a3b90(); }
    ~ResultStatsLock() { sub_1406a3f20(); }
};

static __forceinline ResultStatCond* GetStatCond(int entryIndex) {
    ResultStatTable* tbl = ResultStatsProc::GetStatsTable();
    if (tbl != nullptr && tbl->m_count08 >= entryIndex && tbl->m_count08 > 0 && tbl->m_offset0c >= 0x20) {
        ResultStatEntry* entries =
            reinterpret_cast<ResultStatEntry*>(reinterpret_cast<char*>(tbl) + tbl->m_offset0c);
        if (entries != nullptr) {
            return reinterpret_cast<ResultStatCond*>(
                reinterpret_cast<char*>(tbl) + entries[entryIndex].m_condOffset1c);
        }
    }
    return nullptr;
}

static inline int HasDropItemInVectors(int type, int id) {
    SaveBagView* bag = g_141568310->GetBagMgr()->GetBag(type);
    if (bag != nullptr && bag->GetCount(type, id, 0) > 0) {
        return 1;
    }
    ResultStatsData* data = BattleMgr::GetInstancePtr()->GetResultStats()->GetData();
    for (std::vector<ResultDropItem20>::iterator it = data->m_vecD0.begin(); it != data->m_vecD0.end(); ++it) {
        if (it->m_type00 == type && it->m_id04 == id) {
            return 1;
        }
    }
    for (std::vector<ResultDropItem20>::iterator it = data->m_vecE8.begin(); it != data->m_vecE8.end(); ++it) {
        if (it->m_type00 == type && it->m_id04 == id) {
            return 1;
        }
    }
    return 0;
}

ResultStatsProc::ResultStatsProc() {}

int ResultStatsProc::CheckStatThreshold(int entryIndex, int value) {
    ResultStatCond* cond = GetStatCond(entryIndex);
    if (cond->m_val04 == 0) {
        if (value >= cond->m_val00) {
            return 1;
        }
    } else if (value <= cond->m_val00) {
        return 1;
    }
    return 0;
}


int ResultStatsProc::Check_cec0(int entryIndex) {
    return CheckStatThreshold(entryIndex, GetStatValue(0x44));
}

int ResultStatsProc::Check_cef0(int entryIndex) {
    ResultStatCond* cond = GetStatCond(entryIndex);
    return cond->m_val00 <= GetStatValue(0x21);
}

int ResultStatsProc::Check_cf60(int entryIndex) {
    ResultStatCond* cond = GetStatCond(entryIndex);
    return cond->m_val00 <= GetStatValue(0x29);
}

int ResultStatsProc::Check_cfd0(int entryIndex) {
    ResultStatCond* cond = GetStatCond(entryIndex);
    return cond->m_val00 <= GetStatValue(0x1c);
}

int ResultStatsProc::Check_d040(int entryIndex) {
    return CheckStatThreshold(entryIndex, GetStatValue(0x45));
}

int ResultStatsProc::Check_d070(int entryIndex) {
    return CheckStatThreshold(entryIndex, GetStatValue(0x17));
}

int ResultStatsProc::Check_d0a0(int entryIndex) {
    ResultStatCond* cond = GetStatCond(entryIndex);
    return cond->m_val00 <= GetStatValue(0x27);
}

int ResultStatsProc::Check_d110(int entryIndex) {
    (void)entryIndex;
    return GetStatValue(0x32) > 0;
}

int ResultStatsProc::Check_d130(int entryIndex) {
    ResultStatCond* cond = GetStatCond(entryIndex);
    QuestSystemView* qs = g_1415681b8;
    if (qs->m_castMgr960 != nullptr) {
        QuestCastView* player = qs->m_castMgr960->GetPlayerCast();
        if (player != nullptr && qs->m_castMgr960 != nullptr) {
            int idx = cond->m_val00;
            if (idx >= 0 && idx < qs->m_castMgr960->GetCastCount()) {
                QuestCastView* cast = qs->m_castMgr960->GetCast(idx);
                if (cast != nullptr && (cast->m_flags2f8 & 0x20) != 0) {
                    if (cast->vf80(player->GetPlayerIndex()) && cast->Func7DE8C0()) {
                        return 1;
                    }
                }
            }
        }
    }
    return 0;
}

int ResultStatsProc::Check_d230(int entryIndex) {
    ResultStatCond* cond = GetStatCond(entryIndex);
    BattleMobView* mob = sub_140814790(cond->m_val08);
    if (mob != nullptr) {
        int pct = static_cast<int>((mob->m_hp308 / mob->m_maxHp314) * 100.0f);
        if (cond->m_val04 == 0) {
            if (pct >= cond->m_val00) {
                return 1;
            }
        } else if (pct <= cond->m_val00) {
            return 1;
        }
    }
    return 0;
}

int ResultStatsProc::Check_d2c0(int entryIndex) {
    return CheckStatThreshold(entryIndex, GetStatValue(0x36));
}

int ResultStatsProc::Check_d2f0(int entryIndex) {
    ResultStatCond* cond = GetStatCond(entryIndex);
    return GetStatValue(0xe) == cond->m_val00;
}

int ResultStatsProc::Check_d360(int entryIndex) {
    return CheckStatThreshold(entryIndex, GetStatValue(0x2e));
}

int ResultStatsProc::Check_d390(int entryIndex) {
    ResultStatCond* cond = GetStatCond(entryIndex);
    return cond->m_val00 <= GetStatValue(0x2c);
}

int ResultStatsProc::Check_d400(int entryIndex) {
    ResultStatCond* cond = GetStatCond(entryIndex);
    return GetStatValue(0xf) == cond->m_val00;
}

int ResultStatsProc::Check_d470(int entryIndex) {
    (void)entryIndex;
    return GetStatValue(0x41) != 0;
}

int ResultStatsProc::Check_d490(int entryIndex) {
    return CheckStatThreshold(entryIndex, GetStatValue(0x52));
}

int ResultStatsProc::Check_d4c0(int entryIndex) {
    ResultStatCond* cond = GetStatCond(entryIndex);
    return cond->m_val00 <= GetStatValue(0x4);
}

int ResultStatsProc::Check_d530(int entryIndex) {
    ResultStatCond* cond = GetStatCond(entryIndex);
    return cond->m_val00 <= GetStatValue(0x2b);
}

int ResultStatsProc::Check_d5a0(int entryIndex) {
    ResultStatCond* cond = GetStatCond(entryIndex);
    return cond->m_val00 <= GetStatValue(0x57);
}

int ResultStatsProc::Check_d610(int entryIndex) {
    (void)entryIndex;
    return GetStatValue(0x55) != 0;
}

int ResultStatsProc::Check_d630(int entryIndex) {
    ResultStatCond* cond = GetStatCond(entryIndex);
    SaveAccObj* acc = g_141568310->GetAccessory(-1)->GetSelf();
    int val = 0;
    switch (cond->m_val00) {
    case 0:
        val = acc->m_subF4.Func7CE70();
        break;
    case 1:
        val = acc->m_subF4.Func43140();
        break;
    case 2:
        val = acc->m_subF4.Func431A0();
        break;
    case 3:
        val = acc->m_subF4.Func433D0();
        break;
    case 4:
        val = acc->m_subF4.Func17AAE0();
        break;
    case 5:
        val = acc->m_subF4.Func431E0();
        break;
    default:
        return 0;
    }
    if (val == cond->m_val04) {
        return 1;
    }
    return 0;
}

int ResultStatsProc::Check_d730(int entryIndex) {
    return CheckStatThreshold(entryIndex, GetStatValue(0x35));
}

int ResultStatsProc::Check_d760(int entryIndex) {
    return CheckStatThreshold(entryIndex, GetStatValue(0x34));
}

int ResultStatsProc::Check_d790(int entryIndex) {
    (void)entryIndex;
    return GetStatValue(0x7) != 0;
}

int ResultStatsProc::Check_d7b0(int entryIndex) {
    (void)entryIndex;
    return GetStatValue(0x2a) != 0;
}

int ResultStatsProc::Check_d7d0(int entryIndex) {
    return CheckStatThreshold(entryIndex, GetStatValue(0x2f));
}

int ResultStatsProc::Check_d800(int entryIndex) {
    (void)entryIndex;
    return GetStatValue(0x53) != 0;
}

int ResultStatsProc::Check_d820(int entryIndex) {
    return CheckStatThreshold(entryIndex, GetStatValue(0x4a));
}

int ResultStatsProc::Check_d850(int entryIndex) {
    return CheckStatThreshold(entryIndex, GetStatValue(0x46));
}

int ResultStatsProc::Check_d880(int entryIndex) {
    ResultStatCond* cond = GetStatCond(entryIndex);
    return cond->m_val00 <= GetStatValue(0x16);
}

int ResultStatsProc::Check_d8f0(int entryIndex) {
    ResultStatCond* cond = GetStatCond(entryIndex);
    return cond->m_val00 <= GetStatValue(0x14);
}

int ResultStatsProc::Check_d960(int entryIndex) {
    return CheckStatThreshold(entryIndex, GetStatValue(0x56));
}

int ResultStatsProc::Check_d990(int entryIndex) {
    int expected = GetStatCond(entryIndex)->m_val00;
    return expected == GetStatValue(0x39);
}

int ResultStatsProc::Check_da00(int entryIndex) {
    return CheckStatThreshold(entryIndex, GetStatValue(0xc));
}

int ResultStatsProc::Check_da30(int entryIndex) {
    ResultStatCond* cond = GetStatCond(entryIndex);
    return cond->m_val00 <= GetStatValue(0x26);
}

int ResultStatsProc::Check_daa0(int entryIndex) {
    return CheckStatThreshold(entryIndex, GetStatValue(0x47));
}

int ResultStatsProc::Check_dad0(int entryIndex) {
    return CheckStatThreshold(entryIndex, GetStatValue(0x42));
}

int ResultStatsProc::Check_db00(int entryIndex) {
    return CheckStatThreshold(entryIndex, GetStatValue(0x48));
}

int ResultStatsProc::Check_db30(int entryIndex) {
    (void)entryIndex;
    return GetStatValue(0xb) != 0;
}

int ResultStatsProc::Check_db50(int entryIndex) {
    (void)entryIndex;
    return GetStatValue(0x49) != 0;
}

int ResultStatsProc::Check_db70(int entryIndex) {
    (void)entryIndex;
    return GetStatValue(0x4b) != 0;
}

int ResultStatsProc::Check_db90(int entryIndex) {
    return CheckStatThreshold(entryIndex, GetStatValue(0xd));
}

int ResultStatsProc::Check_dbc0(int entryIndex) {
    ResultStatCond* cond = GetStatCond(entryIndex);
    return cond->m_val00 <= GetStatValue(0x1b);
}

int ResultStatsProc::Check_dc30(int entryIndex) {
    return CheckStatThreshold(entryIndex, GetStatValue(0x33));
}

int ResultStatsProc::Check_dc60(int entryIndex) {
    return CheckStatThreshold(entryIndex, GetStatValue(0x10));
}

int ResultStatsProc::Check_dc90(int entryIndex) {
    ResultStatCond* cond = GetStatCond(entryIndex);
    BattleMgr* bm = BattleMgr::GetInstancePtr();
    float maxTime = bm->m_timer58.GetMaxTime();
    float curTime = bm->m_timer58.GetCurTime();
    float elapsed = maxTime - curTime;
    int target = cond->m_val04;
    if (cond->m_val00 >= 0) {
        elapsed = (elapsed / maxTime) * 100.0f;
        target = cond->m_val00;
    }
    int val = static_cast<int>(elapsed);
    if (cond->m_val08 == 0) {
        if (val >= target) {
            return 1;
        }
    } else if (val <= target) {
        return 1;
    }
    return 0;
}

int ResultStatsProc::Check_dd50(int entryIndex) {
    return CheckStatThreshold(entryIndex, GetStatValue(0x4c));
}

int ResultStatsProc::Check_dd80(int entryIndex) {
    return CheckStatThreshold(entryIndex, GetStatValue(0x4d));
}

int ResultStatsProc::Check_ddb0(int entryIndex) {
    return CheckStatThreshold(entryIndex, GetStatValue(0x4e));
}

int ResultStatsProc::Check_dde0(int entryIndex) {
    return CheckStatThreshold(entryIndex, GetStatValue(0x51));
}

int ResultStatsProc::Check_de10(int entryIndex) {
    return CheckStatThreshold(entryIndex, GetStatValue(0x50));
}

int ResultStatsProc::Check_de40(int entryIndex) {
    return CheckStatThreshold(entryIndex, GetStatValue(0x4f));
}

int ResultStatsProc::Check_de70(int entryIndex) {
    ResultStatCond* cond = GetStatCond(entryIndex);
    return cond->m_val00 <= GetStatValue(0x13);
}

int ResultStatsProc::Check_dee0(int entryIndex) {
    ResultStatCond* cond = GetStatCond(entryIndex);
    return cond->m_val00 <= GetStatValue(0x12);
}

int ResultStatsProc::Check_df50(int entryIndex) {
    ResultStatCond* cond = GetStatCond(entryIndex);
    return cond->m_val00 <= GetStatValue(0x11);
}

int ResultStatsProc::Check_dfc0(int entryIndex) {
    ResultStatCond* cond = GetStatCond(entryIndex);
    return cond->m_val00 <= GetStatValue(0x5);
}

int ResultStatsProc::Check_e030(int entryIndex) {
    (void)entryIndex;
    return GetStatValue(0x8) != 0;
}

int ResultStatsProc::Check_e050(int entryIndex) {
    ResultStatCond* cond = GetStatCond(entryIndex);
    return cond->m_val00 <= GetStatValue(0x23);
}

int ResultStatsProc::Check_e0c0(int entryIndex) {
    ResultStatCond* cond = GetStatCond(entryIndex);
    return cond->m_val00 <= GetStatValue(0x1e);
}

int ResultStatsProc::Check_e130(int entryIndex) {
    ResultStatCond* cond = GetStatCond(entryIndex);
    return cond->m_val00 <= GetStatValue(0x6);
}

int ResultStatsProc::Check_e1a0(int entryIndex) {
    (void)entryIndex;
    return GetStatValue(0x9) != 0;
}

int ResultStatsProc::Check_e1c0(int entryIndex) {
    ResultStatCond* cond = GetStatCond(entryIndex);
    return cond->m_val00 <= GetStatValue(0x24);
}

int ResultStatsProc::Check_e230(int entryIndex) {
    ResultStatCond* cond = GetStatCond(entryIndex);
    return cond->m_val00 <= GetStatValue(0x1f);
}

int ResultStatsProc::Check_e2a0(int entryIndex) {
    (void)entryIndex;
    return GetStatValue(0x37) > 0;
}

int ResultStatsProc::Check_e2c0(int entryIndex) {
    ResultStatCond* cond = GetStatCond(entryIndex);
    return cond->m_val00 <= GetStatValue(0x28);
}

int ResultStatsProc::Check_e330(int entryIndex) {
    ResultStatCond* cond = GetStatCond(entryIndex);
    return cond->m_val00 <= GetStatValue(0x22);
}

int ResultStatsProc::Check_e3a0(int entryIndex) {
    ResultStatCond* cond = GetStatCond(entryIndex);
    return cond->m_val00 <= GetStatValue(0x1d);
}

int ResultStatsProc::Check_e410(int entryIndex) {
    return CheckStatThreshold(entryIndex, GetStatValue(0x64));
}

int ResultStatsProc::Check_e440(int entryIndex) {
    return CheckStatThreshold(entryIndex, GetStatValue(0x70));
}

int ResultStatsProc::Check_e470(int entryIndex) {
    return CheckStatThreshold(entryIndex, GetStatValue(0x6d));
}

int ResultStatsProc::Check_e4a0(int entryIndex) {
    return CheckStatThreshold(entryIndex, GetStatValue(0x63));
}

int ResultStatsProc::Check_e4d0(int entryIndex) {
    (void)entryIndex;
    return GetStatValue(0x74) != 0;
}

int ResultStatsProc::Check_e4f0(int entryIndex) {
    (void)entryIndex;
    return GetStatValue(0x73) != 0;
}

int ResultStatsProc::Check_e510(int entryIndex) {
    (void)entryIndex;
    return GetStatValue(0x72) != 0;
}

int ResultStatsProc::Check_e530(int entryIndex) {
    (void)entryIndex;
    return GetStatValue(0x66) != 0;
}

int ResultStatsProc::Check_e550(int entryIndex) {
    return CheckStatThreshold(entryIndex, GetStatValue(0x6f));
}

int ResultStatsProc::Check_e580(int entryIndex) {
    return CheckStatThreshold(entryIndex, GetStatValue(0x6c));
}

int ResultStatsProc::Check_e5b0(int entryIndex) {
    return CheckStatThreshold(entryIndex, GetStatValue(0x6b));
}

int ResultStatsProc::Check_e5e0(int entryIndex) {
    (void)entryIndex;
    return GetStatValue(0x68) != 0;
}

int ResultStatsProc::Check_e600(int entryIndex) {
    (void)entryIndex;
    return GetStatValue(0x71) != 0;
}

int ResultStatsProc::Check_e620(int entryIndex) {
    return CheckStatThreshold(entryIndex, GetStatValue(0x6e));
}

int ResultStatsProc::Check_e650(int entryIndex) {
    return CheckStatThreshold(entryIndex, GetStatValue(0x69));
}

int ResultStatsProc::Check_e680(int entryIndex) {
    return CheckStatThreshold(entryIndex, GetStatValue(0x6a));
}

int ResultStatsProc::Check_e6b0(int entryIndex) {
    return CheckStatThreshold(entryIndex, GetStatValue(0x65));
}

int ResultStatsProc::Check_e6e0(int entryIndex) {
    (void)entryIndex;
    return GetStatValue(0x67) != 0;
}

int ResultStatsProc::Check_e700(int entryIndex) {
    return CheckStatThreshold(entryIndex, GetStatValue(0x43));
}

int ResultStatsProc::Check_e730(int entryIndex) {
    return CheckStatThreshold(entryIndex, GetStatValue(0x54));
}

int ResultStatsProc::Check_e760(int entryIndex) {
    BattleMgr* bm = BattleMgr::GetInstancePtr();
    BattleRecordMgr* rec = g_14157f0b8;
    if (bm != nullptr && rec != nullptr) {
        BattleRecordInfo* info = rec->GetInfo(bm->m_slot7c.GetId());
        ResultStatCond* cond = GetStatCond(entryIndex);
        for (int i = 0; i < 4; ++i) {
            int a = -1;
            int b = -1;
            sub_1408564f0(i, &a, &b);
            if (b == cond->m_val04 && info->Func177250() > cond->m_val04) {
                return 1;
            }
        }
    }
    return 0;
}

int ResultStatsProc::Check_e850(int entryIndex) {
    BattleMgr* bm = BattleMgr::GetInstancePtr();
    BattleRecordMgr* rec = g_14157f0b8;
    if (bm != nullptr && rec != nullptr) {
        BattleRecordInfo* info = rec->GetInfo(bm->m_slot7c.GetId());
        ResultStatCond* cond = GetStatCond(entryIndex);
        int id = bm->m_slot7c.GetId();
        return cond->m_val08 <= info->Func177280(id, cond->m_val00, cond->m_val04);
    }
    return 0;
}

int ResultStatsProc::Check_e930(int entryIndex) {
    ResultStatCond* cond = GetStatCond(entryIndex);
    return cond->m_val00 <= GetStatValue(0x30);
}

int ResultStatsProc::Check_e9a0(int entryIndex) {
    ResultStatCond* cond = GetStatCond(entryIndex);
    return cond->m_val00 <= GetStatValue(0x5f);
}

int ResultStatsProc::Check_ea10(int entryIndex) {
    ResultStatCond* cond = GetStatCond(entryIndex);
    return cond->m_val00 <= GetStatValue(0x5d);
}

int ResultStatsProc::Check_ea80(int entryIndex) {
    ResultStatCond* cond = GetStatCond(entryIndex);
    return cond->m_val00 <= GetStatValue(0x60);
}

int ResultStatsProc::Check_eaf0(int entryIndex) {
    ResultStatCond* cond = GetStatCond(entryIndex);
    return cond->m_val00 <= GetStatValue(0x5e);
}

int ResultStatsProc::Check_eb60(int entryIndex) {
    ResultStatCond* cond = GetStatCond(entryIndex);
    return cond->m_val00 <= GetStatValue(0x58);
}

int ResultStatsProc::Check_ebd0(int entryIndex) {
    ResultStatCond* cond = GetStatCond(entryIndex);
    return cond->m_val00 <= GetStatValue(0x59);
}

int ResultStatsProc::Check_ec40(int entryIndex) {
    ResultStatCond* cond = GetStatCond(entryIndex);
    return cond->m_val00 <= GetStatValue(0x5c);
}

int ResultStatsProc::Check_ecb0(int entryIndex) {
    (void)entryIndex;
    return GetStatValue(0xa) != 0;
}

int ResultStatsProc::Check_ecd0(int entryIndex) {
    ResultStatCond* cond = GetStatCond(entryIndex);
    return cond->m_val00 <= GetStatValue(0x25);
}

int ResultStatsProc::Check_ed40(int entryIndex) {
    ResultStatCond* cond = GetStatCond(entryIndex);
    return cond->m_val00 <= GetStatValue(0x20);
}


int ResultStatsProc::AddDropItem(int type, int id, int count, int playerIdx) {
    SaveBagView* bag = g_141568310->GetBagMgr()->GetBag(type);
    int replaced = 0;
    if (type == 7) {
        if (bag != nullptr && bag->HasItem(id)) {
            int maxCount = bag->GetMaxCount(type, id);
            if (static_cast<int>(sub_140856d00(type, id, 1)) >= maxCount) {
                return 0;
            }
        }
        replaced = HasDropItemInVectors(7, id);
    } else if (type == 0x10) {
        if (sub_140856d00(type, id, 1) >= 1u) {
            return 0;
        }
    } else if (type == 0x11) {
        if (sub_140856d00(type, id, 1) >= 1u) {
            return 0;
        }
    }

    int finalType = replaced ? 6 : type;
    int finalId = replaced ? 0x1e : id;
    int finalCount = replaced ? 1 : count;

    int isGbb = 0;
    if (sub_140086cb0() && sub_140818df0(0x10)) {
        isGbb = 1;
    }

    ResultDropItem20 item;
    item.m_type00 = finalType;
    item.m_id04 = finalId;
    item.m_count08 = finalCount;
    item.m_playerIdx0c = playerIdx;
    item.m_flag10 = isGbb ? 1 : 0;

    ResultStatsData* data = BattleMgr::GetInstancePtr()->GetResultStats()->GetData();
    QuestSystemView* qs = g_1415681b8;
    unsigned long long alt = (static_cast<unsigned long long>(qs->m_flagsC8) >> 4) & 1;

    std::vector<ResultDropItem20>* vec = nullptr;
    switch (finalType) {
    case 0x10:
        vec = alt ? &data->m_vec160 : &data->m_vec148;
        break;
    case 0x11:
        vec = alt ? &data->m_vec190 : &data->m_vec178;
        break;
    default:
        vec = alt ? &data->m_vecE8 : &data->m_vecD0;
        break;
    }

    bool merged = false;
    for (std::vector<ResultDropItem20>::iterator it = vec->begin(); it != vec->end(); ++it) {
        if (it->m_type00 == finalType && it->m_id04 == finalId) {
            it->m_count08 += finalCount;
            merged = true;
            break;
        }
    }
    if (!merged) {
        vec->push_back(item);
    }

    if (isGbb) {
        int localPlayer = -1;
        if (qs->m_castMgr960 != nullptr) {
            QuestCastView* p = qs->m_castMgr960->GetPlayerCast();
            if (p != nullptr) {
                localPlayer = p->GetPlayerIndex();
            }
        }
        if (playerIdx == localPlayer) {
            BattleMgr::GetInstancePtr()->GetResultStats()->GetData()->m_dropCount5c += finalCount;
        }
        if (item.m_flag10 != 0) {
            int localPlayer2 = -1;
            if (qs->m_castMgr960 != nullptr) {
                QuestCastView* p = qs->m_castMgr960->GetPlayerCast();
                if (p != nullptr) {
                    localPlayer2 = p->GetPlayerIndex();
                }
            }
            if (playerIdx == localPlayer2) {
                const wchar_t* fmt = sub_140815b00(0xb);
                BattleHud4A58* hud = BattleMgr::GetInstancePtr()->m_hud4a58;
                if (hud != nullptr) {
                    wchar_t buf[0x100];
                    sub_1401be840(buf, 0x100, fmt, L"");
                    hud->ShowToast(buf);
                }
            }
            BattleMgr* bm = BattleMgr::GetInstancePtr();
            QuestSystemView* qs2 = g_1415681b8;
            BattleDropNotifyF3B8* f3b8 = &bm->m_notifyF3B8;
            BattleDropNotifyD5E0* d5e0 = &bm->m_notifyD5E0;
            if (f3b8 != nullptr && d5e0 != nullptr && qs2->m_castMgr960 != nullptr &&
                playerIdx >= 0 && playerIdx < qs2->m_castMgr960->GetCastCount()) {
                QuestCastView* cast = qs2->m_castMgr960->GetCast(playerIdx);
                if (cast != nullptr) {
                    int notifyId = f3b8->GetId(0x14);
                    int castVal = cast->vf85();
                    d5e0->Notify(castVal, notifyId, 7, 1, 0xff, 0xff);
                }
            }
            return 1;
        }
    } else {
        BattleMgr::GetInstancePtr()->GetResultStats()->GetData()->m_dropCount5c += finalCount;
    }

    const wchar_t* fmt = sub_140815b00(0);
    const wchar_t* name = sub_140815750(finalType, finalId);
    BattleHud4A58* hud = BattleMgr::GetInstancePtr()->m_hud4a58;
    if (hud != nullptr) {
        wchar_t buf[0x100];
        sub_1401be840(buf, 0x100, fmt, name);
        hud->ShowToast(buf);
    }
    return 1;
}

int ResultStatsProc::AddDropEquip(int category, int id) {
    SaveEquipEntry* entry = g_141568310->GetEquipMgr()->GetCategory(category)->GetEntry(id);
    if (!entry->IsInvalid()) {
        ResultDropEquip30 item;
        item.m_val00 = entry->m_val04;
        item.m_val04 = entry->m_val08;
        item.m_val08 = entry->m_val0c;
        item.m_val0c = entry->m_val10;
        item.m_str10 = entry->m_str18;

        std::vector<ResultDropEquip30>* vec = nullptr;
        if (((g_1415681b8->m_flagsC8 >> 4) & 1) == 0) {
            vec = &BattleMgr::GetInstancePtr()->GetResultStats()->GetData()->m_vec118;
        } else {
            vec = &BattleMgr::GetInstancePtr()->GetResultStats()->GetData()->m_vec130;
        }
        vec->push_back(item);

        BattleHud4A58* hud = BattleMgr::GetInstancePtr()->m_hud4a58;
        if (hud != nullptr) {
            const wchar_t* fmt = sub_140815b00(0);
            const wchar_t* name = sub_140816b30(item.m_val08, item.m_val04);
            wchar_t buf[0x100];
            sub_1401be840(buf, 0x100, fmt, name);
            hud->ShowToast(buf);
        }
    }
    return 1;
}

int ResultStatsProc::FindResultBonus(int* outVal, int arg1, int arg2) {
    ResultBonusTable* tbl = BattleMgr::GetInstancePtr()->GetResultStats()->Func231410();
    if (tbl != nullptr && tbl->m_count08 != 0) {
        size_t off = static_cast<size_t>(static_cast<long long>(tbl->m_offset0c));
        if (off >= sizeof(ResultBonusTableEntry)) {
            ResultBonusTableEntry* entries =
                reinterpret_cast<ResultBonusTableEntry*>(reinterpret_cast<char*>(tbl) + off);
        if (entries != nullptr) {
            int found = 0;
            for (int i = 0; i < tbl->m_count08; ++i) {
                ResultBonusTableEntry e = entries[i];
                if ((e.m_flags0c & 1) != 0 && e.m_key04 == arg1 && (e.m_sub08 == -1 || e.m_sub08 == arg2)) {
                    if (e.m_val00 <= -1) {
                        return 0;
                    }
                    *outVal = e.m_val00;
                    return 1;
                }
                if ((e.m_flags0c & 2) != 0 && e.m_key04 == arg1 && e.m_sub08 == arg2) {
                    return 0;
                }
                if (e.m_key04 == arg1 && e.m_flags0c == 0) {
                    *outVal = e.m_val00;
                    found = 1;
                }
            }
            return found;
            }
        }
    }
    return 0;
}

float ResultStatsProc::GetExpBonusRate() {
    BattleMgr* bm = BattleMgr::GetInstancePtr();
    if (bm == nullptr || !bm->IsGbbMode() || g_1415681b8 == nullptr || !sub_1408171f0() ||
        g_14158d110 == nullptr) {
        return 1.0f;
    }
    ResultStatsLock lock;
    OnlineCampaignPayload payload;
    if (g_14158d110->FetchCampaign(&payload) && payload.IsValid()) {
        OnlineCampaignInfo info;
        payload.GetCampaign(&info);
        if (info.m_expActive04 != 0) {
            return info.m_rate10;
        }
    }
    return 1.0f;
}

float ResultStatsProc::GetZeniBonusRate() {
    BattleMgr* bm = BattleMgr::GetInstancePtr();
    if (bm == nullptr || !bm->IsGbbMode() || g_1415681b8 == nullptr || !sub_1408171f0() ||
        g_14158d110 == nullptr) {
        return 1.0f;
    }
    ResultStatsLock lock;
    OnlineCampaignPayload payload;
    if (g_14158d110->FetchCampaign(&payload) && payload.IsValid()) {
        OnlineCampaignInfo info;
        payload.GetCampaign(&info);
        if (info.m_zeniActive0c != 0) {
            return info.m_rate10;
        }
    }
    return 1.0f;
}

float ResultStatsProc::GetScoreBonusRate() {
    BattleMgr* bm = BattleMgr::GetInstancePtr();
    if (bm == nullptr || !bm->IsGbbMode() || g_1415681b8 == nullptr || !sub_1408171f0() ||
        g_14158d110 == nullptr) {
        return 1.0f;
    }
    ResultStatsLock lock;
    OnlineCampaignPayload payload;
    if (g_14158d110->FetchCampaign(&payload) && payload.IsValid()) {
        OnlineCampaignInfo info;
        payload.GetCampaign(&info);
        if (info.m_scoreActive08 != 0) {
            return info.m_rate10;
        }
    }
    return 1.0f;
}

void ResultStatsProc::RollQuestDropType5(int param) {
    QuestSystemView* qs = g_1415681b8;
    int qtype = qs->m_questTypeA0;
    if (qtype >= 0x13) {
        qtype = 0x12;
    }
    QxdQuestExt* quest = static_cast<QxdQuestExt*>(qs->m_qxdProc928->FindQuest(qtype, qs->m_questIdA4));
    if (quest == nullptr) {
        return;
    }
    for (int i = 0; i < quest->GetDropCountAC(); ++i) {
        QxdDropEntry20* entry = &static_cast<QxdDropEntry20*>(quest->GetDataac())[i];
        unsigned int roll = qs->GetRng()->Next() % 100;
        if (entry->m_trigger08 == 5 && entry->m_param0c == param && static_cast<float>(static_cast<int>(roll)) < entry->m_rate18) {
            bool ok = true;
            switch (entry->m_cond10) {
            case 1: {
                SaveBagView* bag = g_141568310->GetBagMgr()->GetBag(entry->m_type00);
                if (bag == nullptr || bag->HasItem(entry->m_id04)) {
                    ok = false;
                }
                break;
            }
            case 3:
                if (!qs->Func80F4E0()) {
                    ok = false;
                }
                break;
            default:
                break;
            }
            if (ok) {
                int dropType = entry->m_type00;
                int dropId = entry->m_id04;
                if (dropType == 0xa) {
                    float scale = 1.0f;
                    QxdDropTableItem* sub = qs->m_qxdProc928->RollSubTable(dropId, &scale, qs->GetRng());
                    if (sub != nullptr) {
                        AddDropItem(sub->m_type02, sub->m_id04, sub->m_count06, -1);
                    }
                } else {
                    AddDropItem(dropType, dropId, 1, -1);
                }
            }
        }
    }
    for (int i = 0; i < quest->GetDropCountB4(); ++i) {
        QxdEquipDropEntry14* entry = &static_cast<QxdEquipDropEntry14*>(quest->GetDatab4())[i];
        unsigned int roll = qs->GetRng()->Next() % 100;
        if (entry->m_trigger08 == 5 && entry->m_param0c == param && static_cast<float>(static_cast<int>(roll)) < entry->m_rate10) {
            AddDropEquip(entry->m_category00, entry->m_id04);
        }
    }
}

void ResultStatsProc::RollQuestDropType4(int flagIdx) {
    QuestSystemView* qs = g_1415681b8;
    int qtype = qs->m_questTypeA0;
    if (qtype >= 0x13) {
        qtype = 0x12;
    }
    QxdQuestExt* quest = static_cast<QxdQuestExt*>(qs->m_qxdProc928->FindQuest(qtype, qs->m_questIdA4));
    if (quest == nullptr || static_cast<unsigned int>(flagIdx) > 0x3fu || qs->m_flagsD8[flagIdx] == 0) {
        return;
    }
    for (int i = 0; i < quest->GetDropCountAC(); ++i) {
        QxdDropEntry20* entry = &static_cast<QxdDropEntry20*>(quest->GetDataac())[i];
        unsigned int roll = qs->GetRng()->Next() % 100;
        if (entry->m_trigger08 == 4 && entry->m_param0c == flagIdx && static_cast<float>(static_cast<int>(roll)) < entry->m_rate18) {
            bool ok = true;
            switch (entry->m_cond10) {
            case 1: {
                SaveBagView* bag = g_141568310->GetBagMgr()->GetBag(entry->m_type00);
                if (bag == nullptr || bag->HasItem(entry->m_id04)) {
                    ok = false;
                }
                break;
            }
            case 3:
                if (!qs->Func80F4E0()) {
                    ok = false;
                }
                break;
            default:
                break;
            }
            if (ok) {
                int dropType = entry->m_type00;
                int dropId = entry->m_id04;
                if (dropType == 0xa) {
                    float scale = 1.0f;
                    QxdDropTableItem* sub = qs->m_qxdProc928->RollSubTable(dropId, &scale, qs->GetRng());
                    if (sub != nullptr) {
                        AddDropItem(sub->m_type02, sub->m_id04, sub->m_count06, -1);
                    }
                } else {
                    AddDropItem(dropType, dropId, 1, -1);
                }
            }
        }
    }
    for (int i = 0; i < quest->GetDropCountB4(); ++i) {
        QxdEquipDropEntry14* entry = &static_cast<QxdEquipDropEntry14*>(quest->GetDatab4())[i];
        if (entry->m_trigger08 == 4) {
            unsigned int roll = qs->GetRng()->Next() % 100;
            if (entry->m_param0c == flagIdx && static_cast<float>(static_cast<int>(roll)) < entry->m_rate10) {
                int cat = sub_140814f90(entry->m_category00);
                AddDropEquip(cat, entry->m_id04);
            }
        }
    }
}

void ResultStatsProc::Func23FCB0(int arg) {
    BattleMgr::GetInstancePtr()->GetResultStats()->Func231440(arg);
}

ResultStatsData* ResultStatsProc::GetResultData() {
    return BattleMgr::GetInstancePtr()->GetResultStats()->GetData();
}

void* ResultStatsProc::GetResultNetworkProc() {
    return BattleMgr::GetInstancePtr()->GetResultStats()->GetNetworkProc();
}

static __forceinline ResultStatsHolder* GetResultStatsSafe() {
    BattleMgr* bm = BattleMgr::GetInstancePtr();
    return bm != nullptr ? bm->GetResultStats() : nullptr;
}

void* ResultStatsProc::GetResultDataSafe() {
    ResultStatsHolder* h = GetResultStatsSafe();
    if (h != nullptr) {
        return h->Func248F0();
    }
    return nullptr;
}

void ResultStatsProc::Func23FD30(int arg) {
    BattleMgr::GetInstancePtr()->GetResultStats()->Func231490(arg);
}

int* ResultStatsProc::GetStatArray() {
    return BattleMgr::GetInstancePtr()->GetResultStats()->GetStatArray();
}

void* ResultStatsProc::Func23FD70() {
    return BattleMgr::GetInstancePtr()->GetResultStats()->Func2314C0();
}

ResultStatTable* ResultStatsProc::GetStatsTable() {
    return BattleMgr::GetInstancePtr()->GetResultStats()->GetStatsTable();
}

void* ResultStatsProc::Func23FDB0() {
    return BattleMgr::GetInstancePtr()->GetResultStats()->Func231480();
}

int ResultStatsProc::GetStatValue(int statId) {
    return BattleMgr::GetInstancePtr()->GetResultStats()->GetStatArray()[statId];
}

void ResultStatsProc::Func23FE00() {
    BattleMgr::GetInstancePtr()->m_resultStats4a88->Func2315B0();
}

static __forceinline int CanPlayResultVoiceImpl(int questType, int questId) {
    QuestSystemView* qs = g_1415681b8;
    SaveQuestMgrView* qmgr = g_141568310->GetQuestMgr(-1);
    SaveQuestRecordView* rec = qmgr->GetQuestRecord(questType, questId);
    int opt = sub_140778840()->vf02();
    int noProg = (qs->m_prog930->Func8064F0() == 0);
    if (sub_140818df0(0xc) || sub_140818df0(0xd) || sub_140817920()) {
        return 0;
    }
    if (rec != nullptr) {
        if (rec->GetClearState() == 1 || rec->GetClearState() == 2 || rec->GetClearState() == 3) {
            return 0;
        }
    }
    if (opt != 0 || noProg != 0) {
        return 1;
    }
    return 0;
}

int ResultStatsProc::CanPlayResultVoice(int questType, int questId) {
    return CanPlayResultVoiceImpl(questType, questId);
}

int ResultStatsProc::CheckArenaStat(unsigned int idx, unsigned int threshold) {
    if (!sub_140817920()) {
        return 0;
    }
    sub_1408590d0(3);
    switch (idx) {
    case 1: return sub_1408590d0(0) >= threshold;
    case 2: return sub_1408590d0(1) >= threshold;
    case 3: return sub_1408590d0(2) >= threshold;
    case 4: return sub_1408590d0(3) >= threshold;
    case 5: return sub_1408590d0(4) >= threshold;
    case 6: return sub_1408590d0(5) >= threshold;
    case 7: return sub_1408590d0(6) >= threshold;
    case 8: return sub_1408590d0(7) >= threshold;
    case 9: return sub_1408590d0(8) >= threshold;
    default: return 0;
    }
}

int ResultStatsProc::AddDropItemAlias(int type, int id, int count, int playerIdx) {
    return AddDropItem(type, id, count, playerIdx);
}

void ResultStatsProc::PlayResultVoice() {
    ResultStatsData* data = BattleMgr::GetInstancePtr()->GetResultStats()->GetData();
    QuestSystemView* qs = g_1415681b8;
    int qtype = qs->m_questTypeA0;
    if (qtype >= 0x13) {
        qtype = 0x12;
    }
    QxdQuestExt* quest = static_cast<QxdQuestExt*>(qs->m_qxdProc928->FindQuest(qtype, qs->m_questIdA4));
    if (quest == nullptr) {
        return;
    }
    std::string qname(quest->GetName());
    size_t pos = qname.find_last_of('_');
    std::string suffix = qname.substr(pos + 1);
    (void)suffix;

    int qid2 = qs->m_questIdA4;
    int qtype2 = qs->m_questTypeA0;
    if (qtype2 >= 0x13) {
        qtype2 = 0x12;
    }
    if (!CanPlayResultVoiceImpl(qtype2, qid2)) {
        int voiceId = data->m_voiceId58;
        if (voiceId >= 0) {
            QuestSystemView* qs2 = g_1415681b8;
            Quest::QuestVoice* voice = qs2->m_voice948;
            if (voice != nullptr) {
                switch (qs2->m_mode3E0) {
                case 1:
                    if (voiceId == 6) {
                        voiceId = 7;
                    }
                    break;
                default:
                    break;
                }
                voice->Play(0x145, voiceId, 0);
            }
        }
    }
}

void ResultStatsProc::AddMobDamageStats(int mobId) {
    if (!sub_140086cb0()) {
        return;
    }
    ResultStatsData* data = BattleMgr::GetInstancePtr()->GetResultStats()->GetData();
    if (g_1415681b8 != nullptr) {
        BattleMobView* mob = sub_140814790(mobId);
        if (mob != nullptr) {
            data->m_damage10 += mob->m_dmg40.GetStatA();
            data->m_damage14 += mob->m_dmg40.GetStatB();
        }
    }
}

void ResultStatsProc::StopResultVoice() {
    Quest::QuestVoice* voice = g_1415681b8->m_voice948;
    if (voice != nullptr) {
        voice->Stop(0x145);
    }
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
