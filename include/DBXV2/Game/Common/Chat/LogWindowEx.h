#pragma once
#include "Game/Common/Chat/LogWindow.h"

namespace XG { namespace Game { namespace Common { namespace Chat {
// C666: public LogWindow base at zero, virtual destructor, size 0x108.
// Member implementations and complete APIs remain external.
class LogWindowEx : public LogWindow {
public:
    LogWindowEx();
    ~LogWindowEx() override;
    void sub_1402a5900(void* context);
    void sub_1402a5910();
    void sub_1402a5980(void* context, int value, void* extra, int last_value,
                      void* more);
    void sub_1402a5f30(int first, int second, int context_value);
    void sub_1402a6200();
    void sub_1402a5ad0(int value);
    int sub_1402a5fe0(int direction);
    void sub_1402a5b30(const void* first, const void* second);
private:
    unsigned char m_opaque28[0xe0];
};
static_assert(sizeof(LogWindowEx) == 0x108, "C666 LogWindowEx allocation");
static_assert(alignof(LogWindowEx) == 8, "C666 member alignment");
}}}}
