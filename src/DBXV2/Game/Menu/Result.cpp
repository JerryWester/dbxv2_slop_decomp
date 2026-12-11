#include "Game/Menu/Result.h"
#include "Game/Menu/ButtonGuide.h"
#include "Game/Menu/CmnDialog.h"
#include "Game/Menu/LobbyMenu.h"
#include "Game/Menu/MenuOption.h"
#include "Game/Menu/PopupGetItem.h"
#include "Game/Menu/ResultPopup.h"

namespace XG {
namespace Game {
namespace Menu {

void sub_1402c8040(OggyBase* self, int index, const char* path, int flags, int resolve);
void sub_1402c83e0(OggyBase* self, int first, int second);
void sub_1402c83f0(OggyBase* self, int index, int value);
void sub_14066d620(OggyBase* self, const char* path, int flags);
void sub_140656490(OggyBase* guide, int index, int first, int second);
void sub_14065f710(OggyBase* window, const std::wstring& text);
void sub_140240090();
void sub_1405cd900(Result* self);
// dat_1414bcff8: the RESULT iggy and iggytex paths.
extern const char* const g_result_resources[2];

Result::Result(void* owner)
    : OggyBaseSe(2, 0x131),
      m_unk1f0(0),
      m_unk1f4(0),
      m_unk1f8(0),
      m_page1fc(0),
      m_row200(0),
      m_unk204(-1),
      m_flag208(0),
      m_unk20c(0),
      m_unk210(0),
      m_unk214(-1),
      m_unk14e4(0),
      m_unk14e8(0),
      m_unk14ec(0),
      m_unk14f0(0),
      m_unk14f4(0),
      m_unk14f8(0),
      m_unk14fc(0),
      m_child1500(nullptr),
      m_child1508(nullptr),
      m_child1510(nullptr),
      m_child1518(nullptr),
      m_child1520(nullptr),
      m_child1528(nullptr),
      m_child1530(nullptr),
      m_child1538(nullptr),
      m_child1540(nullptr),
      m_child1548(nullptr),
      m_child1550(nullptr),
      m_child1558(nullptr),
      m_child1560(nullptr),
      m_child1568(nullptr),
      m_child1570(nullptr),
      m_child1578(nullptr) {
    m_owner1580 = owner;
    for (int i = 0; i < 2; ++i) {
        sub_1402c8040(this, i, g_result_resources[i], 1, 1);
    }
    sub_1402c83e0(this, 0, 1);
    sub_14066d620(this, "data/msg/result_text", 1);
    OggyBase::vf05();
    m_child1500 = reinterpret_cast<OggyBase*>(new (nullptr, -1, nullptr) TitleCmn(0, 1));
    m_child1508 = new (nullptr, -1, nullptr) ButtonGuide();
    sub_140656490(m_child1508, 0, 0, 0);
    m_child1518 = new (nullptr, -1, nullptr) ResultPopup();
    m_child1520 = new (nullptr, -1, nullptr) ResultPopup();
    m_child1528 = new (nullptr, -1, nullptr) PopupGetItem();
    m_child1530 = new (nullptr, -1, nullptr) PopupEventScore();
    m_child1510 = new (nullptr, -1, nullptr) LevelUp();
    m_child1548 = new (nullptr, -1, nullptr) CmnGuideWindow(0, L"");
    m_child1550 = new (nullptr, -1, nullptr) CmnDialog();
    m_child1558 = new (nullptr, -1, nullptr) CmnDialog();
    m_child1560 = new (nullptr, -1, nullptr) CmnDialog();
    m_child1568 = new (nullptr, -1, nullptr) CmnDialog();
    m_child1570 = new (nullptr, -1, nullptr) PopupGetItem();
    m_state218.Reset();
    static_assert(sizeof(Result) == 0x1590, "observed allocation");
}

// Releases one owned child and clears the slot, in the order the original
// destructor uses (not declaration order).
#define RESULT_RELEASE(p) \
    if ((p) != nullptr) { \
        delete (p);       \
        (p) = nullptr;    \
    }

Result::~Result() {
    RESULT_RELEASE(m_child1500);
    RESULT_RELEASE(m_child1508);
    RESULT_RELEASE(m_child1510);
    RESULT_RELEASE(m_child1518);
    RESULT_RELEASE(m_child1520);
    RESULT_RELEASE(m_child1540);
    RESULT_RELEASE(m_child1528);
    RESULT_RELEASE(m_child1530);
    RESULT_RELEASE(m_child1578);
    RESULT_RELEASE(m_child1548);
    RESULT_RELEASE(m_child1538);
    RESULT_RELEASE(m_child1550);
    RESULT_RELEASE(m_child1558);
    RESULT_RELEASE(m_child1560);
    RESULT_RELEASE(m_child1568);
    RESULT_RELEASE(m_child1570);
}

#undef RESULT_RELEASE

#define RESULT_DRAW(p) \
    if ((p) != nullptr) (p)->vf11(ctx);

void Result::vf11(Eva::EmDrawContext* ctx) {
    OggyBase::vf11(ctx);
    RESULT_DRAW(m_child1500);
    RESULT_DRAW(m_child1508);
    RESULT_DRAW(m_child1510);
    RESULT_DRAW(m_child1518);
    RESULT_DRAW(m_child1520);
    RESULT_DRAW(m_child1540);
    RESULT_DRAW(m_child1528);
    RESULT_DRAW(m_child1530);
    RESULT_DRAW(m_child1578);
    RESULT_DRAW(m_child1548);
    RESULT_DRAW(m_child1538);
    RESULT_DRAW(m_child1550);
    RESULT_DRAW(m_child1558);
    RESULT_DRAW(m_child1560);
    RESULT_DRAW(m_child1568);
    RESULT_DRAW(m_child1570);
}

#undef RESULT_DRAW

void Result::vf17(const OggyEventPrefix* event) {
    if (event->value_count < 1) return;
    const auto* numbers = reinterpret_cast<const EventNumbersPrefix*>(event);
    int type = static_cast<int>(event->first_number);
    int value = static_cast<int>(numbers->second_number);
    switch (type) {
        case 0:
            if (m_state218.m_pages88.size() > 1) {
                ++m_page1fc;
                sub_1402c83f0(this, 4, 1);
            }
            sub_1402c83f0(this, 8, 1);
            break;
        case 1: {
            int count = static_cast<int>(m_state218.m_pages88.size());
            if (m_page1fc < count - 1) {
                m_page1fc = count - 1;
                sub_1402c83f0(this, 4, 1);
            }
            sub_1402c83f0(this, 8, 1);
            break;
        }
        case 2:
            sub_1405cd900(this);
            break;
        case 3:
            m_row200 = value;
            if (static_cast<unsigned int>(value) <= 35) {
                const std::wstring& text = m_slots60[value].m_str20;
                if (m_child1548 != nullptr) sub_14065f710(m_child1548, std::wstring(text.c_str()));
            }
            break;
        case 4:
            m_flag208 = 1;
            break;
        case 5:
            sub_140240090();
            break;
    }
}

}  // namespace Menu
}  // namespace Game
}  // namespace XG
