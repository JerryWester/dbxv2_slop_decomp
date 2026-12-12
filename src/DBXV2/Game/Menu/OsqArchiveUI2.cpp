#include "XG/Heap.h"
#include "Game/Menu/OsqArchiveUI2.h"
#include "XG/OggyDataValues.h"
#include <cstdarg>
#include <cstring>

namespace XG { namespace Game { namespace Menu {
// GUESS: helper/global names. Bodies and storage stay external.
void sub_1402c7810(Common::OggyBase* self);
void sub_1402c8040(OggyBase* self, int index, const char* path, int flags, int resolve);
void sub_1402c83e0(OggyBase* self, int first, int second);
void sub_1402c83d0(OggyBase* self, int enable);
void sub_1402c83c0(OggyBase* self, int enable);
int* sub_1402c7cc0(OggyBase* self);   // draw rectangle: x, y, width, height
void* sub_1402c7ce0(OggyBase* self);  // shared_vfunc_1402C7CE0: returns the 3D view
// GUESS: 4-byte colour record passed by address.
struct OsqArchiveColor {
    unsigned char r, g, b, a;
};
void sub_1402c8410(OggyBase* self, const OsqArchiveColor* color);
void sub_140790d50(void* view, Common::OggyUiPrefix* ui);
void sub_140791680(void* view, float first, float second);
void sub_1407916a0(void* view, float value);
void sub_1407916c0(void* view, float value);
void sub_1407916e0(void* view, float first, float second, float third);
void sub_140791790(void* view, float first, float second);
void sub_1407917b0(void* view, float first, float second);
// Movie call helpers folded with the copies of sibling classes.
void sub_1406359c0(OsqArchiveUI2* self, int method, const char* format, ...);
int sub_1405a9180(OsqArchiveUI2* self, int method);  // no arguments; 1 without a movie or result

// GUESS: name. The 32-byte UI value a movie method returns (see StoreTitle).
struct UiResult {
    int type;
    int unknown04;
    int unknown08;
    int unknown0c;
    double number;
    void* unknown18;
};
static_assert(sizeof(UiResult) == 0x20, "UI value size");

// Method indices into g_osq_archive_ui2_methods.
enum OsqArchiveMethod {
    kMethodScroll = 4,
    kMethodIsScrolled,
    kMethodQuestTitleSetContent,
    kMethodQuestTitleSetState,
    kMethodQuestTitlePushStart,
    kMethodQuestTitleIsPushed,
    kMethodQuestSetCommonRoute,
    kMethodQuestSetRoute,
    kMethodQuestSetSubRoute,
    kMethodQuestSetEndRoute,
    kMethodQuestBackSetState,
    kMethodQuestBackPushStart,
    kMethodQuestBackIsPushed,
    kMethodSetCommonLine,
    kMethodSetLine,
    kMethodSetSubLine,
    kMethodSetConnectLine,
    kMethodStageChangeStart,
    kMethodStageIsChanged,
};

// dat_1414bf120: Start, IsStarted, End, IsEnded, then the methods above.
extern const char* g_osq_archive_ui2_methods[];

OsqArchiveUI2::OsqArchiveUI2() : OggyBaseSe(2, 10) {
    OggyBase::vf03();
    m_loading = 0;
    std::memset(m_methods, 0, sizeof(m_methods));
}

// Retail expands the same body in Unload, Load and the destructor.
__forceinline void OsqArchiveUI2::UnloadImpl() {
    sub_1402c7810(this);
    std::memset(m_methods, 0, sizeof(m_methods));
    sub_1402c8200();
    m_loading = 0;
}

inline OsqArchiveUI2::~OsqArchiveUI2() {
    UnloadImpl();
    OggyBase::vf04();
}

int OsqArchiveUI2::CallResult(int method, const char* format, ...) {
    int result = 0;
    if (m_ui40 != nullptr) {
        va_list list;
        va_start(list, format);
        OggyDataValues arguments;
        if (arguments.SetFormat(format, list)) {
            UiResult value = {};
            m_ui40->interface->set_member(m_ui40, m_methods[method], &value, arguments.GetCount(),
                                          arguments.GetData());
            OggyDataValues results(1);
            results.SetValue(0, &value);
            result = results.IsNonzero(0);
        }
        va_end(list);
    }
    return result;
}

void OsqArchiveUI2::Create() {
    sub_1402c7810(this);
    std::memset(m_methods, 0, sizeof(m_methods));
    vf08(0, -1, 1);
    const char* const* name = g_osq_archive_ui2_methods;
    std::uintptr_t* method = m_methods;
    for (int i = 0; i < kMethodCount; ++i) {
        *method++ = m_ui40->interface->lookup(m_ui40, *name++);
    }
}

void OsqArchiveUI2::vf11(Eva::EmDrawContext* ctx) {
    if (m_ui40 == nullptr) {
        return;
    }
    m_ui40->interface->set_slot14(m_ui40, 64.00001525878906f, 6.000008583068848f);
    m_ui40->interface->set_slot17(m_ui40, 0.9f, 0.0f, 0.0f, 0.9f);
    sub_1402c83d0(this, 1);
    void* view = sub_1402c7ce0(this);
    sub_1407917b0(view, 0.5f, 0.5f);
    sub_140791790(view, 640.0f, 360.0f);
    sub_1407916e0(view, 1.0f, 0.0f, 0.0f);
    sub_1407916c0(view, 0.22689279913902283f);
    sub_140791680(view, 640.0f, 360.0f);
    sub_1407916a0(view, 0.5235987901687622f);
    sub_140790d50(view, m_ui40);
    OsqArchiveColor color;
    color.g = 0;
    color.b = 0;
    color.r = 0;
    color.a = 0;
    sub_1402c8410(this, &color);
    sub_1402c83c0(this, 1);
    int* rect = sub_1402c7cc0(this);
    rect[0] = 0;
    rect[2] = 1280;
    rect[1] = 10;
    rect[3] = 650;
    OggyBase::vf11(ctx);
}

void OsqArchiveUI2::Load() {
    UnloadImpl();
    sub_1402c8040(this, 0, "data/ui/iggy/OSQ_ARCHIVE_2.iggy", 1, 0);
    sub_1402c8040(this, 1, "data/ui/iggy/OSQ_ARCHIVE_2.iggytex", 1, 0);
    sub_1402c83e0(this, 0, 1);
    vf05();
    m_loading = 1;
}

void OsqArchiveUI2::Unload() {
    UnloadImpl();
}

int OsqArchiveUI2::IsScrolled(int a) {
    return CallResult(kMethodIsScrolled, "i", a);
}

int OsqArchiveUI2::QuestBackIsPushed(int a) {
    return CallResult(kMethodQuestBackIsPushed, "i", a);
}

void OsqArchiveUI2::QuestBackSetState(int a, int b) {
    sub_1406359c0(this, kMethodQuestBackSetState, "ii", a, b);
}

void OsqArchiveUI2::QuestSetCommonRoute(int a, int enable) {
    sub_1406359c0(this, kMethodQuestSetCommonRoute, "ib", a, enable);
}

void OsqArchiveUI2::QuestSetEndRoute(int a, int enable) {
    sub_1406359c0(this, kMethodQuestSetEndRoute, "ib", a, enable);
}

void OsqArchiveUI2::QuestSetRoute(int a, int b, int c, const std::wstring& text) {
    sub_1406359c0(this, kMethodQuestSetRoute, "iiiw", a, b, c, text.c_str());
}

void OsqArchiveUI2::QuestSetSubRoute(int a, int b, int c, int d, int e, int f, int enable) {
    sub_1406359c0(this, kMethodQuestSetSubRoute, "iiiiiib", a, b, c, d, e, f, enable);
}

int OsqArchiveUI2::QuestTitleIsPushed(int a) {
    return CallResult(kMethodQuestTitleIsPushed, "i", a);
}

void OsqArchiveUI2::QuestTitlePushStart(int a) {
    sub_1406359c0(this, kMethodQuestTitlePushStart, "i", a);
}

void OsqArchiveUI2::QuestTitleSetContent(int a, const std::wstring& text, int b, int c, int d, int e,
                                         int f, int g) {
    sub_1406359c0(this, kMethodQuestTitleSetContent, "iwiiiiii", a, text.c_str(), b, c, d, e, f, g);
}

void OsqArchiveUI2::QuestTitleSetState(int a, int b) {
    sub_1406359c0(this, kMethodQuestTitleSetState, "ii", a, b);
}

void OsqArchiveUI2::Scroll(int a, int enable) {
    sub_1406359c0(this, kMethodScroll, "ib", a, enable);
}

void OsqArchiveUI2::SetCommonLine(int a, int enable) {
    sub_1406359c0(this, kMethodSetCommonLine, "ib", a, enable);
}

void OsqArchiveUI2::SetConnectLine(int a, int b, int c) {
    sub_1406359c0(this, kMethodSetConnectLine, "ibb", a, b, c);
}

void OsqArchiveUI2::SetLine(int a, int b, int enable) {
    sub_1406359c0(this, kMethodSetLine, "iib", a, b, enable);
}

void OsqArchiveUI2::SetSubLine(int a, int enable) {
    sub_1406359c0(this, kMethodSetSubLine, "ib", a, enable);
}

void OsqArchiveUI2::StageChangeStart(int a, int b, int enable) {
    sub_1406359c0(this, kMethodStageChangeStart, "iib", a, b, enable);
}

int OsqArchiveUI2::StageIsChanged() {
    return sub_1405a9180(this, kMethodStageIsChanged);
}
}}}  // namespace XG::Game::Menu
