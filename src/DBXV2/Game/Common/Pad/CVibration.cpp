#include "Game/Common/Pad/CVibration.h"
#include "Drv/Drv.h"
#include "XG/Heap.h"

namespace XG { namespace Game { namespace Common { namespace Pad {

CVibration::CVibration() {
    for (unsigned int i = 0; i < 8; ++i) {
        m_devices[i].Reset();
        m_devices[i].device = i;
    }
    m_patterns[0].value0 = 1.0f;
    m_patterns[0].value1 = 1.0f;
    m_patterns[1].value0 = 0.6f;
    m_patterns[1].value1 = 0.6f;
    m_patterns[2].value0 = 0.2f;
    m_patterns[2].value1 = 0.2f;
    for (unsigned int i = 3; i < 9; ++i) {
        m_patterns[i].value0 = 1.0f;
        m_patterns[i].value1 = 1.0f;
    }
}

inline void CVibration::ResetAll() {
    for (unsigned int i = 0; i < 8; ++i) {
        Drv::Pad::EnableVibration(i, 0);
        m_devices[i].Reset();
    }
}

inline CVibration::~CVibration() {
    ResetAll();
}

int CVibration::IsValidDevice(int device) const {
    return static_cast<unsigned int>(device) < 8 && device >= 0;
}

float CVibration::GetRemaining(int device) const {
    if (m_devices[device].active)
        return m_devices[device].duration - m_devices[device].elapsed;
    return -1.0f;
}

int CVibration::IsEnabled(int device) {
    return Drv::Pad::IsEnableVibration(device);
}

void CVibration::ConfigurePattern(int pattern, float value0, float value1) {
    if (pattern >= 3) {
        m_patterns[pattern].value0 = value1;
        m_patterns[pattern].value1 = value0;
    }
}

void CVibration::SetDuration(int device, float duration, int mode) {
    m_devices[device].duration = duration;
    if (m_devices[device].options)
        m_devices[device].phase = mode ? 2 : 0;
}

void CVibration::Stop(int device) {
    if (m_devices[device].options)
        m_devices[device].phase = 1;
}

void CVibration::ClearOptions() {
    for (unsigned int i = 0; i < 8; ++i)
        m_devices[i].options = 0;
}

void CVibration::ApplyPatternToAll(int pattern) {
    SetLevelsForAll(m_patterns[pattern].value0, m_patterns[pattern].value1);
}

void CVibration::ApplyPattern(int device, int pattern) {
    SetLevels(device, m_patterns[pattern].value0, m_patterns[pattern].value1);
}

void CVibration::SetLevels(int device, float value0, float value1) {
    Drv::Pad::Vibration vibration = {};
    vibration.strength0 = value1;
    vibration.strength1 = value0;
    Drv::Pad::SetVibration(device, vibration);
}

void CVibration::SetLevelsForAll(float value0, float value1) {
    for (unsigned int i = 0; i < 8; ++i)
        SetLevels(i, value0, value1);
}

void CVibration::SetOptions(unsigned int value, int device) {
    m_devices[device].options = value;
}

}}}} // namespace XG::Game::Common::Pad
