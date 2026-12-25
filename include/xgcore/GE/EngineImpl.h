#pragma once
// The part of the engine that does not depend on the platform, for xgcore only
// (vtable 0x180356b78; the engine for D3D11 derives from it).
// GUESS: every name here.
#include "Afx/IFramework.h"
#include "GE/CmdPool.h"
#include "GE/Device.h"
#include "XG/Monitor.h"
#include <vector>

struct IDXGISwapChain;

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

// GUESS: only its release is known.
struct FramePool {
    void Release();  // sub_1800ea450

    unsigned char unk00[0x18];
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

// What the engine is created with; only the part that vf38 reads.
struct EngineCreateDesc {
    int unk00;
    int unk04;
};

// The context with the objects of each window.
struct DisplayContext : EngineContext {
    IDXGISwapChain* swap_chains[4];  // 0x10
    int feature_level;               // 0x30  D3D_FEATURE_LEVEL
    void* back_buffers[4];           // 0x38  what GetResource of the surfaces returns
    RawSurface* depth_surfaces[4];   // 0x58
};

class EngineImpl : public Engine {
public:
    EngineImpl();
    virtual ~EngineImpl();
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
    virtual ErrorCode Initialize(const EngineDesc& desc) = 0;            // [32]
    virtual void Finalize() = 0;                                         // [33]
    virtual ErrorCode vf34() = 0;                   // [34] describes the swap chains
    virtual ErrorCode vf35() = 0;                   // [35] makes the surfaces of the windows
    virtual void vf36() = 0;                        // [36] releases them
    virtual void vf37(DisplayContext& context) = 0;  // [37] fills the context for the callers
    virtual ErrorCode vf38(const EngineCreateDesc& desc) = 0;  // [38] fills m_desc
    virtual void vf39(Afx::DisplayDesc& desc) = 0;  // [39] adapts the desc to the device
    virtual void vf40() = 0;                        // [40] starts a frame with the default state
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

    int unk690[2];                            // 0x690
    // 0x698  2: the device and the swap chains belong to the caller, 4: every display gets a window
    unsigned char m_flags;
    unsigned char unk699[0x718 - 0x699];
    Afx::DisplayDesc m_display;               // 0x718
    Afx::WindowMode m_mode;                   // 0x790
    std::vector<Afx::WindowMode> m_modes;     // 0x7a0
    DisplayContext m_base_context;            // 0x7b8
    CmdTag* m_tag;                            // 0x830  of the range that is carried out
    CmdTag* m_tag_end;                        // 0x838
    const unsigned long long* m_cmd;          // 0x840
    void* unk848;
    ResourceManager& resourceManager() { return reinterpret_cast<ResourceManager&>(unk850); }
    // 0x850 is a ResourceManager; vf28 is its Add, which link-time code generation inlined.
    unsigned char unk850[8];
    Monitor m_resource_monitor;               // 0x858
    ResourceList m_resources;                 // 0x880
    void* unk8a0;
    FramePool m_frame_pool;                   // 0x8a8
    CmdPool m_command_pool;                   // 0x8c0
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
