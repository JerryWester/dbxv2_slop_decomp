#pragma once

namespace XG { namespace Game { namespace Common { namespace Chat {
// C666: sized polymorphic lifetime/interface prefix; member bodies stay external.
// The embedded LogOggy and trailing fields are not recovered in this declaration.
class LogView {
public:
    LogView();
    virtual ~LogView();
    void sub_1402a27b0();
    void sub_1402a2710(void* context);
    void sub_1402a2ad0(void* context, int value, void* extra);
    void sub_1402a3790(float transition);
private:
    unsigned char m_opaque08[0x60];
};
static_assert(sizeof(LogView) == 0x68, "C666 embedded LogView extent");
static_assert(alignof(LogView) == 8, "C666 member alignment");
}}}}
