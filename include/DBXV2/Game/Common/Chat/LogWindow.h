#pragma once

namespace XG { namespace Game { namespace Common { namespace Chat {
// C666/C669: sized polymorphic caller prefix. Methods are opaque game boundaries;
// explicit-VA names avoid claiming the internals or a complete original API.
class LogWindow {
public:
    LogWindow();
    virtual ~LogWindow();
    void sub_1402a5560();
    void sub_1402a2680(void* context);
    void sub_1402a5670(void* context, int value, void* extra, int last_value);
    void sub_1402a5750();
    void sub_1402a5620();
    void sub_1402a55c0();
    int sub_1402a5610();
    int sub_1402a55b0();
private:
    unsigned char m_opaque08[0x20];
};
static_assert(sizeof(LogWindow) == 0x28, "C666 embedded LogWindow extent");
static_assert(alignof(LogWindow) == 8, "C666 member alignment");
}}}}
