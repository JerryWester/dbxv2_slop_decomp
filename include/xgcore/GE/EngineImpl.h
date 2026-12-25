#pragma once
// The part of the engine that does not depend on the platform, for xgcore only
// (vtable 0x180356b78; the engine for D3D11 derives from it).
// GUESS: every name here.
#include "Afx/IFramework.h"
#include "GE/Device.h"
#include "XG/Monitor.h"
#include <vector>

namespace XG {
namespace GE {

struct CmdTag;

// The tags to carry out. The same offsets as in StaticCmdUnit.
struct CommandRange {
    unsigned char unk00[0x28];
    CmdTag* begin;  // 0x28
    unsigned char unk30[8];
    CmdTag* end;    // 0x38
};

struct ResourceList {
    void Append(Resource* resource) {
        resource->m_next = nullptr;
        resource->m_prev = last;
        if (last) last->m_next = resource;
        else first = resource;
        last = resource;
        ++count;
    }

    Resource* first;     // 0x00
    Resource* last;      // 0x08
    void* unk10;         // 0x10
    unsigned int count;  // 0x18
};

class EngineImpl : public Engine {
public:
    virtual ICommandQueue* vf06() override;
    virtual int vf09() override;
    virtual const EngineDesc* GetDesc() override;
    virtual void vf11(Afx::DisplayDesc& desc) override;
    virtual const Afx::DisplayDesc* GetDisplayDesc() override;
    virtual int SetDisplayDesc(const Afx::DisplayDesc& desc) override;
    virtual const void* vf14() override;
    virtual int vf15() override;
    virtual const Afx::WindowMode* vf16(unsigned int index) override;
    virtual void vf17(Afx::WindowMode& mode, unsigned int width, unsigned int height, int refresh_numerator,
                      int refresh_denominator) override;
    virtual Afx::WindowMode vf18() override;
    virtual void vf19(const Afx::WindowMode& mode) override;
    virtual EngineContext* GetContext() override;
    virtual int RegisterUserCommand(UserCommandFunc func) override;
    virtual void UnregisterUserCommand(unsigned int id) override;
    virtual int vf26(UserCommandFunc func) override;
    virtual void vf27(unsigned int id, UserCommandFunc func) override;
    virtual void vf28(Resource* resource) override;
    virtual void Lock() override;
    virtual void Unlock() override;
    virtual float GetGpuFrameTime() override;
    virtual void vf34() = 0;
    virtual void vf35() = 0;
    virtual void vf36() = 0;
    virtual void vf37() = 0;
    virtual void vf38() = 0;
    virtual void vf39(Afx::DisplayDesc& desc) = 0;  // [39] adapts the desc to the device
    virtual void vf40() = 0;
    virtual void vf41() = 0;                        // [41] after a user command
    virtual void vf42() = 0;                        // [42] before a user command

    // Commands of a device (see GE/Device) that are the same on every platform.
    void CallUserCommand(const unsigned long long* cmd);
    // Give back what a command holds without carrying it out; the number is
    // the argument with the resource.
    void Drop2(const unsigned long long* cmd);
    void Drop1(const unsigned long long* cmd);
    void Drop1And3(const unsigned long long* cmd);
    void Drop3(const unsigned long long* cmd);
    void Drop4(const unsigned long long* cmd);

    void ExecuteCommands(const CommandRange& range);
    void DropCommands(const CommandRange& range);
    void SyncFrame(float elapsed);
    void WaitRefresh();

    unsigned char unk660[0x698 - 0x660];
    unsigned char m_flags;                    // 0x698  4: the window mode of the desc is kept
    unsigned char unk699[0x718 - 0x699];
    Afx::DisplayDesc m_display;               // 0x718
    Afx::WindowMode m_mode;                   // 0x790
    std::vector<Afx::WindowMode> m_modes;     // 0x7a0
    EngineContext m_base_context;             // 0x7b8
    unsigned char unk7c8[0x830 - 0x7c8];
    CmdTag* m_tag;                            // 0x830  of the range that is carried out
    CmdTag* m_tag_end;                        // 0x838
    const unsigned long long* m_cmd;          // 0x840
    void* unk848;
    unsigned char unk850[8];
    Monitor m_resource_monitor;               // 0x858
    ResourceList m_resources;                 // 0x880
    unsigned char unk8a0[0x928 - 0x8a0];
    ICommandQueue* m_queue;                   // 0x928
    unsigned char unk930[0x9e0 - 0x930];
    Monitor m_monitor;                        // 0x9e0
};
static_assert(sizeof(EngineImpl) == 0xa08, "EngineImpl");

class EngineCommandHandler : public ICommandHandler {
public:
    typedef void (EngineImpl::*Func)(const unsigned long long* cmd);

    virtual void Execute(const unsigned long long* cmd) override;

private:
    EngineImpl* m_engine;  // 0x08
    Func m_func;           // 0x10
};

}  // namespace GE
}  // namespace XG
