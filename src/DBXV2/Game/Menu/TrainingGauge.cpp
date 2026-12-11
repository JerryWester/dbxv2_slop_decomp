#include "XG/Heap.h"
#include "Game/Menu/TrainingGauge.h"
#include <cstddef>

namespace XG { namespace Game { namespace Menu {
static_assert(offsetof(TrainingGauge, m_kind1f0) == 0x1f0, "gauge kind");

// GUESS: external helper/global names.
extern const char* const g_training_gauge_files[2];  // dat_1414be3b8: CMN_SYUREN.iggy, .iggytex
void sub_1402c8040(OggyBase* self, int index, const char* path, int flags, int resolve);
void sub_1402c83e0(OggyBase* self, int first, int second);
void sub_1402c82a0(OggyBase* self, int index, unsigned int value);
void sub_14066d620(OggyBase* self, const char* path, int flags);
void sub_14066d890(OggyBase* self, int first, int second, int third);
int sub_14066d5a0(OggyBase* self);

TrainingGauge::TrainingGauge(int kind) : OggyBaseSe(2, 4), m_kind1f0(kind) {
    for (int i = 0; i < 2; ++i) {
        sub_1402c8040(this, i, g_training_gauge_files[i], 1, 1);
    }
    sub_1402c83e0(this, 0, 1);
    sub_14066d620(this, "data/msg/record_text", 1);
    OggyBase::vf05();
}

void TrainingGauge::SetLevel(int level, int experience) {
    sub_1402c82a0(this, 0, m_kind1f0);
    sub_1402c82a0(this, 1, level);
    int thresholds[7] = {0, 100, 250, 450, 700, 1000, 1350};
    int percent = 100;
    if (level != 1) {
        int index = 6 - level;
        int base = thresholds[index];
        int value = static_cast<int>(static_cast<float>(experience - base) /
                                     static_cast<float>(thresholds[index + 1] - base) * 100.0f);
        if (value < 100) {
            if (value > 0) {
                percent = value;
            } else {
                percent = 0;
            }
        }
    }
    sub_1402c82a0(this, 2, percent);
}

void TrainingGauge::vf09(float elapsed) {
    if (sub_14066d5a0(this)) {
        return;
    }
    if (m_ui40 == nullptr) {
        if (OggyBase::vf07()) {
            OggyBase::vf08(0, -1, -1);
            sub_14066d890(this, 4, 0, 0);
        }
    } else {
        OggyBase::vf09(elapsed);
    }
}
}}}  // namespace XG::Game::Menu
