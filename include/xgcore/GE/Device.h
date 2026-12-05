#pragma once
#include "XG/Api.h"

namespace XG {
namespace GE {

class CommandList;

struct Color {
    unsigned int value;
};

class XGCORE_API DeviceBase {
public:
    void* SetUserCommand(unsigned int id, unsigned int size);
    void SetVertexShaderConstantFloat(unsigned int reg, const float* data, unsigned int count);
    void SetVertexShaderConstantBool(unsigned int reg, const int* data, unsigned int count);
    void SetPixelShaderConstantFloat(unsigned int reg, const float* data, unsigned int count);
    void SetPixelShaderConstantBool(unsigned int reg, const int* data, unsigned int count);
    void Clear(unsigned int flags, Color color, float depth, unsigned int stencil);

    unsigned char m_unk00[0x10];
    CommandList* m_command_list;  // 0x10
};

class XGCORE_API DeviceWin32Dx11 : public DeviceBase {
};

// Function registered with Engine; gets the command payload (after a
// 16-byte header, see DisposableBufferManager).
typedef unsigned int (*UserCommandFunc)(const unsigned __int64* cmd);

class XGCORE_API Engine {
public:
    static Engine* GetInstance();

    virtual ~Engine();
    // Slots 1..23 are pure virtual and not named yet.
    virtual void vf01() = 0; virtual void vf02() = 0; virtual void vf03() = 0;
    virtual void vf04() = 0; virtual void vf05() = 0; virtual void vf06() = 0;
    virtual void vf07() = 0; virtual void vf08() = 0; virtual void vf09() = 0;
    virtual void vf10() = 0; virtual void vf11() = 0; virtual void vf12() = 0;
    virtual void vf13() = 0; virtual void vf14() = 0; virtual void vf15() = 0;
    virtual void vf16() = 0; virtual void vf17() = 0; virtual void vf18() = 0;
    virtual void vf19() = 0; virtual void vf20() = 0; virtual void vf21() = 0;
    virtual void vf22() = 0; virtual void vf23() = 0;
    virtual unsigned int RegisterUserCommand(UserCommandFunc func) = 0;  // [24] GUESS name
    virtual void UnregisterUserCommand(unsigned int id) = 0;             // [25] GUESS name
};

}  // namespace GE
}  // namespace XG
