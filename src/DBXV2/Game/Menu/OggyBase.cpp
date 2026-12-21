#include "XG/Heap.h"
#include "Game/Menu/OggyBaseSe.h"
#include "XG/OggyManager.h"

namespace XG {
namespace Game {
namespace Menu {

extern void* g_menu_singleton_141568158;
void sub_1402f40e0(void* mgr);
void sub_1402f36d0(void* mgr);
void sub_14066dbd0(OggyBase* self);
void sub_1402c8420(OggyBase* self, int first, int second);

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

void OggyBase::SetMenuFlagMask(int mask, int enabled) {
    static_assert(offsetof(OggyBase, m_unk1b4) == 0x1b4, "Observed menu flag word offset");
    static_assert(sizeof(m_unk1b4) == 4, "Observed menu flag word width");
    int flags = m_unk1b4;
    if (enabled) {
        m_unk1b4 = flags | mask;
    } else {
        m_unk1b4 = flags & ~mask;
    }
}

void sub_14066d850(OggyBase* self, int enabled) {
    if (!enabled) self->m_flags1b4.bit5 = 1;
    else self->m_flags1b4.bit5 = 0;
    if (self->m_ui40) {
        self->m_ui40->interface->set_slot29(self->m_ui40, enabled);
    }
}

void sub_14066dbd0(OggyBase* self) {
    if (self->m_ui40 && self->m_ui40->interface->query_slot21(self->m_ui40)) {
        int id = self->m_ui40->interface->query_slot22(self->m_ui40);
        sub_140790710()->vf12(id)->vf00(0);
        sub_1402c8420(self, 0, id);
    }
}

// GUESS: helper names. Game-side handle creation/release and sound routing
// remain external; their middleware implementations are outside this TU.
void* sub_140362760(int bank, int flags);
void sub_140363bf0(void* handle);
int sub_1403613f0(void* handle, int cue, int priority, int mode,
                               int unused, int flags);
void sub_140361d00(void* handle, int fade_time);

// GUESS: names. Helpers taking the object (as declared by the derived TUs),
// accessors of two game-side globals and the UI callback.
void sub_14066d890(OggyBase* self, int first, int second, int third);
void sub_1402c77b0(Common::OggyBase* self);
void sub_1402c77e0(Common::OggyBase* self);
void sub_1402c7810(Common::OggyBase* self);
void* sub_1402edf90();
void* sub_1402ed5d0();
void sub_14066ce70(void* context);

void OggyBase::vf05() {
    Common::OggyBase::vf05();
    Battle::RequestCharacterFiles(&m_char_files);
}

int OggyBase::vf07() {
    if (!Common::OggyBase::vf07()) {
        return 0;
    }
    return Battle::AreCharacterFilesReady(&m_char_files);
}

void OggyBase::vf08(int first, unsigned int second, unsigned int third) {
    if (second != -1) {
        sub_14066d890(this, second, 0, 0);
    }
    Common::OggyBase::vf08(first, second, third);
    if (m_ui40) {
        m_ui40->interface->set_slot27(m_ui40, sub_1402edf90());
        m_ui40->interface->set_slot28(m_ui40, sub_1402ed5d0());
        m_ui40->interface->set_slot29(m_ui40, !m_flags1b4.bit5);
        m_ui40->interface->set_callback(m_ui40, sub_14066ce70, this);
        m_flags1b4.suspended = 0;
    }
}

void OggyBase::vf09(float elapsed) {
    if (!m_flags1b4.suspended) {
        Common::OggyBase::vf09(elapsed);
    }
}

void OggyBase::vf11(Eva::EmDrawContext* ctx) {
    if (!m_flags1b4.suspended) {
        Common::OggyBase::vf11(ctx);
    }
}

void OggyBase::vf12() {
    m_flags1b4.suspended = 1;
    sub_1402c77e0(this);
    sub_1402c77b0(this);
    sub_1402c7810(this);
}

void OggyBase::vf13(const OggyEventPrefix*) {
    m_flags1b4.suspended = 1;
}

void OggyBase::vf14(const OggyEventPrefix* event) {
    if (event->value_count >= 1 && event->value_type == 4) {
        m_flags1b4.bit1 = 1;
        m_flags1b4.bit2 = 1;
    }
}

void OggyBase::vf15(const OggyEventPrefix*) {
    m_flags1b4.bit1 = 1;
    m_flags1b4.bit2 = 0;
}

// Both default event hooks fold into the existing shared empty function.
void OggyBase::vf16(const OggyEventPrefix*) {}
void OggyBase::vf17(const OggyEventPrefix*) {}

OggyBaseSe::OggyBaseSe(int file_count, int slot_count)
    : OggyBase(file_count, slot_count) {
    m_se_fields.service_handle = nullptr;
    m_se_fields.service_handle = sub_140362760(0, 0);
}

// Inline here only: the deleting wrapper inlines this body, while every derived
// class calls the standalone copy (a header definition would inline there too).
inline OggyBaseSe::~OggyBaseSe() {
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
