#include "Game/Battle/MobTarget.h"
#include "Game/Battle/Mob.h"

namespace XG {
namespace Game {
namespace Battle {

// ---- One thing to aim at.

MobTargetEntry::MobTargetEntry()
    : m_kind00(-1), m_id04(-1), m_index08(-1), m_part0c(-1), m_mob10(nullptr), m_marker18(nullptr), m_object20(nullptr),
      m_point28(nullptr), m_used30(1) {}

void MobTargetEntry::Clear() { ClearInline(); }

void MobTargetEntry::SetPoint(MobPointSource* point, int part, int id, int index) { SetPointInline(point, part, id, index); }

void MobTargetEntry::SetMarker(MobLockOnTarget* marker, int id, int index) { SetMarkerInline(marker, id, index); }

void MobTargetEntry::SetMob(Mob* mob, int id, int enemy, int part) { SetMobInline(mob, id, enemy, part); }

void MobTargetEntry::SetObject(MobTargetObject* object, int id, int index) { SetObjectInline(object, id, index); }

Eva::EmVector MobTargetEntry::GetPos() const {
    Eva::EmVector pos = Eva::EmMathConst::vZero;
    switch (m_kind00) {
    case kEnemy:
        if (m_mob10 != nullptr && m_part0c >= 0) {
            int bone = m_mob10->m_sub1fd0.GetPartOf(m_mob10, m_part0c);
            pos = m_mob10->m_snapshot400.m_center30;
            if (bone >= 0) {
                m_mob10->m_body4d8->vf67(&pos, bone);
            }
            break;
        }
    case kAlly:
        if (m_mob10 != nullptr) {
            pos = m_mob10->m_snapshot400.m_center30;
        }
        break;
    case kMarker:
        if (m_marker18 != nullptr) {
            pos = m_marker18->m_posd0;
        }
        break;
    case kObject:
        if (m_object20 != nullptr) {
            pos = *m_object20->sub_1403d0e40();
        }
        break;
    case kPoint:
        if (m_point28 != nullptr) {
            pos = *m_point28->vf11();
        }
        break;
    }
    return pos;
}

// ---- The list of them.

MobTargetList::MobTargetList(int size) : m_entries00(size) {
    m_size18 = size;
    m_count1c = size;
}

__forceinline void MobTargetList::ResetInline() {
    if (m_entries00.empty()) {
        return;
    }
    unsigned __int64 size = m_entries00.size();
    for (unsigned __int64 i = 0; i < size; ++i) {
        m_entries00[i].ClearInline();
    }
    m_count1c = 0;
}

MobTargetList::~MobTargetList() {
    ResetInline();
    m_entries00.clear();
    m_size18 = 0;
    m_count1c = 0;
    std::vector<MobTargetEntry>().swap(m_entries00);
}

void MobTargetList::Reset() { ResetInline(); }

int MobTargetList::GetCount() const { return m_count1c; }

MobTargetEntry* MobTargetList::Get(int index) {
    if (index < m_count1c && index >= 0) {
        return &m_entries00.at(index);
    }
    return nullptr;
}

void MobTargetList::AddPoint(MobPointSource* point, int part, int index) {
    if (m_count1c < m_size18) {
        m_entries00.at(m_count1c).SetPointInline(point, part, m_count1c, index);
    } else {
        MobTargetEntry entry(MobTargetEntry::kInline);
        entry.SetPointInline(point, part, m_count1c, index);
        m_entries00.push_back(entry);
        ++m_size18;
    }
    ++m_count1c;
}

void MobTargetList::AddMarker(MobLockOnTarget* marker, int index) {
    if (m_count1c < m_size18) {
        m_entries00.at(m_count1c).SetMarkerInline(marker, m_count1c, index);
    } else {
        MobTargetEntry entry(MobTargetEntry::kInline);
        entry.SetMarkerInline(marker, m_count1c, index);
        m_entries00.push_back(entry);
        ++m_size18;
    }
    ++m_count1c;
}

void MobTargetList::AddMob(Mob* mob, int enemy, int part) {
    if (m_count1c < m_size18) {
        m_entries00.at(m_count1c).SetMobInline(mob, m_count1c, enemy, part);
    } else {
        MobTargetEntry entry(MobTargetEntry::kInline);
        entry.SetMobInline(mob, m_count1c, enemy, part);
        m_entries00.push_back(entry);
        ++m_size18;
    }
    ++m_count1c;
}

void MobTargetList::AddObject(MobTargetObject* object, int index) {
    if (m_count1c < m_size18) {
        m_entries00.at(m_count1c).SetObjectInline(object, m_count1c, index);
    } else {
        MobTargetEntry entry(MobTargetEntry::kInline);
        entry.SetObjectInline(object, m_count1c, index);
        m_entries00.push_back(entry);
        ++m_size18;
    }
    ++m_count1c;
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
