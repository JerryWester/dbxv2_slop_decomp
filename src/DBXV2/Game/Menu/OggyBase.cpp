#include "XG/Heap.h"
#include "Game/Menu/OggyBaseSe.h"

namespace XG {
namespace Game {
namespace Menu {

extern void* g_menu_singleton_141568158;
void sub_1402f40e0(void* mgr);
void sub_1402f36d0(void* mgr);
void sub_14066dbd0(OggyBase* self);

OggyBase::OggyBase(int file_count, int slot_count)
    : Common::OggyBase(file_count, slot_count),
      m_unk1b0(true), m_unk1b4(0), m_char_files(1) {
    sub_1402f40e0(g_menu_singleton_141568158);
}

OggyBase::~OggyBase() {
    if (!m_unk1b0) {
        sub_1402f36d0(g_menu_singleton_141568158);
    }
    sub_14066dbd0(this);
    Battle::ReleaseCharacterFiles(&m_char_files);
}

// GUESS: helper names. Game-side handle creation/release and sound routing
// remain external; their middleware implementations are outside this TU.
void* sub_140362760(int bank, int flags);
void sub_140363bf0(void* handle);
int sub_1403613f0(void* handle, int cue, int priority, int mode,
                               int unused, int flags);
void sub_140361d00(void* handle, int fade_time);

// Both default event hooks fold into the existing shared empty function.
void OggyBase::vf16(const OggyEventPrefix*) {}
void OggyBase::vf17(const OggyEventPrefix*) {}

OggyBaseSe::OggyBaseSe(int file_count, int slot_count)
    : OggyBase(file_count, slot_count) {
    m_se_fields.service_handle = nullptr;
    m_se_fields.service_handle = sub_140362760(0, 0);
}

OggyBaseSe::~OggyBaseSe() {
    sub_140363bf0(m_se_fields.service_handle);
}

static const int s_menu_event_cues[13] = {
    0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12
};

void OggyBaseSe::vf16(const OggyEventPrefix* event) {
    if (event->value_count < 1) return;
    const int index = static_cast<int>(event->first_number);
    if (static_cast<unsigned int>(index) <= 12) {
        sub_1403613f0(m_se_fields.service_handle, s_menu_event_cues[index],
                     0, 0, 0, 0);
    } else {
        sub_140361d00(m_se_fields.service_handle, 500);
    }
}

}  // namespace Menu
}  // namespace Game
}  // namespace XG
