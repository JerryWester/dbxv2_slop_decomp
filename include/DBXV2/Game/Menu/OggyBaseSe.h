#pragma once
#include "Game/Menu/OggyBase.h"
#include <cstddef>

namespace XG {
namespace Game {
namespace Menu {
// GUESS: name. Only the borrowed callback record's accessed prefix is known;
// this is not an allocation size or a recovered middleware value definition.
struct OggyEventPrefix {
    const char* name;  // GUESS: borrowed name, observed by the UI callback.
    unsigned char opaque08[8];
    int value_count;
    unsigned char opaque14[4];
    int value_type;  // Observed numeric tag checked by LobbyMenu slot14.
    unsigned char opaque1c[0x0c];
    double first_number;
};
static_assert(offsetof(OggyEventPrefix, name) == 0, "event name");
static_assert(offsetof(OggyEventPrefix, value_count) == 0x10, "event count");
static_assert(offsetof(OggyEventPrefix, value_type) == 0x18, "event type");
static_assert(offsetof(OggyEventPrefix, first_number) == 0x28, "event number");
static_assert(sizeof(OggyEventPrefix) == 0x30, "unchanged borrowed event prefix");
// Two-number event view (TtlMenuTopMenu and EditComment slot17).
struct EventNumbersPrefix {
    OggyEventPrefix first;
    unsigned char unknown30[0x18];
    double second_number;
};
static_assert(offsetof(EventNumbersPrefix, second_number) == 0x48, "second event number");

class OggyBaseSe : public OggyBase {
public:
    OggyBaseSe(int file_count, int slot_count);
    ~OggyBaseSe() override;
    void vf16(const OggyEventPrefix* event) override;

protected:
    // GUESS: uses the existing cue table with an unchecked signed index.
    void PlayIndexedMenuSound(int index);  // 0x14066d7e0

    // Required access prefix, not a recovered complete base layout. The
    // service handle occupies +0x1e0..+0x1e7. DArtBookMenu's RTTI places a
    // separate nonempty procedure base at +0x1f0 (#452), bounding this view.
    // Exact original extent/alignment and the remaining bytes are unknown.
    struct FieldView {
        unsigned char opaque00[8];
        void* service_handle;
        unsigned char opaque10[8];
    };
    FieldView m_se_fields;
    static_assert(sizeof(FieldView) == 0x18, "bounded sound-menu prefix");
};
static_assert(sizeof(OggyBaseSe) <= 0x1f0, "separate procedure base at +0x1f0");
}  // namespace Menu
}  // namespace Game
}  // namespace XG
