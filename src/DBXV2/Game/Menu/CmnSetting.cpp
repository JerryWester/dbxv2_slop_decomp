#include "XG/Heap.h"
#include "Game/Menu/CmnSetting.h"

namespace XG { namespace Game { namespace Menu {
// GUESS: helper/global names. Bodies and storage stay external.
int sub_1402c7cd0(Common::OggyBase* self, int mask);  // nonzero if a flag of mask is set
void sub_1402c8040(OggyBase* self, int index, const char* path, int flags, int resolve);
void sub_1402c83e0(OggyBase* self, int first, int second);
void sub_1402c83f0(OggyBase* self, int index, int value);
void sub_1402c82a0(OggyBase* self, int index, unsigned int value);
void sub_1402c8340(OggyBase* self, int index, const wchar_t* text);
void sub_14066d620(OggyBase* self, const char* path, int flags);
int sub_14066d5a0(OggyBase* self);
void sub_14066d890(OggyBase* self, int first, int second, int third);

extern const char* g_cmn_setting_files[2];  // dat_1414bf958: iggy pair

CmnSetting::CmnSetting(const char* message_file) : OggyBaseSe(2, 41), m_link208(nullptr) {
    for (int i = 0; i < 2; ++i) {
        sub_1402c8040(this, i, g_cmn_setting_files[i], 1, 0);
    }
    sub_1402c83e0(this, 0, 1);
    if (message_file != nullptr) {
        sub_14066d620(this, message_file, 1);
    }
    OggyBase::vf05();
}

void CmnSetting::AddEntry(const CmnSettingEntry& entry) {
    if (entry.label == nullptr || entry.options.empty()) {
        return;
    }
    for (std::vector<const wchar_t*>::const_iterator it = entry.options.begin();
         it != entry.options.end(); ++it) {
        if (*it == nullptr) {
            return;
        }
    }
    CmnSettingEntry item = {entry.label, entry.options, entry.selection < 0 ? 0 : entry.selection};
    m_entries1f0.push_back(item);
}

void CmnSetting::vf15(const OggyEventPrefix* event) {
    OggyBase::vf15(event);
    sub_1402c83f0(this, 1, 1);
}

void CmnSetting::vf14(const OggyEventPrefix* event) {
    OggyBase::vf14(event);
    sub_1402c83f0(this, 1, 1);
}

void CmnSetting::vf17(const OggyEventPrefix* event) {
    if (event->value_count < 1) {
        return;
    }
    const EventNumbersPrefix* numbers = reinterpret_cast<const EventNumbersPrefix*>(event);
    const int row = static_cast<int>(numbers->first.first_number);
    if (static_cast<unsigned int>(row) > 9) {
        return;
    }
    m_entries1f0[row].selection = static_cast<int>(numbers->second_number);
    UpdateRow(row);
    if (m_link208 != nullptr) {
        const int linked = m_link208(&m_entries1f0, row);
        if (linked != -1) {
            UpdateRow(linked);
        }
    }
}

int CmnSetting::IsEnded() {
    return sub_1402c7cd0(this, 1);
}

void CmnSetting::Refresh() {
    if (sub_14066d5a0(this)) {
        return;
    }
    if (m_entries1f0.empty()) {
        return;
    }
    for (int i = 0; i < static_cast<int>(m_entries1f0.size()); ++i) {
        sub_1402c8340(this, i + 1, GetLabel(i));
        UpdateRow(i);
    }
    sub_1402c82a0(this, 0, static_cast<int>(m_entries1f0.size()));
}

void CmnSetting::SetLinkCallback(LinkCallback callback) {
    m_link208 = callback;
}

void CmnSetting::vf09(float elapsed) {
    if (sub_14066d5a0(this)) {
        return;
    }
    if (m_ui40 == nullptr) {
        if (OggyBase::vf07()) {
            OggyBase::vf08(1, -1, -1);
            sub_14066d890(this, 3, 0, 0);
        }
    } else {
        OggyBase::vf09(elapsed);
    }
}

void CmnSetting::UpdateRow(int row) {
    sub_1402c82a0(this, row + 11, GetOptionCount(row));
    sub_1402c8340(this, row + 21, GetSelectedText(row));
    sub_1402c82a0(this, row + 31, m_entries1f0[row].selection);
}
}}}  // namespace XG::Game::Menu
