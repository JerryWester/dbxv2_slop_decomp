#pragma once
#include "XG/Singleton.h"
#include "Job/Scheduler.h"

namespace XG {
namespace Game {
namespace Common {

class IJobSectionCallback {
public:
    virtual ~IJobSectionCallback() {}
    virtual void Call() = 0;  // [1] +0x08
};

class JobManager : public Singleton<JobManager> {
public:
    static const int kSectionCount = 25;
    static const int kUpdateSectionCount = 21;

    JobManager();
    virtual ~JobManager() { Finalize(); }

    void ExecuteDraw();
    void ExecuteUpdate();
    void Finalize();
    Job::ISection* GetSection(int index);
    void Initialize();
    void Pause(int enable);
    int SetCallback(int index, IJobSectionCallback* callback);

    Job::ISection* m_sections[kSectionCount];            // 0x08..0xd0
    int m_unkD0;                                         // 0xd0
    int m_paused;                                        // 0xd4
    IJobSectionCallback* m_callbacks[kSectionCount];     // 0xd8..0x1a0
};

static_assert(sizeof(JobManager) == 0x1a0, "JobManager size");

}  // namespace Common
}  // namespace Game
}  // namespace XG
