#pragma once
#include <bitset>
#include <vector>
#include "Game/System/UserLog/Subscriber.h"

namespace XG {
namespace Game {
namespace System {
namespace UserLog {

class TrophyServer : public Singleton<TrophyServer>, public Subscriber {
public:
    TrophyServer() {}
    virtual ~TrophyServer() {}

    virtual void Reset() = 0;

    static void Initialize();
    static void Finalize();

protected:
    virtual void OnLog(const Record& record) = 0;
};

namespace Detail {

struct TrophyFilter {
    struct Range {
        unsigned int min;
        unsigned int max;

        bool Check(unsigned int value) const {
            if (min != ~0u && max != ~0u) {
                if (min > value || value >= max) {
                    return false;
                }
            }
            return true;
        }
    };

    Range category;  // +0x00
    Range action;    // +0x08
    Range label;     // +0x10

    int operator()(const Record& record) const;
};

class TrophyMonitor {
public:
    virtual ~TrophyMonitor() {}
    virtual void Reset() = 0;
    virtual int OnLog(const Record& record) = 0;
    virtual int OnCheckFallback(const Record& record) = 0;
    virtual void OnTriggered(const Record& record) = 0;
    virtual int CanUnlock() = 0;
    virtual void Unlock() = 0;

    void ResetMonitor() {
        m_flags.reset();
        Reset();
        m_flags.set(0);
    }

    int IsUnlocked() const { return m_flags.test(2); }

    TrophyFilter m_filter;  // +0x08
    std::bitset<3> m_flags; // +0x20
};

class TrophyServer : public UserLog::TrophyServer {
public:
    TrophyServer() {}
    virtual ~TrophyServer() {
        for (unsigned int i = 0; i < m_monitors.size(); ++i) {
            if (m_monitors[i] != nullptr) {
                delete m_monitors[i];
                m_monitors[i] = nullptr;
            }
        }
        m_monitors.clear();
    }

    virtual void Reset();

    void SetupMonitors();

protected:
    virtual void OnLog(const Record& record);

private:
    std::vector<TrophyMonitor*> m_monitors;  // +0xb8
};

}  // namespace Detail

}  // namespace UserLog
}  // namespace System
}  // namespace Game
}  // namespace XG
