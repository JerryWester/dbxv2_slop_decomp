#include "Drv/Pad/PadModule.h"
#include <math.h>
#include <string.h>

namespace XG {
namespace Drv {
namespace Pad {

extern const Capabilities s_no_capabilities;
extern const Input s_no_input;
extern const Vibration s_no_vibration;

PadModule::PadModule() : m_status(ModuleStatus()), m_device_num(0), m_unk2f8(nullptr), m_unk300(nullptr) {}

void PadModule::vf02() {
    m_status = ModuleStatus();
    m_device_num = 0;
    m_unk2f8 = nullptr;
    m_unk300 = nullptr;
}

ErrorCode PadModule::vf03(float) {
    mergeInput(&m_merged[0], 0);
    mergeInput(&m_merged[1], 1);
    return kErrorCode_Success;
}

int PadModule::GetConnectedDeviceCount() {
    int count = 0;
    int num = GetDeviceNum();
    for (int i = 0; i < num; ++i) {
        if (GetStatus(i) == 1) ++count;
    }
    return count;
}

const Capabilities& PadModule::GetCapabilities(unsigned int) { return s_no_capabilities; }
const Input& PadModule::GetInput(unsigned int, int) { return s_no_input; }
const Vibration& PadModule::GetVibration(unsigned int) { return s_no_vibration; }

void PadModule::vf19(void* unk0, void* unk1) {
    m_unk2f8 = unk0;
    m_unk300 = unk1;
}

const Input& PadModule::GetMergedInput(int kind) { return m_merged[kind]; }

int PadModule::IsDown(int kind, unsigned int buttons, unsigned int* device) {
    unsigned int num = GetMaxDeviceCount();
    for (unsigned int i = 0; i < num; ++i) {
        if (GetInput(i, kind).buttons & buttons) {
            if (device) *device = i;
            return 1;
        }
    }
    return 0;
}

int PadModule::IsPressed(int kind, unsigned int buttons, unsigned int* device) {
    unsigned int num = GetMaxDeviceCount();
    for (unsigned int i = 0; i < num; ++i) {
        if (GetInput(i, kind).pressed & buttons) {
            if (device) *device = i;
            return 1;
        }
    }
    return 0;
}

int PadModule::IsReleased(int kind, unsigned int buttons, unsigned int* device) {
    unsigned int num = GetMaxDeviceCount();
    for (unsigned int i = 0; i < num; ++i) {
        if (GetInput(i, kind).released & buttons) {
            if (device) *device = i;
            return 1;
        }
    }
    return 0;
}

int PadModule::IsRepeated(int kind, unsigned int buttons, unsigned int* device) {
    unsigned int num = GetMaxDeviceCount();
    for (unsigned int i = 0; i < num; ++i) {
        if (GetInput(i, kind).repeated & buttons) {
            if (device) *device = i;
            return 1;
        }
    }
    return 0;
}

void PadModule::addStickButtons(Input* input) {
    if (input->left_y > 0.5f) input->buttons |= BUTTON_LSTICK_UP;
    if (input->left_y < -0.5f) input->buttons |= BUTTON_LSTICK_DOWN;
    if (input->left_x < -0.5f) input->buttons |= BUTTON_LSTICK_LEFT;
    if (input->left_x > 0.5f) input->buttons |= BUTTON_LSTICK_RIGHT;
    if (input->right_y > 0.5f) input->buttons |= BUTTON_RSTICK_UP;
    if (input->right_y < -0.5f) input->buttons |= BUTTON_RSTICK_DOWN;
    if (input->right_x < -0.5f) input->buttons |= BUTTON_RSTICK_LEFT;
    if (input->right_x > 0.5f) input->buttons |= BUTTON_RSTICK_RIGHT;
    if (input->buttons & (BUTTON_UP | BUTTON_LSTICK_UP)) input->buttons |= BUTTON_ANY_UP;
    if (input->buttons & (BUTTON_DOWN | BUTTON_LSTICK_DOWN)) input->buttons |= BUTTON_ANY_DOWN;
    if (input->buttons & (BUTTON_LEFT | BUTTON_LSTICK_LEFT)) input->buttons |= BUTTON_ANY_LEFT;
    if (input->buttons & (BUTTON_RIGHT | BUTTON_LSTICK_RIGHT)) input->buttons |= BUTTON_ANY_RIGHT;
}

void PadModule::addStickButtons(Capabilities* capabilities) {
    if (capabilities->axes & 0x01) capabilities->buttons |= BUTTON_LSTICK_LEFT | BUTTON_LSTICK_RIGHT;
    if (capabilities->axes & 0x02) capabilities->buttons |= BUTTON_LSTICK_UP | BUTTON_LSTICK_DOWN;
    if (capabilities->axes & 0x08) capabilities->buttons |= BUTTON_RSTICK_LEFT | BUTTON_RSTICK_RIGHT;
    if (capabilities->axes & 0x10) capabilities->buttons |= BUTTON_RSTICK_UP | BUTTON_RSTICK_DOWN;
    if (capabilities->buttons & (BUTTON_UP | BUTTON_LSTICK_UP)) capabilities->buttons |= BUTTON_ANY_UP;
    if (capabilities->buttons & (BUTTON_DOWN | BUTTON_LSTICK_DOWN)) capabilities->buttons |= BUTTON_ANY_DOWN;
    if (capabilities->buttons & (BUTTON_LEFT | BUTTON_LSTICK_LEFT)) capabilities->buttons |= BUTTON_ANY_LEFT;
    if (capabilities->buttons & (BUTTON_RIGHT | BUTTON_LSTICK_RIGHT)) capabilities->buttons |= BUTTON_ANY_RIGHT;
}

inline void PadModule::applyTriggerDeadZone(float* x, float zone) {
    const float value = *x;
    if (value < zone) {
        *x = 0.0f;
    } else {
        *x = (value - zone) / (1.0f - zone);
    }
}

void PadModule::mergeInput(Input* out, int kind) {
    memset(out, 0, sizeof(*out));
    unsigned int num = GetMaxDeviceCount();
    for (unsigned int i = 0; i < num; ++i) {
        const Input& input = GetInput(i, kind);
        out->left_x += input.left_x;
        out->left_y += input.left_y;
        out->left_trigger += input.left_trigger;
        out->right_x += input.right_x;
        out->right_y += input.right_y;
        out->right_trigger += input.right_trigger;
        out->buttons |= input.buttons;
        out->pressed |= input.pressed;
        out->released |= input.released;
        out->repeated |= input.repeated;
    }
    applyRoundDeadZone(&out->left_x, &out->left_y, 0.0f);
    applyRoundDeadZone(&out->right_x, &out->right_y, 0.0f);
    applyTriggerDeadZone(&out->left_trigger, 0.0f);
    applyTriggerDeadZone(&out->right_trigger, 0.0f);
}

void PadModule::updateButtons(float seconds, Input* input, const Input* last) {
    input->pressed = (last->buttons ^ input->buttons) & input->buttons;
    input->released = (last->buttons ^ input->buttons) & last->buttons;
    input->repeated = 0;
    const unsigned int changed = input->pressed | input->released;
    for (int i = 0; i < 32; ++i) {
        const unsigned int button = 1 << i;
        input->timers[i] = last->timers[i];
        if (changed & button) {
            input->timers[i] = -0.5f;
            if (input->pressed & button) input->repeated |= button;
        }
        if (input->buttons & button) {
            input->timers[i] += seconds;
            if (input->timers[i] >= 0.0f && last->timers[i] < 0.0f) {
                input->repeated |= button;
                input->timers[i] = -1.0f / 12.0f;
            }
        }
    }
}

void PadModule::applyRoundDeadZone(float* x, float* y, float zone) {
    float length = sqrtf(*x * *x + *y * *y);
    if (length < zone) {
        *x = 0.0f;
        *y = 0.0f;
        return;
    }
    if (length > 1.0f) {
        *x /= length;
        *y /= length;
        length = 1.0f;
    }
    float factor = (length - zone) / (1.0f - zone);
    *x *= factor;
    *y *= factor;
}

void PadModule::applySquareDeadZone(float* x, float* y, float zone) {
    if (fabsf(*x) < zone) *x = 0.0f;
    if (fabsf(*y) < zone) *y = 0.0f;
    float length = sqrtf(*x * *x + *y * *y);
    if (length > 1.0f) {
        *x /= length;
        *y /= length;
        length = 1.0f;
    }
    float factor = (length - zone) / (1.0f - zone);
    *x *= factor;
    *y *= factor;
}

Motion::Motion()
    : unk00(0.0f), unk04(0.0f), unk08(0.0f), rotation_w(1.0f), rotation_x(0.0f), rotation_y(0.0f), rotation_z(0.0f),
      unk1c(0.0f), unk20(0.0f), unk24(0.0f) {}

inline Input::Input()
    : left_x(0.0f), left_y(0.0f), left_trigger(0.0f), right_x(0.0f), right_y(0.0f), right_trigger(0.0f), buttons(0),
      pressed(0), released(0), repeated(0) {
    memset(timers, 0, sizeof(timers));
}

}  // namespace Pad
}  // namespace Drv
}  // namespace XG
