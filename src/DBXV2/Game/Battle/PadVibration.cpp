#include "Game/Battle/PadVibration.h"
#include "Game/Common/Pad/CVibration.h"
#include "Drv/Drv.h"
#include "XG/Heap.h"

namespace PadVibrationCallerView {
struct ActiveDeviceView {
    char opaque[0x8c8];
    int device;
};
}

using PadVibrationCallerView::ActiveDeviceView;
using XG::Game::Common::Pad::CVibration;

extern "C" {
extern ActiveDeviceView* g_141568158;
extern void* g_1415681c0;
int sub_140156310(void*);
int sub_140156340(void*);
}

namespace XG { namespace Game { namespace Battle {

PadVibration::PadVibration()
    : m_device(-1), m_paused(0), m_remaining(-1.0f) {
    m_patternIds[0] = 3;
    m_patternIds[1] = 4;
    m_patternIds[2] = 5;
    m_patternIds[3] = 6;
    m_patternIds[4] = 7;
    m_patternIds[5] = 8;
}

inline PadVibration::~PadVibration() {
    if (m_device == 9) {
        for (unsigned int i = 0; i < 8; ++i) {
            if (Drv::Pad::GetStatus(i) == static_cast<Drv::DeviceStatus>(1))
                CVibration::GetInstancePtr()->Stop(i);
        }
    } else if (CVibration::GetInstancePtr()->IsValidDevice(m_device)) {
        CVibration::GetInstancePtr()->Stop(m_device);
    }
}

void PadVibration::SetDuration(float duration, int mode) {
    unsigned int device = m_device;
    if (device == 9) {
        int active = g_141568158->device;
        if (active >= 0 && static_cast<unsigned int>(active) < 8u) {
            CVibration::GetInstancePtr()->SetDuration(active, duration, 0);
            return;
        }
    }
    if (CVibration::GetInstancePtr()->IsValidDevice(device)) {
        if (!g_1415681c0 || !sub_140156340(g_1415681c0))
            CVibration::GetInstancePtr()->SetDuration(device, duration, mode);
    }
}

void PadVibration::ResetPauseState() {
    m_paused = 0;
    m_remaining = -1.0f;
}

void PadVibration::BindDevice(unsigned int device) {
    if (device == 9) {
        m_device = device;
        for (unsigned int i = 0; i < 8; ++i) {
            if (Drv::Pad::GetStatus(i) == static_cast<Drv::DeviceStatus>(1))
                CVibration::GetInstancePtr()->Stop(i);
        }
    } else if (CVibration::GetInstancePtr()->IsValidDevice(device)) {
        m_device = device;
        CVibration::GetInstancePtr()->Stop(device);
    }
}

void PadVibration::Configure(unsigned int value, unsigned int device) {
    if (CVibration::GetInstancePtr()->IsValidDevice(device))
        CVibration::GetInstancePtr()->SetOptions(value, device);
}

void PadVibration::ApplyPattern(int slot) {
    if (m_device == 9) {
        for (unsigned int i = 0; i < 8; ++i) {
            if (Drv::Pad::GetStatus(i) == static_cast<Drv::DeviceStatus>(1))
                CVibration::GetInstancePtr()->ApplyPattern(i, m_patternIds[slot]);
        }
    } else if (CVibration::GetInstancePtr()->IsValidDevice(m_device)) {
        CVibration::GetInstancePtr()->ApplyPattern(m_device, m_patternIds[slot]);
    }
}

void PadVibration::ApplyPattern0() { ApplyPattern(0); }
void PadVibration::ApplyPattern2() { ApplyPattern(2); }
void PadVibration::ApplyPattern1() { ApplyPattern(1); }

void PadVibration::Stop() {
    if (m_device == 9) {
        for (unsigned int i = 0; i < 8; ++i) {
            if (Drv::Pad::GetStatus(i) == static_cast<Drv::DeviceStatus>(1))
                CVibration::GetInstancePtr()->Stop(i);
        }
    } else if (CVibration::GetInstancePtr()->IsValidDevice(m_device)) {
        CVibration::GetInstancePtr()->Stop(m_device);
    }
}

inline void PadVibration::UpdateDevice(unsigned int device) {
    if (!CVibration::GetInstancePtr()->IsValidDevice(device) || !g_1415681c0)
        return;
    if (sub_140156310(g_1415681c0)) {
        if (CVibration::GetInstancePtr()->IsEnabled(device) && !m_paused) {
            CVibration::GetInstancePtr()->Stop(device);
            m_remaining = CVibration::GetInstancePtr()->GetRemaining(device);
        }
        m_paused = 1;
    } else {
        if (m_paused) {
            if (m_remaining > 0.0f)
                CVibration::GetInstancePtr()->SetDuration(device, m_remaining, 0);
            m_remaining = -1.0f;
        }
        m_paused = 0;
    }
}

void PadVibration::Update() {
    if (m_device == 9) {
        for (unsigned int i = 0; i < 8; ++i) {
            if (Drv::Pad::GetStatus(i) == static_cast<Drv::DeviceStatus>(1))
                UpdateDevice(i);
        }
    } else {
        UpdateDevice(m_device);
    }
}

}}} // namespace XG::Game::Battle
