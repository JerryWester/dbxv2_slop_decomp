#include "XG/Heap.h"
#include "Game/Menu/OsqArchiveUI1.h"
#include "XG/OggyDataValues.h"
#include <cstdarg>
#include <cstring>

namespace XG { namespace Game { namespace Menu {
// GUESS: helper/global names. Bodies and storage stay external.
void sub_1402c7810(Common::OggyBase* self);
void sub_1402c8040(OggyBase* self, int index, const char* path, int flags, int resolve);
void sub_1402c83e0(OggyBase* self, int first, int second);
// Movie call helper folded with the copies of sibling classes.
int sub_1405a9180(OsqArchiveUI1* self, int method);  // no arguments; 1 without a movie or result

// Method indices into g_osq_archive_ui1_methods.
enum OsqArchiveRateMethod {
    kMethodRateStart,
    kMethodRateIsStarted,
    kMethodRateEnd,
    kMethodRateIsEnded,
    kMethodRateSetTitle,
    kMethodRateSetGauge,
    kMethodRateSetDigit,
    kMethodRateSetValue,
    kMethodArrowStart,
    kMethodArrowIsStarted,
    kMethodArrowEnd,
    kMethodArrowIsEnded,
    kMethodArrowSetShow,
    kMethodArrowIsShowed,
    kMethodArrowIsHided,
    kMethodArrowPush,
    kMethodMaskStart,
    kMethodMaskIsStarted,
    kMethodMaskEnd,
    kMethodMaskIsEnded,
};

// dat_1414bf080: the method names, in the order above.
extern const char* g_osq_archive_ui1_methods[];

OsqArchiveUI1::OsqArchiveUI1() : OggyBaseSe(2, 10) {
    OggyBase::vf03();
    m_loading = 0;
    std::memset(m_methods, 0, sizeof(m_methods));
}

// Retail expands the same body in Unload, Load and the destructor.
__forceinline void OsqArchiveUI1::UnloadImpl() {
    sub_1402c7810(this);
    std::memset(m_methods, 0, sizeof(m_methods));
    sub_1402c8200();
    m_loading = 0;
}

inline OsqArchiveUI1::~OsqArchiveUI1() {
    UnloadImpl();
    OggyBase::vf04();
}

void OsqArchiveUI1::ArrowEnd(int flag) {
    Call(kMethodArrowEnd, "b", flag);
}

void OsqArchiveUI1::ArrowPush(int a) {
    Call(kMethodArrowPush, "i", a);
}

void OsqArchiveUI1::ArrowSetShow(int a, int b, int c) {
    Call(kMethodArrowSetShow, "ibb", a, b, c);
}

void OsqArchiveUI1::ArrowStart(int flag) {
    Call(kMethodArrowStart, "b", flag);
}

void OsqArchiveUI1::Call(int method, const char* format, ...) {
    if (m_ui40 != nullptr) {
        va_list list;
        va_start(list, format);
        OggyDataValues arguments;
        if (arguments.SetFormat(format, list)) {
            m_ui40->interface->set_member(m_ui40, m_methods[method], nullptr, arguments.GetCount(),
                                          arguments.GetData());
        }
        va_end(list);
    }
}

void OsqArchiveUI1::Create() {
    sub_1402c7810(this);
    std::memset(m_methods, 0, sizeof(m_methods));
    vf08(0, -1, -1);
    const char* const* name = g_osq_archive_ui1_methods;
    std::uintptr_t* method = m_methods;
    for (int i = 0; i < kMethodCount; ++i) {
        *method++ = m_ui40->interface->lookup(m_ui40, *name++);
    }
}

void OsqArchiveUI1::Load() {
    UnloadImpl();
    sub_1402c8040(this, 0, "data/ui/iggy/OSQ_ARCHIVE_1.iggy", 1, 0);
    sub_1402c8040(this, 1, "data/ui/iggy/OSQ_ARCHIVE_1.iggytex", 1, 0);
    sub_1402c83e0(this, 0, 1);
    vf05();
    m_loading = 1;
}

void OsqArchiveUI1::Unload() {
    UnloadImpl();
}

void OsqArchiveUI1::MaskEnd(int flag) {
    Call(kMethodMaskEnd, "b", flag);
}

int OsqArchiveUI1::MaskIsEnded() {
    return sub_1405a9180(this, kMethodMaskIsEnded);
}

int OsqArchiveUI1::MaskIsStarted() {
    return sub_1405a9180(this, kMethodMaskIsStarted);
}

void OsqArchiveUI1::MaskStart(int flag) {
    Call(kMethodMaskStart, "b", flag);
}

void OsqArchiveUI1::RateEnd(int flag) {
    Call(kMethodRateEnd, "b", flag);
}

void OsqArchiveUI1::RateSetDigit(int a) {
    Call(kMethodRateSetDigit, "i", a);
}

void OsqArchiveUI1::RateSetGauge(int a) {
    Call(kMethodRateSetGauge, "i", a);
}

void OsqArchiveUI1::RateSetTitle(const std::wstring& text) {
    Call(kMethodRateSetTitle, "w", text.c_str());
}

void OsqArchiveUI1::RateSetValue(int a, int b, int c, int d) {
    Call(kMethodRateSetValue, "iiii", a, b, c, d);
}

void OsqArchiveUI1::RateStart(int flag) {
    Call(kMethodRateStart, "b", flag);
}
}}}  // namespace XG::Game::Menu
