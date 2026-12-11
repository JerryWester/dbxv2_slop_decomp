#include "XG/Heap.h"
#include "Game/Battle/TtlBtlHudResult.h"
#include "Game/Menu/ButtonGuide.h"
#include "Game/Menu/CmnDialog.h"
#include "Game/Menu/LobbyMenu.h"
#include "Game/Common/FrameTiming.h"
#include <cstdint>

// The temporary captions call the SDK's out-of-line C-string assign.
namespace std {
extern template basic_string<wchar_t>& basic_string<wchar_t>::assign(const wchar_t*);
}

namespace XG { namespace Game {
namespace Menu {
int sub_1403613f0(void* handle, int cue, int priority, int mode, int unused, int flags);
}
namespace Battle {
void sub_1402c8040(Menu::OggyBase* self, int index, const char* path, int flags, int resolve);
void sub_1402c83e0(Menu::OggyBase* self, int first, int second);
void sub_14066d620(Menu::OggyBase* self, const char* path, int flags);
// dat_1414c3e00: "data/ui/iggy/ttl/RESULT.iggy", "data/ui/iggy/ttl/RESULT.iggytex".
extern const char* const g_ttl_btl_hud_result_resources[2];
void sub_14065f710(HudResultOwned* text, const std::wstring& value);
void sub_1405cec50(HudResultOwned* list, std::vector<HudResultEntry14>* rewards);
void sub_140890a30(TtlBtlHudResult* self);
void sub_1402c83f0(Menu::OggyBase* self, int index, int value);
void sub_1402c82a0(Menu::OggyBase* self, int index, unsigned int value);
int sub_1402c7cd0(Menu::OggyBase* self, int index);
void sub_14066d830(Menu::OggyBase* self, int first, int second);
int sub_14066d5a0(Menu::OggyBase* self);
int sub_14066d590(Menu::OggyBase* self);
int sub_14066d5a0(HudResultOwned* child);
void sub_14065f670(HudResultOwned* text);
void sub_14065f550(HudResultOwned* text);
void sub_1405cec40(HudResultOwned* list, void* data);
void sub_1405cec30(HudResultOwned* list);
void sub_1408a6ff0(HudResultOwned* header, int first, int second);
void sub_1408a6f90(HudResultOwned* header);
void sub_140656490(HudResultOwned* guide, int index, int first, int second);
void sub_1408806d0(HudResultOwned* pages, int from, int to);
int sub_1404c3b10(HudResultOwned* pages);
void sub_14053d200(HudResultOwned* panel);
void sub_140675830(HudResultOwned* panel);
int sub_140676080(HudResultOwned* panel);
void sub_1404e9640(HudResultOwned* dialog, int type, const wchar_t* text, int buttons, std::uintptr_t first,
                   std::uintptr_t second, int third, int fourth, int fifth);
void sub_1404e94c0(HudResultOwned* dialog);
void sub_14088fd60(TtlBtlHudResult* self);
void sub_14088f910(TtlBtlHudResult* self);
void sub_140890400(TtlBtlHudResult* self);
void sub_14088fcb0(TtlBtlHudResult* self);
void sub_1408908c0(TtlBtlHudResult* self);
void sub_140890c90(TtlBtlHudResult* self);
void sub_140890670(TtlBtlHudResult* self);
void sub_140890bb0(TtlBtlHudResult* self);
void sub_140890830(TtlBtlHudResult* self);
extern void* dat_141581440;
void* sub_140918480(void* loader);
float sub_140918490(void* loader);
void sub_140919bc0(void* loader);
void* sub_140113d60(void* adapter, int index);  // FileLoaderAdapter slot 4
const wchar_t* sub_14090bed0(void* messages, int file, const wchar_t* key);
int sub_14076b3f0();
// Object returned by sub_14076ac50: only slots 69, 70 and 74 are used here.
class HudResultMovie {
public:
    virtual void vf00();
    virtual void vf01();
    virtual void vf02();
    virtual void vf03();
    virtual void vf04();
    virtual void vf05();
    virtual void vf06();
    virtual void vf07();
    virtual void vf08();
    virtual void vf09();
    virtual void vf10();
    virtual void vf11();
    virtual void vf12();
    virtual void vf13();
    virtual void vf14();
    virtual void vf15();
    virtual void vf16();
    virtual void vf17();
    virtual void vf18();
    virtual void vf19();
    virtual void vf20();
    virtual void vf21();
    virtual void vf22();
    virtual void vf23();
    virtual void vf24();
    virtual void vf25();
    virtual void vf26();
    virtual void vf27();
    virtual void vf28();
    virtual void vf29();
    virtual void vf30();
    virtual void vf31();
    virtual void vf32();
    virtual void vf33();
    virtual void vf34();
    virtual void vf35();
    virtual void vf36();
    virtual void vf37();
    virtual void vf38();
    virtual void vf39();
    virtual void vf40();
    virtual void vf41();
    virtual void vf42();
    virtual void vf43();
    virtual void vf44();
    virtual void vf45();
    virtual void vf46();
    virtual void vf47();
    virtual void vf48();
    virtual void vf49();
    virtual void vf50();
    virtual void vf51();
    virtual void vf52();
    virtual void vf53();
    virtual void vf54();
    virtual void vf55();
    virtual void vf56();
    virtual void vf57();
    virtual void vf58();
    virtual void vf59();
    virtual void vf60();
    virtual void vf61();
    virtual void vf62();
    virtual void vf63();
    virtual void vf64();
    virtual void vf65();
    virtual void vf66();
    virtual void vf67();
    virtual void vf68();
    virtual int vf69(int index);                   // +0x228
    virtual void vf70(int index, float time);      // +0x230
    virtual void vf71();
    virtual void vf72();
    virtual void vf73();
    virtual void vf74(unsigned int frames);        // +0x250
};
HudResultMovie* sub_14076ac50();
struct HudResultAudio {
    unsigned char unknown00[0x27cc0];
    unsigned char state27cc0[8];
};
struct HudResultSystem {
    unsigned char unknown00[0x4a58];
    HudResultAudio* audio4a58;
};
extern HudResultSystem* dat_1415681c0;
int sub_14024b8d0(void* state);
void sub_1401b8e10(HudResultAudio* audio, int flag, int value);
void sub_1401b8430(HudResultAudio* audio, int first, int second);
extern int dat_1410e0b28;
// Child menus expose their own state at +0x1f0.
struct HudChildStatePrefix {
    unsigned char unknown00[0x1f0];
    int state1f0;
};

TtlBtlHudResult::TtlBtlHudResult(void* owner, void* context)
    : Menu::OggyBaseSe(2, 0xa4),
      m_time1f0(0.0f),
      m_kind1f4(0),
      m_mode1f8(0),
      m_page1fc(0),
      m_previous_page200(-1),
      m_row204(0),
      m_result208(-1),
      m_flag20c(0),
      m_flag210(0),
      m_pending214(0),
      m_pending218(0),
      m_framesbd8(0),
      m_unknownbdc(0),
      m_unknownbe0(nullptr),
      m_childbe8(nullptr),
      m_childbf0(nullptr),
      m_childbf8(nullptr),
      m_childc00(nullptr),
      m_childc08(nullptr),
      m_childc10(nullptr),
      m_childc18(nullptr),
      m_childc28(nullptr),
      m_ownerc30(owner),
      m_contextc38(context) {
    for (int i = 0; i < 2; ++i) {
        sub_1402c8040(this, i, g_ttl_btl_hud_result_resources[i], 1, 1);
    }
    sub_1402c83e0(this, 0, 1);
    sub_14066d620(this, "data/msg/ttl_menu_result", 1);
    OggyBase::vf05();
    m_childbe8 = reinterpret_cast<HudResultOwned*>(new (nullptr, -1, nullptr) Menu::TtlMenuCommonTitle());
    m_childbf8 = reinterpret_cast<HudResultOwned*>(new (nullptr, -1, nullptr) Menu::ButtonGuide());
    sub_140656490(m_childbf8, 0, 0, 0);
    m_childc00 = reinterpret_cast<HudResultOwned*>(new (nullptr, -1, nullptr) Menu::ResultPopup());
    m_childbf0 = reinterpret_cast<HudResultOwned*>(new (nullptr, -1, nullptr) TtlBtlHudLevelUp());
    m_childc10 = reinterpret_cast<HudResultOwned*>(new (nullptr, -1, nullptr) Menu::CmnGuideWindow(0, L""));
    m_childc20 = reinterpret_cast<HudResultOwned*>(new (nullptr, -1, nullptr) Menu::PopupGetItem());
    m_childc28 = reinterpret_cast<HudResultOwned*>(new (nullptr, -1, nullptr) Menu::CmnDialog());
    m_state220.Reset();
}

TtlBtlHudResult::~TtlBtlHudResult() {
    if (m_childbe8 != nullptr) {
        delete m_childbe8;
        m_childbe8 = nullptr;
    }
    if (m_childbf8 != nullptr) {
        delete m_childbf8;
        m_childbf8 = nullptr;
    }
    if (m_childbf0 != nullptr) {
        delete m_childbf0;
        m_childbf0 = nullptr;
    }
    if (m_childc00 != nullptr) {
        delete m_childc00;
        m_childc00 = nullptr;
    }
    if (m_childc08 != nullptr) {
        delete m_childc08;
        m_childc08 = nullptr;
    }
    if (m_childc18 != nullptr) {
        delete m_childc18;
        m_childc18 = nullptr;
    }
    if (m_childc10 != nullptr) {
        delete m_childc10;
        m_childc10 = nullptr;
    }
    if (m_childc20 != nullptr) {
        delete m_childc20;
        m_childc20 = nullptr;
    }
    if (m_childc28 != nullptr) {
        delete m_childc28;
        m_childc28 = nullptr;
    }
}

void TtlBtlHudResult::vf17(const Menu::OggyEventPrefix* event) {
    if (event->value_count < 1) return;
    const auto* numbers = reinterpret_cast<const Menu::EventNumbersPrefix*>(event);
    int type = static_cast<int>(event->first_number);
    int value = static_cast<int>(numbers->second_number);
    switch (type) {
        case 0:
            if (m_state220.pages.size() > 1) {
                ++m_page1fc;
                sub_1402c83f0(this, 4, 1);
            }
            sub_1402c83f0(this, 8, 1);
            break;
        case 1: {
            int last = static_cast<int>(m_state220.pages.size()) - 1;
            if (m_page1fc < last) {
                m_previous_page200 = m_page1fc;
                m_page1fc = last;
                sub_1402c83f0(this, 4, 1);
            }
            sub_1402c83f0(this, 8, 1);
            break;
        }
        case 2:
            if (m_mode1f8 == 2) break;
            m_mode1f8 = 2;
            if (m_childc10 != nullptr) sub_14065f710(m_childc10, std::wstring(L" "));
            if (static_cast<int>(m_state220.rewards.size()) <= 0 || m_childc00 == nullptr) {
                sub_140890a30(this);
            } else {
                sub_1405cec50(m_childc00, &m_state220.rewards);
            }
            break;
        case 3:
            m_row204 = value;
            if (static_cast<unsigned int>(value) > 19) break;
            if (m_childc10 != nullptr) sub_14065f710(m_childc10, std::wstring(m_rows3c8[value].m_str20.c_str()));
            break;
        case 4:
            m_flag20c = 1;
            break;
    }
}

void TtlBtlHudResult::vf11(Eva::EmDrawContext* context) {
    OggyBase::vf11(context);
    if (m_childbe8 != nullptr) m_childbe8->vf11(context);
    if (m_childbf8 != nullptr) m_childbf8->vf11(context);
    if (m_childbf0 != nullptr) m_childbf0->vf11(context);
    if (m_childc00 != nullptr) m_childc00->vf11(context);
    if (m_childc08 != nullptr) m_childc08->vf11(context);
    if (m_childc18 != nullptr) m_childc18->vf11(context);
    if (m_childc10 != nullptr) m_childc10->vf11(context);
    if (m_childc20 != nullptr) m_childc20->vf11(context);
    if (m_childc28 != nullptr) m_childc28->vf11(context);
}
void TtlBtlHudResult::vf09(float elapsed) {
    if (m_childc10 != nullptr) m_childc10->vf09(elapsed);
    if (m_ui40 == nullptr) {
        if (!OggyBase::vf07()) return;
        if (m_childbe8 != nullptr && !m_childbe8->vf07()) return;
        if (m_childbf8 != nullptr && !m_childbf8->vf07()) return;
        if (m_childbf0 != nullptr && !m_childbf0->vf07()) return;
        if (m_childc00 != nullptr && !m_childc00->vf07()) return;
        if (m_childc08 != nullptr && !m_childc08->vf07()) return;
        if (m_childc10 != nullptr && !m_childc10->vf07()) return;
        if (m_childc20 != nullptr && !m_childc20->vf07()) return;
        OggyBase::vf08(1, -1, -1);
        if (m_childc00 != nullptr) sub_1405cec40(m_childc00, sub_140113d60(sub_140918480(dat_141581440), 6));
        if (m_childc10 != nullptr) sub_14065f670(m_childc10);
        return;
    }
    if (m_mode1f8 == 0) {
        m_mode1f8 = 1;
        switch (m_kind1f4) {
            case 0:
                sub_14088fd60(this);
                break;
            case 1:
                sub_14088f910(this);
                break;
            case 2:
                sub_14088f910(this);
                break;
            case 3:
                sub_140890400(this);
                break;
            case 4:
                sub_14088f910(this);
                break;
        }
        if (m_childbe8 != nullptr) sub_1408a6ff0(m_childbe8, 0x14, -2);
        if (m_childbf8 != nullptr) sub_140656490(m_childbf8, 0xb, 0, 0);
    }
    m_time1f0 += Common::GetFrameDelta();
    if (sub_1402c7cd0(this, 2) && !(m_time1f0 <= 14.0f)) sub_14066d830(this, 1, 1);
    OggyBase::vf09(elapsed);
    if (m_childbe8 != nullptr) m_childbe8->vf09(elapsed);
    if (m_childbf8 != nullptr) m_childbf8->vf09(elapsed);
    if (m_childbf0 != nullptr) m_childbf0->vf09(elapsed);
    if (m_childc00 != nullptr) m_childc00->vf09(elapsed);
    if (m_childc18 != nullptr) m_childc18->vf09(elapsed);
    if (m_childc08 != nullptr) m_childc08->vf09(elapsed);
    if (m_childc20 != nullptr) m_childc20->vf09(elapsed);
    switch (m_mode1f8) {
        case 1:
            if (sub_1402c7cd0(this, 4) && m_childbf0 != nullptr) {
                int page = m_page1fc;
                HudResultEntry0c* pages = m_state220.pages.data();
                sub_1408806d0(m_childbf0, pages[m_previous_page200 >= 0 ? m_previous_page200 : page - 1].id00,
                              pages[page].id00);
                sub_1402c83f0(this, 4, 0);
                sub_1402c82a0(this, 0xb, pages[page].id00);
            }
            if (sub_1402c7cd0(this, 8) && m_childbf0 != nullptr && sub_1404c3b10(m_childbf0)) {
                sub_14088fcb0(this);
                sub_1402c83f0(this, 8, 0);
            }
            break;
        case 2:
            if (m_childc00 == nullptr) {
                sub_140890830(this);
            } else if (!sub_14066d5a0(m_childc00)) {
                if (m_flag20c != 0) sub_1405cec30(m_childc00);
            } else {
                sub_140890a30(this);
            }
            break;
        case 3:
            if (sub_14066d5a0(m_childc18)) {
                if (m_childc18 != nullptr) {
                    delete m_childc18;
                    m_childc18 = nullptr;
                }
                sub_1408908c0(this);
            } else if (m_flag20c != 0) {
                sub_14053d200(m_childc18);
            }
            break;
        case 4:
            if (!sub_14066d5a0(m_childc18)) {
                if (m_flag20c != 0) sub_14053d200(m_childc18);
                break;
            }
            if (m_childc18 != nullptr) {
                delete m_childc18;
                m_childc18 = nullptr;
            }
            m_mode1f8 = 5;
            if (m_childc20 == nullptr) {
                sub_140890c90(this);
            } else {
                sub_140890670(this);
            }
            break;
        case 5:
            if (m_childc20 != nullptr) {
                if (reinterpret_cast<HudChildStatePrefix*>(m_childc20)->state1f0 == 0) {
                    sub_140890670(this);
                    break;
                }
                if (!sub_14066d5a0(m_childc20)) {
                    if (m_flag20c != 0) sub_140675830(m_childc20);
                    break;
                }
            }
            sub_140890c90(this);
            break;
        case 6:
            if (m_childc28 == nullptr) break;
            m_childc28->vf09(0.0f);
            if (!sub_14066d5a0(m_childc28)) break;
            if (m_kind1f4 != 0) {
                sub_140890830(this);
            } else {
                sub_140890bb0(this);
            }
            break;
        case 7: {
            HudResultAudio* audio = dat_1415681c0->audio4a58;
            if (sub_14024b8d0(audio->state27cc0)) break;
            if (m_pending214 != 0) {
                sub_1401b8e10(audio, 0x800, 0);
                m_pending214 = 0;
            }
            if (m_pending218 != 0) {
                sub_1401b8430(audio, 1, 1);
                m_pending218 = 0;
            }
            if (m_childbf8 != nullptr) sub_140656490(m_childbf8, 0xb, 0, 0);
            sub_140890830(this);
            break;
        }
        case 8:
            if (m_childc08 != nullptr) {
                if (!sub_14066d5a0(m_childc08) && m_flag20c == 0) break;
                if (sub_140676080(m_childc08) == 4) m_flag210 = 1;
            } else {
                Menu::sub_1403613f0(m_se_fields.service_handle, dat_1410e0b28, 0, 0, 0, 0);
            }
            m_mode1f8 = 9;
            if (m_result208 < 0) {
                m_mode1f8 = 10;
                if (m_childc10 != nullptr) sub_14065f550(m_childc10);
                if (m_childc28 != nullptr) sub_1404e94c0(m_childc28);
                sub_1402c82a0(this, 1, 1);
                break;
            }
            if (m_childc28 != nullptr) {
                sub_1404e9640(m_childc28, 3, sub_14090bed0(sub_140918480(dat_141581440), 6, L"RES_DLG_01_002"), 1, 0,
                              0, 0, -1, -1);
            }
            if (!sub_14076b3f0()) break;
            sub_14076ac50()->vf70(1, 0.0f);
            m_framesbd8 = static_cast<unsigned int>(sub_140918490(dat_141581440) * Common::GetRenderFrameRate());
            break;
        case 9:
            if (m_childc28 != nullptr) m_childc28->vf09(0.0f);
            if (sub_14076b3f0()) {
                if (!sub_14076ac50()->vf69(1)) {
                    sub_14076ac50()->vf74(m_framesbd8);
                    break;
                }
                m_flag20c = 1;
                m_framesbd8 = 0;
                sub_140919bc0(dat_141581440);
            }
            if (m_result208 >= 0 && m_flag20c == 0) break;
            m_mode1f8 = 10;
            if (m_childc10 != nullptr) sub_14065f550(m_childc10);
            if (m_childc28 != nullptr) sub_1404e94c0(m_childc28);
            sub_1402c82a0(this, 1, 1);
            break;
        case 10:
            if (sub_14066d5a0(this)) break;
            if (!sub_14066d590(this)) break;
            if (m_childbe8 != nullptr) sub_1408a6f90(m_childbe8);
            if (m_childbf8 != nullptr) sub_140656490(m_childbf8, 0, 0, 0);
            sub_1402c83f0(this, 1, 0);
            break;
    }
}
}}}  // namespace XG::Game::Battle
