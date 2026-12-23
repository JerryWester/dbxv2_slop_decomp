#pragma once
#include "ao/CProcBase.h"
#include "Job/Helper.h"
#include <cstddef>
#include <cstdint>

namespace XG { namespace Game { namespace Common {
namespace System { class SaveIcon; }
}}}
namespace XG { class OggyPlayer; }
namespace XG { namespace ao {
// Native SaveIcon dispatch0x1402a53c0 ignores Proc's integer and calls a
// no-argument state. This specialization bounds that observed contract;
// the primary template's other users keep their existing declarations.
template <> class CProc<Game::Common::System::SaveIcon> : public CProcBase {
public:
    typedef void (Game::Common::System::SaveIcon::*ProcFunc)();
    CProc() : m_func(nullptr) { ResetCount(); ResetTime(); ResetCount(); }
    ~CProc() override {}
    void Proc(int arg) override;
    void SetProc(ProcFunc func) { m_func = func; ResetCount(); ResetTime(); }
protected:
    ProcFunc m_func;
};
}}
namespace XG { namespace Game {
namespace Battle { class CharacterFileHandle; }
namespace Common { namespace System {
struct SaveIconEventName { const char* name; };  // borrowed event prefix only
// RTTI: CProc<SaveIcon> at0, nonpolymorphic Job::Helper at0x60.
class SaveIcon : public ao::CProc<SaveIcon>, public Job::Helper {
public:
    static void Create();
    static void Destroy();
    static SaveIcon* GetInstance();
    ~SaveIcon() override;
    void Initialize();
    void SubmitDraw();
    void Open();
    void Close();
    int HasView() const;
    int IsClosed() const;
    int IsOpened() const;
    void Release();
private:
    SaveIcon();
    static void OnUiEvent(const SaveIconEventName* event, OggyPlayer* view, SaveIcon* self);
    void RenderJob(Job::HandlePrefix* job);
    void StateLoad();
    void StateWaitOpened();
    void StateIdle();
    void StateWaitClosed();
    void ChangeState(ProcFunc state, int opened, int closed);
    static SaveIcon* s_instance;
    Battle::CharacterFileHandle* m_movie;     // +0x78
    Battle::CharacterFileHandle* m_textures;  // +0x80
    OggyPlayer* m_view;                      // +0x88
    std::uintptr_t m_open_start;             // +0x90
    std::uintptr_t m_close_start;            // +0x98
    int m_opened;                           // +0xa0
    int m_closed;                           // +0xa4
};
static_assert(sizeof(ao::CProc<SaveIcon>::ProcFunc) == 0x18, "observed state member pointer");
static_assert(sizeof(ao::CProc<SaveIcon>) == 0x60, "procedure base extent");
static_assert(sizeof(Job::Helper) == 0x18, "job helper extent");
static_assert(sizeof(SaveIcon) == 0xa8, "native allocation");
}}}}
