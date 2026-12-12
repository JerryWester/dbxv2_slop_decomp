// XG::Game::Common::JobManager
#include "XG/Heap.h"
#include "Game/Common/JobManager.h"

namespace XG {
namespace Game {
namespace Common {

struct BattlePauseChecker1415681C0 {
    int IsSpecialPauseMode();  // 0x140156190
};

extern BattlePauseChecker1415681C0* dat_1415681c0;

namespace {

static const char* kSectionNames[JobManager::kSectionCount] = {
    "CmnPreUpdateSys",
    "CmnUpdateSysQuest",
    "CmnUpdateSys",
    "CmnUpdateSymCmd",
    "CmnPostUpdateSys",
    "CmnRecievePacket",
    "CmnPreUpdateChar",
    "CmnUpdateChar",
    "CmnPostUpdateChar",
    "CmnPreUpdatePhys",
    "CmnUpdatePhys",
    "CmnPostUpdatePhys",
    "CmnPreUpdateCharLock",
    "CmnPostUpdateCharLock",
    "CmnPreUpdateVfx",
    "CmnUpdateVfx",
    "CmnPostUpdateVfx",
    "CmnPreUpdateAI",
    "CmnPreUpdateTail",
    "CmnUpdateTail",
    "CmnPostUpdateTail",
    "CmnPreRender",
    "CmnSettingRender",
    "CmnRender",
    "CmnPostRender",
};

static const int kPausable[JobManager::kSectionCount] = {
    0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0,
};

}  // namespace

JobManager::JobManager() {
    m_unkD0 = 0;
    m_paused = 0;
    for (int i = 0; i < kSectionCount; ++i) {
        m_sections[i] = nullptr;
        m_callbacks[i] = nullptr;
    }
}

void JobManager::ExecuteDraw() {
    for (unsigned int i = kUpdateSectionCount; i < kSectionCount; ++i) {
        if (m_sections[i] != nullptr) {
            m_sections[i]->Execute();
            if (m_callbacks[i] != nullptr) {
                m_callbacks[i]->Call();
            }
        }
    }
}

void JobManager::ExecuteUpdate() {
    for (unsigned int i = 0; i < kUpdateSectionCount; ++i) {
        if (m_sections[i] != nullptr) {
            m_sections[i]->Execute();
            if (m_callbacks[i] != nullptr) {
                m_callbacks[i]->Call();
            }
        }
    }
}

void JobManager::Finalize() {
    m_unkD0 = 0;
    for (unsigned int i = 0; i < kSectionCount; ++i) {
        Job::DeleteSection(kSectionNames[i]);
        m_sections[i] = nullptr;
        m_callbacks[i] = nullptr;
    }
    m_paused = 0;
}

Job::ISection* JobManager::GetSection(int index) {
    return m_sections[index];
}

void JobManager::Initialize() {
    Finalize();
    for (int i = 0; i < kSectionCount; ++i) {
        m_sections[i] = Job::CreateSection(kSectionNames[i]);
    }
}

void JobManager::Pause(int enable) {
    for (int i = 0; i < kSectionCount; ++i) {
        Job::ISection* section = m_sections[i];
        if (section != nullptr && kPausable[i] != 0) {
            if (dat_1415681c0 != nullptr && dat_1415681c0->IsSpecialPauseMode()) {
                if (i == 15 || i == 19 || i == 20) {
                    continue;
                }
            }
            if (enable != 0) {
                section->Pause();
            } else {
                section->Resume();
            }
        }
    }
    m_paused = enable;
}

int JobManager::SetCallback(int index, IJobSectionCallback* callback) {
    m_callbacks[index] = callback;
    return 1;
}

}  // namespace Common
}  // namespace Game
}  // namespace XG
