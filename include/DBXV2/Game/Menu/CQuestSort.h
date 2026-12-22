#pragma once
#include "Game/Menu/QuestSort.h"
#include <cstddef>
#include <vector>

namespace XG { namespace Game {
namespace Battle { class CharacterFileHandle; }
namespace Menu {

// GUESS: names. data/system/QuestSort.qsf: a header followed by named
// sections. Offsets are relative to the address of the field holding them.
struct QuestSortSection {
    int name_offset;
    int unknown04;
    int data_offset;
    int unknown0c;
    const char* Name() const { return reinterpret_cast<const char*>(this) + name_offset; }
};
static_assert(sizeof(QuestSortSection) == 0x10, "sort section stride");
struct QuestSortFile {
    unsigned int magic;  // "#QSF"
    unsigned int size;
    unsigned int section_count;
    int section_offset;
    const QuestSortSection* Section(__int64 index) const {
        const int* base = &section_offset;
        const char* sections = reinterpret_cast<const char*>(base) + *base;
        return reinterpret_cast<const QuestSortSection*>(sections + index * sizeof(QuestSortSection));
    }
};
const QuestSortSection* FindQuestSortSection(const QuestSortFile* file, const char* name);  // 0x1405a8d70

// Quest order read from data/system/QuestSort.qsf. Member names follow the
// sections that Setup reads into them. Setup, GetTpqExNum, GetTpqEx and Find
// look quests up through the save data and stay external; Setup is only the guard.
class CQuestSort : public QuestSort {
public:
    typedef std::vector<QuestSortEntry*> List;

    CQuestSort() {
        m_loading08 = 0;
        m_loaded0c = 0;
        m_file10 = nullptr;
    }
    ~CQuestSort() override { Clear(); }

    // GUESS: names. The single instance and its accessors.
    static void Create();         // 0x1405a7060
    static void Destroy();        // 0x1405a83e0
    static QuestSort* Get();      // 0x1405a8930
    static int IsCreated();       // 0x1405a8d60

    void Load() override;
    int IsLoading() const override;
    int IsLoaded() const override;
    void Setup() override;
    void Clear() override;
    void Update() override;
    unsigned int GetTpqNum() const override;
    QuestSortEntry* GetTpq(unsigned int index) const override;
    unsigned int GetTmqNum() const override;
    QuestSortEntry* GetTmq(unsigned int index) const override;
    unsigned int GetKind2Num(unsigned int group) const override;
    QuestSortEntry* GetKind2(unsigned int group, unsigned int index) const override;
    unsigned int GetKind3Num(unsigned int group) const override;
    QuestSortEntry* GetKind3(unsigned int group, unsigned int index) const override;
    unsigned int GetHlqNum() const override;
    QuestSortEntry* GetHlq(unsigned int index) const override;
    unsigned int GetRbqNum() const override;
    QuestSortEntry* GetRbq(unsigned int index) const override;
    unsigned int GetChqNum() const override;
    QuestSortEntry* GetChq(unsigned int index) const override;
    unsigned int GetTfbNum() const override;
    QuestSortEntry* GetTfb(unsigned int index) const override;
    unsigned int GetOsqNum() const override;
    QuestSortEntry* GetOsq(unsigned int index) const override;
    unsigned int GetTpqExNum() const override;
    QuestSortEntry* GetTpqEx(unsigned int index) const override;
    unsigned int GetTpqAddNum() const override;
    QuestSortEntry* GetTpqAdd(unsigned int index) const override;
    unsigned int GetRbdNum() const override;
    QuestSortEntry* GetRbd(unsigned int index) const override;
    unsigned int GetTpqFmNum() const override;
    QuestSortEntry* GetTpqFm(unsigned int index) const override;
    unsigned int FindTpqFm(const QuestSortEntry* entry) const override;
    unsigned int GetRbsNum() const override;
    QuestSortEntry* GetRbs(unsigned int index) const override;
    unsigned int GetGbbNum() const override;
    QuestSortEntry* GetGbb(unsigned int index) const override;
    unsigned int GetEvtNum() const override;
    QuestSortEntry* GetEvt(unsigned int index) const override;
    unsigned int GetTpqFutureNum() const override;
    QuestSortEntry* GetTpqFuture(unsigned int index) const override;
    unsigned int GetKind18GroupNum() const override;
    unsigned int GetKind18Num(unsigned int group) const override;
    QuestSortEntry* GetKind18(unsigned int group, unsigned int index) const override;
    unsigned int Find(const QuestSortEntry* entry) const override;

private:
    void ReadFile();  // 0x1405a7240, external

    int m_loading08;
    int m_loaded0c;
    Battle::CharacterFileHandle* m_file10;
    List m_tpq_18;
    List m_tmq_30;
    std::vector<List> m_kind2_48;
    std::vector<List> m_kind3_60;
    List m_hlq_78;
    List m_rbq_90;
    List m_chq_a8;
    List m_tfb_c0;
    List m_osq_d8;
    List m_tpqEx1_f0;
    List m_tpqEx2_108;
    List m_tpqAdd_120;
    List m_tpqFm_138;
    List m_rbd_150;
    List m_rbs_168;
    List m_gbb_180;
    List m_evt_198;
    List m_tpqFuture_1b0;
    std::vector<List> m_kind18_1c8;
};
static_assert(sizeof(CQuestSort) == 0x1e0, "allocated size");

}}}
