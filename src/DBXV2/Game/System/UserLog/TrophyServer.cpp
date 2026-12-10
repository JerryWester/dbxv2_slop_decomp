#include "Game/System/UserLog/TrophyServer.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace System {
namespace UserLog {

namespace Detail {

struct TrophyGroupTable {
    const int* indices;
    int count;
};

typedef TrophyMonitor* (*MonitorFactoryFunc)();

extern MonitorFactoryFunc g_monitor_factories[60];

static const int kGroup0[] = {
    0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 16, 21, 22, 23, 24, 39
};
static const int kGroup1[] = { 15, 16 };
static const int kGroup2[] = { 17 };
static const int kGroup3[] = {
    0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 18, 19, 20
};
static const int kGroup7[] = { 35, 36 };
static const int kGroup11[] = { 17 };
static const int kGroup12[] = {
    25, 26, 27, 28, 29, 30, 32, 33, 34, 42, 43, 44, 48, 49, 50, 54, 55
};
static const int kGroup13[] = { 31, 37 };
static const int kGroup14[] = { 38 };
static const int kGroup15[] = { 47 };
static const int kGroup16[] = { 46 };
static const int kGroup17[] = { 45 };
static const int kGroup18[] = { 40 };
static const int kGroup19[] = { 41 };
static const int kGroup20[] = { 37 };
static const int kGroup21[] = { 35, 36 };
static const int kGroup22[] = { 51, 52, 53, 57, 58 };
static const int kGroup23[] = { 56 };
static const int kGroup24[] = { 59 };
static const int kGroup25[] = {
    0, 1, 2, 3, 4, 12, 13, 14, 15, 19, 20, 23, 25, 26,
    31, 33, 36, 37, 39, 40, 42, 43, 51, 52, 53, 57
};

static const TrophyGroupTable kTrophyGroups[26] = {
    { kGroup0,  21 },
    { kGroup1,   2 },
    { kGroup2,   1 },
    { kGroup3,  15 },
    { nullptr,   0 },
    { nullptr,   0 },
    { nullptr,   0 },
    { kGroup7,   2 },
    { nullptr,   0 },
    { nullptr,   0 },
    { nullptr,   0 },
    { kGroup11,  1 },
    { kGroup12, 17 },
    { kGroup13,  2 },
    { kGroup14,  1 },
    { kGroup15,  1 },
    { kGroup16,  1 },
    { kGroup17,  1 },
    { kGroup18,  1 },
    { kGroup19,  1 },
    { kGroup20,  1 },
    { kGroup21,  2 },
    { kGroup22,  5 },
    { kGroup23,  1 },
    { kGroup24,  1 },
    { kGroup25, 26 },
};

struct SaveManager;
struct SaveSlot;
struct SaveProgress;

extern SaveManager* g_save_manager;
SaveSlot* GetSaveSlot(SaveManager* mgr, int index);
SaveProgress* GetSaveProgress(SaveSlot* slot);
int IsSaveDisabled(int mode);
int HasPendingFlagA(SaveProgress* progress);
void SetPendingFlagA(SaveProgress* progress, int value);
int HasPendingFlagB(SaveProgress* progress);
void SetPendingFlagB(SaveProgress* progress, int value);

int TrophyFilter::operator()(const Record& record) const {
    if (!category.Check(record.category)) {
        return 0;
    }
    if (!action.Check(record.action)) {
        return 0;
    }
    if (!label.Check(record.label)) {
        return 0;
    }
    return 1;
}

inline void TrophyServer::SetupMonitors() {
    m_monitors.clear();
    m_monitors.reserve(60);
    for (int i = 0; i < 60; ++i) {
        m_monitors.push_back(g_monitor_factories[i]());
    }
}

void TrophyServer::Reset() {
    for (int i = 0; i < 60; ++i) {
        m_monitors[i]->ResetMonitor();
    }
}

void TrophyServer::OnLog(const Record& record) {
    for (unsigned int i = 0; i < m_monitors.size(); ++i) {
        TrophyMonitor* mon = m_monitors[i];
        if (mon != nullptr && mon->m_flags.test(0) && !mon->m_flags.test(2)) {
            if (mon->m_filter(record)) {
                if (mon->OnLog(record)) {
                    mon->m_flags.set(1);
                    mon->OnTriggered(record);
                }
            }
        }
    }

    if (record.category == 13) {
        bool any_unlocked = false;
        const TrophyGroupTable& group = kTrophyGroups[record.action];
        for (int i = 0; i < group.count; ++i) {
            TrophyMonitor* mon = m_monitors[group.indices[i]];
            if (mon != nullptr) {
                int was_unlocked = mon->IsUnlocked();
                if (mon->m_flags.test(0) && mon->m_flags.test(1) && !mon->m_flags.test(2)) {
                    if (mon->CanUnlock()) {
                        mon->Unlock();
                        mon->m_flags.set(2);
                    }
                }
                if (!was_unlocked && m_monitors[group.indices[i]]->IsUnlocked()) {
                    any_unlocked = true;
                }
            }
        }

        if (any_unlocked) {
            SaveSlot* slot = GetSaveSlot(g_save_manager, -1);
            if (slot != nullptr) {
                SaveProgress* progress = GetSaveProgress(slot);
                int updated = 0;
                if (!IsSaveDisabled(0)) {
                    if (HasPendingFlagA(progress)) {
                        SetPendingFlagA(progress, 1);
                        updated = 1;
                    }
                    if (HasPendingFlagB(progress)) {
                        SetPendingFlagB(progress, 1);
                        updated = 1;
                    }
                    if (updated) {
                        for (int i = 0; i < kTrophyGroups[25].count; ++i) {
                            TrophyMonitor* mon = m_monitors[kTrophyGroups[25].indices[i]];
                            if (mon != nullptr) {
                                if (mon->m_flags.test(0) && !mon->m_flags.test(2)) {
                                    if (mon->OnCheckFallback(record)) {
                                        mon->m_flags.set(1);
                                        mon->OnTriggered(record);
                                    }
                                }
                                TrophyMonitor* mon2 = m_monitors[kTrophyGroups[25].indices[i]];
                                if (mon2->m_flags.test(0) && mon2->m_flags.test(1) && !mon2->m_flags.test(2)) {
                                    if (mon2->CanUnlock()) {
                                        mon2->Unlock();
                                        mon2->m_flags.set(2);
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}

}  // namespace Detail

void TrophyServer::Finalize() {
    TrophyServer* inst = GetInstancePtr();
    if (inst != nullptr) {
        delete inst;
    }
}

void TrophyServer::Initialize() {
    if (!GetInstancePtr()) {
        Detail::TrophyServer* server = XG_NEW Detail::TrophyServer();
        if (server != nullptr) {
            server->SetupMonitors();
        }
    }
}

}  // namespace UserLog
}  // namespace System
}  // namespace Game
}  // namespace XG
