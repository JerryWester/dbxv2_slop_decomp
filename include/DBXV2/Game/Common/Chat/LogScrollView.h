#pragma once

namespace XG { namespace Game { namespace Common { namespace Chat {
class ScrollView;
struct ScrollViewLayoutChecks;

// Caller-only context interface: a direct folded 32-bit getter is observed.
// Its nominal class, fields and allocation extent remain unknown.
class ScrollContext {
public:
    int sub_1400431a0() const;
};

// C665/C666 sized polymorphic prefix. Methods retain explicit-VA names;
// only the flag directly accessed by ScrollView is typed here.
class LogScrollView {
public:
    LogScrollView();
    virtual ~LogScrollView();
    void sub_1402a2700(void* context);
    void sub_1402a2720();
    void sub_1402a2a70(void* context, int value, ScrollContext* scroll_context,
                      int last_value);
    void sub_1402a3640(int enabled);
    void sub_1402a2d10();
    void sub_1402a2d80(int position, int enabled);
    unsigned int sub_1400ada10() const;
    unsigned int sub_1402a28e0() const;
    void sub_1402a2da0(unsigned int position);
    int sub_1402a2cc0() const;
    const void* sub_1402a2880() const;
    const void* sub_1402a2820() const;
private:
    unsigned char m_opaque08[0xa0];
    int m_flag_a8;
    friend class ScrollView;
    friend struct ScrollViewLayoutChecks;
};
static_assert(sizeof(LogScrollView) == 0xb0, "C666 LogScrollView extent");
static_assert(alignof(LogScrollView) == 8, "C666 member alignment");
}}}}
