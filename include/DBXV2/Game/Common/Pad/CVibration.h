#pragma once
#include "XG/Singleton.h"

namespace XG { namespace Game { namespace Common { namespace Pad {

// #1319: own RTTI establishes Singleton<CVibration> and slots 0..10.
// This is the observed field prefix; original allocation size is unknown.
class CVibration : public Singleton<CVibration> {
public:
    CVibration();
    virtual ~CVibration();
    virtual void ApplyPatternToAll(int pattern);                         // [1]
    virtual void ApplyPattern(int device, int pattern);                  // [2]
    virtual void SetLevelsForAll(float value0, float value1);            // [3]
    virtual void SetLevels(int device, float value0, float value1);       // [4]
    virtual void ConfigurePattern(int pattern, float value0, float value1); // [5]
    virtual void SetDuration(int device, float duration, int mode);      // [6]
    virtual void Stop(int device);                                      // [7]
    virtual int IsEnabled(int device);                                  // [8]
    virtual void ResetAll();                                            // [9]
    virtual void ClearOptions();                                        // [10]

    int IsValidDevice(int device) const;
    float GetRemaining(int device) const;
    void SetOptions(unsigned int value, int device);

private:
    struct DeviceState {
        DeviceState()
            : device(0), active(0), duration(5.0f), options(0) {
            phase = -1;
        }
        void Reset() {
            active = 0;
            phase = -1;
            elapsed = 0.0f;
            duration = 5.0f;
        }
        int device;                    // +0x00
        int active;                    // +0x04; only clearing is recovered
        int phase;                     // +0x08
        float elapsed;                 // +0x0c; external advancement unknown
        float duration;                // +0x10
        unsigned int options;          // +0x14
    };
    struct PatternLevels {
        float value0;
        float value1;
    };
    static_assert(sizeof(DeviceState) == 0x18, "device record stride");
    static_assert(sizeof(PatternLevels) == 8, "pattern pair stride");

    // Device and pattern indexing is unchecked except in IsValidDevice.
    // Callers must provide device 0..7 and pattern 0..8.
    DeviceState m_devices[8];           // +0x08..0xc7
    PatternLevels m_patterns[9];        // +0xc8..0x10f
};

}}}} // namespace XG::Game::Common::Pad
