#include "XG/Heap.h"
#include "Game/Menu/OggyBaseSe.h"
#include "XG/OggyManager.h"
#include "Game/Common/Message/File.h"
#include <string>
#include <cstring>
#include <cwchar>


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
void sub_14066ce70(const OggyEventPrefix* event, void* second, void* context);

// Caller-only event query contract; the external 47-byte helper is not recovered.
extern "C" int sub_140661540(const OggyEventPrefix* event, int index);
// GUESS: dialog closed without a decision; byte owner unknown.
extern unsigned char dat_14158cf04;

int OggyBase::GetMenuFlag2() {
    static_assert(offsetof(OggyBase, m_unk1b4) == 0x1b4, "Observed menu flag word");
    static_assert(sizeof(m_unk1b4) == 4, "Observed menu flag word width");
    return m_flags1b4.bit2;
}

int OggyBase::GetMenuFlag1() {
    return m_flags1b4.bit1;
}

int OggyBase::IsSuspended() {
    return m_flags1b4.suspended;
}

int OggyBase::GetDialogNotification() {
    return dat_14158cf04;
}

void OggyBase::SetDialogNotification(int value) {
    dat_14158cf04 = static_cast<unsigned char>(value);
}

void sub_14066ce70(const OggyEventPrefix* event, void*, void* context) {
    OggyBase* self = static_cast<OggyBase*>(context);
    static_assert(offsetof(OggyBase, m_unk1b4) == 0x1b4, "Observed menu flag word");
    if (sub_140661540(event, 0)) {
        self->vf13(event);
        return;
    }
    if (sub_140661540(event, 1)) {
        self->vf14(event);
        return;
    }
    if (sub_140661540(event, 2)) {
        self->vf15(event);
        return;
    }
    if (sub_140661540(event, 3)) {
        self->vf16(event);
        return;
    }
    if (std::strcmp(event->name, "dialog_close_nodecide") == 0) {
        self->m_unk1b4 |= 0x40;
        dat_14158cf04 = 1;
    } else {
        self->vf17(event);
    }
}

// Existing client contract for the locale/text suffix; provider body is external.
const char* sub_1402b9940();

void OggyBase::SetMessageSourceFile(const char* path, int flags) {
    std::string file(path);
    file += "_";
    file += sub_1402b9940();
    file += ".msg";
    Battle::SetCharacterFile(&m_char_files, 0, file.c_str(), flags, 0x80);
}

// GUESS: caller-only contracts. Providers stay external. C586 reviews the
// generic +8 getter ICF alias at this MsgData callsite, not an account object.
extern "C" unsigned int sub_140043140(const Common::Message::MsgData* data);
int sub_1402baa00(int arg);
std::size_t sub_14066dc50(std::wstring* value, const wchar_t* pattern,
                         std::size_t position);

void sub_14066d890(OggyBase* self, int first, int, int third) {
    static_assert(offsetof(OggyBase, m_ui40) == 0x40, "Observed UI pointer offset");
    static_assert(offsetof(OggyBase, m_char_files) == 0x1b8, "Observed message file table offset");
    if (!self->m_ui40) {
        return;
    }
    sub_14066dbd0(self);
    const Common::Message::MsgData* data = static_cast<const Common::Message::MsgData*>(
        Battle::GetLoadedCharacterFile(&self->m_char_files, 0));
    if (!data) {
        return;
    }
    OggyManagerSlot12Object* target = sub_140790710()->vf12(first);
    int count = static_cast<int>(sub_140043140(data));
    target->vf00(count);
    for (int i = 0; i < count; ++i) {
        int mapped = i;
        const void* name = Common::Message::MsgData::GetName(data, i);
        const void* text = Common::Message::MsgData::GetText(data, i, 0);
        if (third && sub_1402baa00(0)) {
            std::wstring full_name(static_cast<const wchar_t*>(name));
            std::size_t position = sub_14066dc50(&full_name, L"_LITE", std::wstring::npos);
            if (position != std::wstring::npos) {
                std::wstring prefix(static_cast<const wchar_t*>(name));
                prefix.erase(position);
                for (int j = 0; j < count; ++j) {
                    const wchar_t* candidate = static_cast<const wchar_t*>(
                        Common::Message::MsgData::GetName(data, j));
                    if (prefix.size() != std::wcslen(candidate)) {
                        continue;
                    }
                    const wchar_t* prefix_chars = prefix.c_str();
                    bool equal = true;
                    for (std::size_t k = 0; k < prefix.size(); ++k) {
                        if (prefix_chars[k] != candidate[k]) {
                            equal = false;
                            break;
                        }
                    }
                    if (equal) {
                        mapped = j;
                        name = Common::Message::MsgData::GetName(data, j);
                        break;
                    }
                }
            }
        }
        target->vf02(mapped, name, text);
    }
    self->SetUiSlot20(1, first);
}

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

void OggyBaseSe::PlayIndexedMenuSound(int index) {
    static_assert(offsetof(OggyBaseSe, m_se_fields) + offsetof(FieldView, service_handle) == 0x1e0,
                  "Observed service handle offset");
    void* handle = m_se_fields.service_handle;
    if (handle) {
        sub_1403613f0(handle, s_menu_event_cues[index], 0, 0, 0, 0);
    }
}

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
