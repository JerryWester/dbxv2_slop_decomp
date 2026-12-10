#include "Game/SystemProgressData.h"
#include "Game/System/UserLog.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {

SystemProgressData::SystemProgressData() : m_progress(0) {}

inline SystemProgressData::~SystemProgressData() {}

void SystemProgressData::ResetStep1() {
    if (m_progress == 1) {
        m_progress = 0;
    }
}

int SystemProgressData::GetProgress() const {
    if (m_progress < 2) {
        return 0;
    }
    return m_progress;
}

int SystemProgressData::IsStep4() const {
    return m_progress == 4;
}

int SystemProgressData::IsAtLeastStep3() const {
    return m_progress >= 3;
}

int SystemProgressData::IsAtLeastStep2() const {
    return m_progress >= 2;
}

int SystemProgressData::IsAtLeastStep4() const {
    return m_progress >= 4;
}

void SystemProgressData::SetProgress(int progress) {
    if (static_cast<unsigned int>(progress) < 6) {
        m_progress = progress;
        System::UserLog::Send(9, 0, 0, progress);
    }
}

void SystemProgressData::SetProgressRaw(int progress) {
    if (static_cast<unsigned int>(progress) < 6) {
        m_progress = progress;
    }
}

}  // namespace Game
}  // namespace XG
