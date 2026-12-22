#include "XG/Heap.h"
#include "Game/Menu/CQuestSort.h"
#include "Game/Battle/CharacterFileHandle.h"
#include "Game/Common/FileSystemAccess.h"
#include <cstring>

namespace XG { namespace Game { namespace Menu {

QuestSort* g_quest_sort_14158c5c0;

namespace {
template <class T>
inline void ClearList(std::vector<T>& list) {
    std::vector<T>().swap(list);
}
}  // namespace

void CQuestSort::Create() {
    if (g_quest_sort_14158c5c0) {
        delete g_quest_sort_14158c5c0;
        g_quest_sort_14158c5c0 = nullptr;
    }
    g_quest_sort_14158c5c0 = new (nullptr, -1, nullptr) CQuestSort;
}

void CQuestSort::Destroy() {
    if (g_quest_sort_14158c5c0) {
        delete g_quest_sort_14158c5c0;
        g_quest_sort_14158c5c0 = nullptr;
    }
}

QuestSort* CQuestSort::Get() {
    return g_quest_sort_14158c5c0;
}

int CQuestSort::IsCreated() {
    return g_quest_sort_14158c5c0 != nullptr;
}

void CQuestSort::Load() {
    Clear();
    m_file10 = Common::RequestFile("data/system/QuestSort.qsf", 0, 0x80);
    m_loading08 = 1;
}

int CQuestSort::IsLoading() const { return m_loading08; }

int CQuestSort::IsLoaded() const { return m_loaded0c; }

void CQuestSort::Setup() {
    if (m_loaded0c != 0) ReadFile();
}

void CQuestSort::Clear() {
    m_loading08 = 0;
    m_loaded0c = 0;
    if (m_file10) {
        Common::ReleaseFile(m_file10);
        m_file10 = nullptr;
    }
    ClearList(m_tpq_18);
    ClearList(m_tmq_30);
    ClearList(m_kind2_48);
    ClearList(m_kind3_60);
    ClearList(m_hlq_78);
    ClearList(m_rbq_90);
    ClearList(m_chq_a8);
    ClearList(m_tfb_c0);
    ClearList(m_osq_d8);
    ClearList(m_tpqEx1_f0);
    ClearList(m_tpqEx2_108);
    ClearList(m_tpqAdd_120);
    ClearList(m_tpqFm_138);
    ClearList(m_rbd_150);
    ClearList(m_rbs_168);
    ClearList(m_gbb_180);
    ClearList(m_evt_198);
    ClearList(m_tpqFuture_1b0);
    ClearList(m_kind18_1c8);
}

void CQuestSort::Update() {
    if (m_loading08 && m_file10->IsLoaded()) {
        ReadFile();
        m_loading08 = 0;
        m_loaded0c = 1;
    }
}

unsigned int CQuestSort::GetTpqNum() const {
    return static_cast<unsigned int>(m_tpq_18.size());
}

QuestSortEntry* CQuestSort::GetTpq(unsigned int index) const {
    return m_tpq_18[index];
}

unsigned int CQuestSort::GetTmqNum() const {
    return static_cast<unsigned int>(m_tmq_30.size());
}

QuestSortEntry* CQuestSort::GetTmq(unsigned int index) const {
    return m_tmq_30[index];
}

unsigned int CQuestSort::GetKind2Num(unsigned int group) const {
    return static_cast<unsigned int>(m_kind2_48[group].size());
}

QuestSortEntry* CQuestSort::GetKind2(unsigned int group, unsigned int index) const {
    return m_kind2_48[group][index];
}

unsigned int CQuestSort::GetKind3Num(unsigned int group) const {
    unsigned int count = static_cast<unsigned int>(m_kind3_60.size());
    if (group >= count) group = count - 1;
    return static_cast<unsigned int>(m_kind3_60[group].size());
}

QuestSortEntry* CQuestSort::GetKind3(unsigned int group, unsigned int index) const {
    unsigned int count = static_cast<unsigned int>(m_kind3_60.size());
    if (group >= count) group = count - 1;
    return m_kind3_60[group][index];
}

unsigned int CQuestSort::GetHlqNum() const {
    return static_cast<unsigned int>(m_hlq_78.size());
}

QuestSortEntry* CQuestSort::GetHlq(unsigned int index) const {
    return m_hlq_78[index];
}

unsigned int CQuestSort::GetRbqNum() const {
    return static_cast<unsigned int>(m_rbq_90.size());
}

QuestSortEntry* CQuestSort::GetRbq(unsigned int index) const {
    return m_rbq_90[index];
}

unsigned int CQuestSort::GetChqNum() const {
    return static_cast<unsigned int>(m_chq_a8.size());
}

QuestSortEntry* CQuestSort::GetChq(unsigned int index) const {
    return m_chq_a8[index];
}

unsigned int CQuestSort::GetTfbNum() const {
    return static_cast<unsigned int>(m_tfb_c0.size());
}

QuestSortEntry* CQuestSort::GetTfb(unsigned int index) const {
    return m_tfb_c0[index];
}

unsigned int CQuestSort::GetOsqNum() const {
    return static_cast<unsigned int>(m_osq_d8.size());
}

QuestSortEntry* CQuestSort::GetOsq(unsigned int index) const {
    return m_osq_d8[index];
}

unsigned int CQuestSort::GetTpqAddNum() const {
    return static_cast<unsigned int>(m_tpqAdd_120.size());
}

QuestSortEntry* CQuestSort::GetTpqAdd(unsigned int index) const {
    return m_tpqAdd_120[index];
}

unsigned int CQuestSort::GetRbdNum() const {
    return static_cast<unsigned int>(m_rbd_150.size());
}

QuestSortEntry* CQuestSort::GetRbd(unsigned int index) const {
    return m_rbd_150[index];
}

unsigned int CQuestSort::GetTpqFmNum() const {
    return static_cast<unsigned int>(m_tpqFm_138.size());
}

QuestSortEntry* CQuestSort::GetTpqFm(unsigned int index) const {
    return m_tpqFm_138[index];
}

unsigned int CQuestSort::FindTpqFm(const QuestSortEntry* entry) const {
    if (entry) {
        const List* list = &m_tpqFm_138;
        if (list) {
            for (std::size_t i = 0; i < list->size(); ++i) {
                if ((*list)[i] == entry) return static_cast<unsigned int>(i);
            }
        }
    }
    return 0;
}

unsigned int CQuestSort::GetRbsNum() const {
    return static_cast<unsigned int>(m_rbs_168.size());
}

QuestSortEntry* CQuestSort::GetRbs(unsigned int index) const {
    return m_rbs_168[index];
}

unsigned int CQuestSort::GetGbbNum() const {
    return static_cast<unsigned int>(m_gbb_180.size());
}

QuestSortEntry* CQuestSort::GetGbb(unsigned int index) const {
    return m_gbb_180[index];
}

unsigned int CQuestSort::GetEvtNum() const {
    return static_cast<unsigned int>(m_evt_198.size());
}

QuestSortEntry* CQuestSort::GetEvt(unsigned int index) const {
    return m_evt_198[index];
}

unsigned int CQuestSort::GetTpqFutureNum() const {
    return static_cast<unsigned int>(m_tpqFuture_1b0.size());
}

QuestSortEntry* CQuestSort::GetTpqFuture(unsigned int index) const {
    return m_tpqFuture_1b0[index];
}

unsigned int CQuestSort::GetKind18GroupNum() const {
    return static_cast<unsigned int>(m_kind18_1c8.size());
}

unsigned int CQuestSort::GetKind18Num(unsigned int group) const {
    return static_cast<unsigned int>(m_kind18_1c8[group].size());
}

QuestSortEntry* CQuestSort::GetKind18(unsigned int group, unsigned int index) const {
    return m_kind18_1c8[group][index];
}

const QuestSortSection* FindQuestSortSection(const QuestSortFile* file, const char* name) {
    for (unsigned int i = 0; i < file->section_count; ++i) {
        const QuestSortSection* section = file->Section(i);
        if (std::strcmp(section->Name(), name) == 0) return section;
    }
    return nullptr;
}

}}}
