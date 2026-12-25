#pragma once
#include <cstring>
#include <cstddef>
#include "Game/Menu/OggyBaseSe.h"

namespace XG { namespace Game {
namespace Menu { class ButtonGuide; }
namespace Battle {

// Observed value record; original names and the middle field's meaning unknown.
struct AllstarHUDRecord {
    AllstarHUDRecord() : m_id00(-1), m_unknown04(0.0f), m_kind08(0) {}
    int m_id00;
    float m_unknown04;
    int m_kind08;
};

struct AllstarHUDData {
    int m_value00 = 0;
    int m_value04 = 0;
    float m_profiles08[2][5][12];
    short m_ids1e8[2][5];
    AllstarHUDRecord m_records1fc[2][5];
};

// Native RTTI identifies Menu::OggyBaseSe. Allocation0x480; only the observed
// layout/interface and owned guide are recovered. Original alignment is unknown.
class AllstarHUD : public Menu::OggyBaseSe {
public:
    AllstarHUD();
    ~AllstarHUD() override;
    void vf09(float elapsed) override;
    void vf11(Eva::EmDrawContext* ctx) override;
    void vf13(const Menu::OggyEventPrefix* event) override;
    void vf14(const Menu::OggyEventPrefix* event) override;
    void vf17(const Menu::OggyEventPrefix* event) override;
    void ApplyData(const AllstarHUDData* data);
    const char* GetLabel(int index);

    // Accessed layout view, without claiming original access control or names.
    unsigned int m_state1f0;
    int m_selection1f4;
    float m_elapsed1f8;
    AllstarHUDData m_data1fc;
    Menu::ButtonGuide* m_guide470;
    unsigned char m_unknown478[8];
};
static_assert(sizeof(AllstarHUDRecord) == 12, "record stride");
static_assert(sizeof(AllstarHUDData) == 0x274, "observed late value copy");
static_assert(offsetof(AllstarHUDData, m_profiles08) == 8, "profile start");
static_assert(offsetof(AllstarHUDData, m_ids1e8) == 0x1e8, "ID arrays");
static_assert(offsetof(AllstarHUDData, m_records1fc) == 0x1fc, "record arrays");
static_assert(offsetof(AllstarHUD, m_state1f0) == 0x1f0, "derived field start");
static_assert(offsetof(AllstarHUD, m_data1fc) == 0x1fc, "data block");
static_assert(offsetof(AllstarHUD, m_guide470) == 0x470, "owned guide");
static_assert(sizeof(AllstarHUD) == 0x480, "observed allocation");

}}}
