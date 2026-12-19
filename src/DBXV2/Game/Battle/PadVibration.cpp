#include "Game/Battle/PadVibration.h"
#include "Drv/Drv.h"
#include "XG/Heap.h"

namespace PadVibrationCallerView {
// Caller-only interface. The neighbouring symbol guesses suggest Common::
// Pad::CVibration, but its implementation, ownership and full API are unknown.
struct VibrationManagerView {
    virtual void vf00();
    virtual void vf01();
    virtual void vf02(unsigned int device, int pattern);
    virtual void vf03();
    virtual void vf04();
    virtual void vf05();
    virtual void vf06(unsigned int device, float scale, int mode);
    virtual void vf07(unsigned int device);
    virtual int vf08(unsigned int device);
};

struct ActiveDeviceView {
    char opaque[0x8c8];
    int device;
};
}

using PadVibrationCallerView::VibrationManagerView;
using PadVibrationCallerView::ActiveDeviceView;

extern "C" {
extern VibrationManagerView* g_141568228;
extern ActiveDeviceView* g_141568158;
extern void* g_1415681c0;
int sub_1402ef790(VibrationManagerView*, unsigned int device);
void sub_1402ef970(VibrationManagerView*, unsigned int value, unsigned int device);
float sub_1402ef7b0(VibrationManagerView*, unsigned int device);
int sub_140156310(void*);
int sub_140156340(void*);
}

namespace XG { namespace Game { namespace Battle {

PadVibration::PadVibration()
    : m_device(-1), m_paused(0), m_restoreScale(-1.0f) {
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
                g_141568228->vf07(i);
        }
    } else if (sub_1402ef790(g_141568228, m_device)) {
        g_141568228->vf07(m_device);
    }
}

void PadVibration::SetScale(float scale, int mode) {
    unsigned int device = m_device;
    if (device == 9) {
        int active = g_141568158->device;
        if (active >= 0 && static_cast<unsigned int>(active) < 8u) {
            g_141568228->vf06(active, scale, 0);
            return;
        }
    }
    if (sub_1402ef790(g_141568228, device)) {
        if (!g_1415681c0 || !sub_140156340(g_1415681c0))
            g_141568228->vf06(device, scale, mode);
    }
}

void PadVibration::ResetPauseState() {
    m_paused = 0;
    m_restoreScale = -1.0f;
}

void PadVibration::BindDevice(unsigned int device) {
    if (device == 9) {
        m_device = device;
        for (unsigned int i = 0; i < 8; ++i) {
            if (Drv::Pad::GetStatus(i) == static_cast<Drv::DeviceStatus>(1))
                g_141568228->vf07(i);
        }
    } else if (sub_1402ef790(g_141568228, device)) {
        m_device = device;
        g_141568228->vf07(device);
    }
}

void PadVibration::Configure(unsigned int value, unsigned int device) {
    if (sub_1402ef790(g_141568228, device))
        sub_1402ef970(g_141568228, value, device);
}

void PadVibration::ApplyPattern(int slot) {
    if (m_device == 9) {
        for (unsigned int i = 0; i < 8; ++i) {
            if (Drv::Pad::GetStatus(i) == static_cast<Drv::DeviceStatus>(1))
                g_141568228->vf02(i, m_patternIds[slot]);
        }
    } else if (sub_1402ef790(g_141568228, m_device)) {
        g_141568228->vf02(m_device, m_patternIds[slot]);
    }
}

void PadVibration::ApplyPattern0() { ApplyPattern(0); }
void PadVibration::ApplyPattern2() { ApplyPattern(2); }
void PadVibration::ApplyPattern1() { ApplyPattern(1); }

void PadVibration::Stop() {
    if (m_device == 9) {
        for (unsigned int i = 0; i < 8; ++i) {
            if (Drv::Pad::GetStatus(i) == static_cast<Drv::DeviceStatus>(1))
                g_141568228->vf07(i);
        }
    } else if (sub_1402ef790(g_141568228, m_device)) {
        g_141568228->vf07(m_device);
    }
}

inline void PadVibration::UpdateDevice(unsigned int device) {
    if (!sub_1402ef790(g_141568228, device) || !g_1415681c0)
        return;
    if (sub_140156310(g_1415681c0)) {
        if (g_141568228->vf08(device) && !m_paused) {
            g_141568228->vf07(device);
            m_restoreScale = sub_1402ef7b0(g_141568228, device);
        }
        m_paused = 1;
    } else {
        if (m_paused) {
            if (m_restoreScale > 0.0f)
                g_141568228->vf06(device, m_restoreScale, 0);
            m_restoreScale = -1.0f;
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
