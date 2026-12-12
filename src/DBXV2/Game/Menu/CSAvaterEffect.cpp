#include "XG/Heap.h"
#include "Game/Menu/CSAvaterEffect.h"

namespace XG { namespace Game { namespace Menu {
// GUESS: helper/global names. Bodies and storage stay external.
extern const char* g_avater_effect_files[];  // dat_1414bab70: movie and texture path pairs, one per kind
void sub_1402c8040(OggyBase* self, int index, const char* path, int flags, int resolve);
void sub_1402c83e0(OggyBase* self, int first, int second);
void sub_1402c82a0(OggyBase* self, int index, int value);
int sub_14066d5a0(OggyBase* self);
void sub_14066d830(OggyBase* self, int mask, int enabled);

CSAvaterEffect::CSAvaterEffect(int kind, int play_on_create, int suspend_on_end, int value)
    : OggyBase(2, 4), m_state(0), m_play_on_create(play_on_create), m_value(value), m_suspend_on_end(suspend_on_end) {
    sub_1402c8040(this, 0, g_avater_effect_files[kind * 2 + 0], 1, 0);
    sub_1402c8040(this, 1, g_avater_effect_files[kind * 2 + 1], 1, 0);
    sub_1402c83e0(this, 0, 1);
    OggyBase::vf05();
}

void CSAvaterEffect::vf17(const OggyEventPrefix* event) {
    if (event->value_count < 1) {
        return;
    }
    int id = static_cast<int>(event->first_number);
    int argument = static_cast<int>(reinterpret_cast<const EventNumbersPrefix*>(event)->second_number);
    if (id == 1) {
        if (m_suspend_on_end) {
            sub_14066d830(this, 1, 1);
        } else {
            m_state = 1;
        }
    }
    for (auto it = m_handlers.begin(); it != m_handlers.end();) {
        if (it->event == id) {
            Result result = it->callback(argument, it->user);
            switch (result.type) {
            case kResultRemove:
                it = m_handlers.erase(it);
                continue;
            case kResultSetValue:
                sub_1402c82a0(this, result.index, result.value);
                break;
            }
            break;
        }
        ++it;
    }
}

// Retail expands the same body in Play and vf09.
__forceinline int CSAvaterEffect::StartPlay(int value) {
    if (m_state != 0 && vf07() && m_state != 2) {
        sub_1402c82a0(this, 0, value);
        m_state = 2;
        return 1;
    }
    return 0;
}

int CSAvaterEffect::Play(int value) {
    return StartPlay(value);
}

void CSAvaterEffect::AddHandler(int event, Callback callback, void* user) {
    Handler handler = {event, callback, user};
    m_handlers.push_back(handler);
}

void CSAvaterEffect::vf09(float elapsed) {
    if (sub_14066d5a0(this)) {
        return;
    }
    switch (m_state) {
    case 0:
        if (!OggyBase::vf07()) {
            break;
        }
        OggyBase::vf08(1, -1, -1);
        m_state = 1;
        // fall through
    case 1:
        if (!m_play_on_create) {
            return;
        }
        StartPlay(m_value);
        m_play_on_create = 0;
        // fall through
    case 2:
        for (auto it = m_handlers.begin(); it != m_handlers.end();) {
            if (it->event == 5) {
                Result result = it->callback(0, it->user);
                switch (result.type) {
                case kResultRemove:
                    it = m_handlers.erase(it);
                    continue;
                case kResultStop:
                    return;
                case kResultSetValue:
                    sub_1402c82a0(this, result.index, result.value);
                    break;
                }
                break;
            }
            ++it;
        }
        break;
    }
    OggyBase::vf09(elapsed);
}
}}}  // namespace XG::Game::Menu
