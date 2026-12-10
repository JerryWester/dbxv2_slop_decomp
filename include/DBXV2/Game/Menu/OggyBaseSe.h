#pragma once
#include "Game/Menu/OggyBase.h"
#include <cstddef>

namespace XG {
namespace Game {
namespace Menu {
// GUESS: name. Only the borrowed callback record's accessed prefix is known;
// this is not an allocation size or a recovered middleware value definition.
struct OggyEventPrefix {
    unsigned char opaque00[0x10];
    int value_count;
    unsigned char opaque14[0x14];
    double first_number;
};
static_assert(offsetof(OggyEventPrefix, value_count) == 0x10, "event count");
static_assert(offsetof(OggyEventPrefix, first_number) == 0x28, "event number");

class OggyBaseSe : public OggyBase {
public:
    OggyBaseSe(int file_count, int slot_count);
    ~OggyBaseSe() override;
    void vf16(const OggyEventPrefix* event) override;

protected:
    // Preserve the legacy access window used by existing descendants. Only
    // the opaque service handle at +0x1e0 is typed here. Complete base extent,
    // remaining field ownership and alignment are still unresolved (#400).
    struct FieldView {
        unsigned char opaque00[8];
        void* service_handle;
        unsigned char opaque10[0x48];
    };
    union {
        unsigned char m_se_pad[0x58];
        FieldView m_se_fields;
    };
    static_assert(sizeof(FieldView) == 0x58, "unchanged access window");
};
}  // namespace Menu
}  // namespace Game
}  // namespace XG
