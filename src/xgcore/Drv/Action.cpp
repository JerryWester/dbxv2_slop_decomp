#include "Drv/Action.h"
#include "Drv/Drv.h"
#include "Drv/Pad/PadModule.h"
#include "XG/Heap.h"
#include <algorithm>

// Called in retail, not expanded.
extern template void std::vector<XG::Drv::ActionKey*>::push_back(XG::Drv::ActionKey*&&);

namespace XG {
namespace Drv {

extern ModuleInterface* g_modules[MODULE_COUNT];
static inline Keybd::ModuleBase& keybd() { return *static_cast<Keybd::ModuleBase*>(g_modules[MODULE_KEYBD]); }

static_assert(sizeof(ActionKey) == 0x0c, "ActionKey size");
static_assert(sizeof(Action::State) == 0x08, "Action::State size");
static_assert(sizeof(Action) == 0x60, "Action size");

Action::Action(const char* name)
    : m_keys(), m_name(name), m_digital(0), m_analog(0.0f), m_clicked(false) {}

int Action::GetState() const { return m_states[0].state; }
int Action::GetDown() const { return m_states[0].down; }
int Action::GetUp() const { return m_states[0].up; }
unsigned char Action::GetRepeat() const { return m_states[0].repeat; }
const char* Action::GetName() const { return m_name.c_str(); }
int Action::Count() const { return static_cast<int>(m_keys.size()); }

void Action::BindKey(ActionType type, unsigned int device, int code) {
    ActionKey key;
    key.device = device;
    key.type = type;
    key.code = code;
    m_keys.push_back(key);
}

void Action::UnbindKey(ActionType type) {
    struct MatchType {
        ActionType target;
        bool operator()(const ActionKey& key) const { return key.type == target; }
    };
    MatchType pred;
    pred.target = type;
    m_keys.erase(std::remove_if(m_keys.begin(), m_keys.end(), pred), m_keys.end());
}

void Action::Update(int input_level, float delta, float repeat_delay, float repeat_interval) {
    m_digital = 0;
    m_analog = 0.0f;
    Pad::PadModule* pad = static_cast<Pad::PadModule*>(g_modules[MODULE_PAD]);
    for (ActionKey& key : m_keys) {
        if (key.type >= ACTION_PAD_ANY_BUTTON && key.type <= ACTION_PAD_RIGHT_TRIGGER) {
            const Pad::Input& input =
                key.device != ~0u ? pad->GetInput(key.device, input_level) : pad->GetMergedInput(input_level);
            switch (key.type) {
            case ACTION_PAD_ANY_BUTTON: m_digital |= input.buttons & key.code; break;
            case ACTION_PAD_ALL_BUTTONS: m_digital |= (input.buttons & key.code) == key.code; break;
            case ACTION_PAD_LEFT_X: m_analog += input.left_x; break;
            case ACTION_PAD_LEFT_Y: m_analog += input.left_y; break;
            case ACTION_PAD_LEFT_TRIGGER: m_analog += input.left_trigger; break;
            case ACTION_PAD_RIGHT_X: m_analog += input.right_x; break;
            case ACTION_PAD_RIGHT_Y: m_analog += input.right_y; break;
            case ACTION_PAD_RIGHT_TRIGGER: m_analog += input.right_trigger; break;
            }
        } else {
            switch (key.type) {
            case ACTION_KEY: m_digital |= keybd().GetKeyState(key.code); break;
            case ACTION_MOUSE_BUTTON: {
                const Mouse::Input& input = Mouse::GetInput(0);
                m_digital |= input.buttons & key.code;
                break;
            }
            case ACTION_MOUSE_WHEEL: m_digital = Mouse::GetInput(0).wheel ? WM_MOUSEWHEEL : 0; break;
            }
        }
    }
    if (m_analog > 1.0f) m_analog = 1.0f;
    if (m_analog < -1.0f) m_analog = -1.0f;

    State& now = m_states[0];
    State& last = m_states[1];
    last = now;
    now.state = m_digital != 0;
    now.up = (last.state ^ now.state) & last.state;
    now.down = (last.state ^ now.state) & now.state;
    now.repeat = 0;
    int switched = now.down || now.up;
    now.hold_time = last.hold_time;
    if (switched) {
        now.hold_time = -repeat_delay;
        now.repeat = now.down;
    }

    // Releasing a mouse button ends the state after the window became active.
    for (ActionKey& key : m_keys) {
        switch (key.code) {
        case 0xee:  // the left, right and middle mouse button
        case 0xef:
        case 0xf0:
            if (now.down) m_clicked = true;
            break;
        }
    }
    if (m_clicked && now.up) {
        m_clicked = false;
        if (keybd().IsJustActivated()) keybd().JustActivated(false);
    }

    if (now.state) {
        now.hold_time += delta;
        if (now.hold_time >= 0.0f && last.hold_time < 0.0f) {
            now.hold_time = -repeat_interval;
            now.repeat = 1;
        }
    }
}

void Action::Collect(std::vector<ActionKey*>& out) {
    out.clear();
    for (ActionKey& key : m_keys) {
        out.push_back(&key);
    }
}

}  // namespace Drv
}  // namespace XG
