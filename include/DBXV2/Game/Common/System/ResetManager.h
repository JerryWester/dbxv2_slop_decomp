#pragma once
#include "XG/Monitor.h"

namespace XG {
namespace Game {
namespace Common {
namespace System {

class ResetManager {
public:
    ResetManager() : m_monitor(0), m_lock_count(0), m_state(2), m_disabled(1) {}
    virtual ~ResetManager() {}

    static void Create();
    static void Destroy();
    int GetMode() const;
    static ResetManager* GetInstance();
    int IsActive() const;
    int IsResetting();
    void Request(int state);
    void SetDisabled();
    void SetFinished();
    void SetPermission(int allow);
    void Update();

    Monitor m_monitor;       // 0x08..0x30
    int m_lock_count;        // 0x30
    int m_state;             // 0x34
    int m_disabled;          // 0x38
    int m_pad3c;             // 0x3c

private:
    static ResetManager* s_instance;
};

static_assert(sizeof(ResetManager) == 0x40, "ResetManager size");

}  // namespace System
}  // namespace Common
}  // namespace Game
}  // namespace XG
