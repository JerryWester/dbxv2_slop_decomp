#include "Game/Common/CharaCustomSpec.h"
#include "XG/Heap.h"
#include <algorithm>

namespace XG { namespace Game { namespace Common {
CharaCustomSpec::CharaCustomSpec() {}
inline CharaCustomSpec::~CharaCustomSpec() {}
namespace {
inline float scaledValue(float minimum, float maximum, int level) {
    maximum = (std::max)(minimum, maximum);
    float fraction = 0.0f;
    if (level != 1) fraction = (std::min)(static_cast<float>(level - 1), 98.0f) * (1.0f / 98.0f);
    return (maximum - minimum) * fraction + minimum;
}
}
void CharaCustomSpec::Apply(PscSpec* output, int id, int level) const {
    if (id < 0) return;
    int count = static_cast<int>(GetTableEntryCount(0));
    for (int i = 0; i < count; ++i) {
        const CharaCustomSpecEntry* entry = static_cast<const CharaCustomSpecEntry*>(
            GetData2D(sizeof(CharaCustomSpecEntry), i, 0));
        if (entry == nullptr || id != entry->id) continue;
        level = (std::max)(level, 1);
        output->value18 = scaledValue(entry->range18[0], entry->range18[1], level);
        output->value20 = scaledValue(entry->range20[0], entry->range20[1], level);
        output->bits24 = entry->bits24;
        output->value34 = scaledValue(entry->range34[0], entry->range34[1], level);
        output->bits38 = entry->bits38;
        output->bits3c = entry->bits3c;
        output->bits40 = entry->bits40;
        output->bits44 = entry->bits44;
        output->bits48 = entry->bits48;
        output->bits70 = entry->bits70;
        output->bits74 = entry->bits74;
        output->bits78 = entry->bits78;
        output->bits7c = entry->bits7c;
        output->value50 = scaledValue(entry->range50[0], entry->range50[1], level);
        output->value54 = scaledValue(entry->range54[0], entry->range54[1], level);
        output->value58 = scaledValue(entry->range58[0], entry->range58[1], level);
        output->value5c = scaledValue(entry->range5c[0], entry->range5c[1], level);
        output->bits60 = entry->bits60;
        output->bits64 = entry->bits64;
        output->bits68 = entry->bits68;
        output->bits6c = entry->bits6c;
        output->bitsc4 = entry->bitsc4;
        break;
    }
}
}}}
