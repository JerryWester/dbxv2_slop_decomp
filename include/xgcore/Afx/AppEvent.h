#pragma once
#include <list>
#include <windows.h>
#include "XG/Api.h"
#include "XG/ErrorCode.h"
#include "XG/Singleton.h"
#include "XG/NonCopyable.h"

namespace XG {
namespace Afx {

class Profile;
struct DropFileInfo;
enum Mode { };

// Application event listener, not exported (DBXV2 has its own copy of the
// destructor). GUESS: slot order from AppEvent's dispatchers.
class IEvent {
public:
    virtual ~IEvent() {}
    virtual ErrorCode OnInitProfile(Profile& profile);                 // [1]
    virtual ErrorCode OnInitialize();                                  // [2]
    virtual void OnBoot(Mode mode, int arg);                           // [3]
    virtual void OnUpdate(Mode mode);                                  // [4]
    virtual void OnPostUpdate();                                       // [5]
    virtual void OnPostRender();                                       // [6]
    virtual void OnSync();                                             // [7]
    virtual void OnReset(Mode mode);                                   // [8]
    virtual void OnFinalize();                                         // [9]
    virtual void OnLostDevice();                                       // [10]
    virtual ErrorCode OnResetDevice();                                 // [11]
    virtual void OnChangeInputDevice(bool pad);                        // [12]
    virtual ErrorCode OnSaveProfile(Profile& profile);                 // [13]
    virtual void OnDropFiles(const DropFileInfo& info);                // [14]
    virtual int OnPreTranslateMessage(MSG* msg);                       // [15]
    virtual int OnWindowMessage(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);  // [16]
};

// Forwards every event to the registered listeners.
class XGCORE_API AppEvent : public IEvent, public Singleton<AppEvent>, public NonCopyable<AppEvent> {
    AppEvent& operator=(const AppEvent&) = delete;  // not exported

public:
    AppEvent();
    virtual ~AppEvent();

    void LockEvent();
    void UnlockEvent();
    int IsLocked() const;
    void AddEvent(IEvent* event);
    void RemoveEvent(IEvent* event);
    void RemoveAllEvent();

    virtual ErrorCode OnInitProfile(Profile& profile);
    virtual ErrorCode OnInitialize();
    virtual void OnBoot(Mode mode, int arg);
    virtual void OnUpdate(Mode mode);
    virtual void OnPostUpdate();
    virtual void OnPostRender();
    virtual void OnSync();
    virtual void OnReset(Mode mode);
    virtual void OnFinalize();
    virtual void OnLostDevice();
    virtual ErrorCode OnResetDevice();
    virtual void OnChangeInputDevice(bool pad);
    virtual ErrorCode OnSaveProfile(Profile& profile);
    virtual void OnDropFiles(const DropFileInfo& info);
    virtual int OnPreTranslateMessage(MSG* msg);
    virtual int OnWindowMessage(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);

    std::list<IEvent*> m_events;  // 0x10
    int m_locked;                 // 0x20
};

}  // namespace Afx
}  // namespace XG
