#pragma once
#include "ao/CThreadBase.h"

extern "C" {
typedef unsigned __int64 SteamAPICall_t;
typedef int HSteamUser;
class CCallbackBase;
__declspec(dllimport) void __cdecl SteamAPI_RegisterCallback(CCallbackBase* pCallback, int iCallback);
__declspec(dllimport) void __cdecl SteamAPI_UnregisterCallback(CCallbackBase* pCallback);
__declspec(dllimport) void* __cdecl SteamInternal_ContextInit(void* pContextInitData);
__declspec(dllimport) HSteamUser __cdecl SteamAPI_GetHSteamUser();
__declspec(dllimport) void* __cdecl SteamInternal_FindOrCreateUserInterface(HSteamUser hSteamUser, const char* pszVersion);
}

struct GameOverlayActivated_t {
    enum { k_iCallback = 331 };
    unsigned char m_bActive;
};

class ISteamVideo {
public:
    virtual void GetVideoURL(unsigned int unVideoAppID) = 0;
    virtual bool IsBroadcasting(int* pnNumViewers) = 0;
};

class CCallbackBase {
public:
    CCallbackBase() : m_nCallbackFlags(0), m_iCallback(0) {}
    virtual void Run(void* pvParam) = 0;
    virtual void Run(void* pvParam, bool bIOFailure, SteamAPICall_t hSteamAPICall) = 0;
    virtual int GetCallbackSizeBytes() = 0;

protected:
    enum { k_ECallbackFlagsRegistered = 0x01, k_ECallbackFlagsGameServer = 0x02 };
    unsigned char m_nCallbackFlags;
    int m_iCallback;
};

template <int sizeof_P>
class CCallbackImpl : protected CCallbackBase {
public:
    virtual ~CCallbackImpl() {
        if (m_nCallbackFlags & k_ECallbackFlagsRegistered) {
            SteamAPI_UnregisterCallback(this);
        }
    }

protected:
    virtual void Run(void* pvParam) = 0;
    virtual void Run(void* pvParam, bool bIOFailure, SteamAPICall_t hSteamAPICall) { Run(pvParam); }
    virtual int GetCallbackSizeBytes() { return sizeof_P; }
};

template <class T, class P, bool bGameserver = false>
class CCallback : public CCallbackImpl<sizeof(P)> {
public:
    typedef void (T::*func_t)(P*);

    CCallback(T* pObj, func_t func) : m_pObj(pObj), m_Func(func) {
        SteamAPI_RegisterCallback(this, P::k_iCallback);
    }

protected:
    virtual void Run(void* pvParam) {
        (m_pObj->*m_Func)(static_cast<P*>(pvParam));
    }

    T* m_pObj;
    func_t m_Func;
};

namespace XG {
namespace ao {

struct InviteData {
    unsigned char raw[0xcc];
};

class System {
public:
    System() : m_state() { m_state.overlay = false; }
    virtual ~System() {}

    virtual void Initialize() = 0;                 // [1]  +0x08
    virtual void Finalize() = 0;                   // [2]  +0x10
    virtual int IsSystemUiActive() const = 0;      // [3]  +0x18
    virtual int GetUnk38() const = 0;              // [4]  +0x20
    virtual void ClearUnk38() = 0;                 // [5]  +0x28
    virtual int vf06() const = 0;                  // [6]  +0x30
    virtual int IsBroadcasting() const = 0;        // [7]  +0x38
    virtual void vf08() = 0;                       // [8]  +0x40
    virtual int vf09() const = 0;                  // [9]  +0x48
    virtual void vf10() = 0;                       // [10] +0x50
    virtual void BeginDisableCapture() = 0;        // [11] +0x58
    virtual void EndDisableCapture() = 0;          // [12] +0x60
    virtual int IsDisableCapture() const = 0;      // [13] +0x68
    virtual int IsReceivedInvite() const = 0;      // [14] +0x70
    virtual InviteData* GetInviteData() = 0;       // [15] +0x78
    virtual void ClearInviteData() = 0;            // [16] +0x80
    virtual void Update() = 0;                     // [17] +0x88

    static void Create();
    static void Destroy();
    static System* GetInstance();
    static int IsValid();

protected:
    struct State {
        bool overlay;
        int unk0c;
    } m_state;  // +0x08

private:
    static System* s_instance;
};

class CSystem : public System {
public:
    CSystem();
    virtual ~CSystem();

    virtual void Initialize();
    virtual void Finalize();
    virtual int IsSystemUiActive() const;
    virtual int GetUnk38() const { return m_unk38; }
    virtual void ClearUnk38() { m_unk38 = 0; }
    virtual int vf06() const { return 0; }
    virtual int IsBroadcasting() const;
    virtual void vf08() {}
    virtual int vf09() const { return 0; }
    virtual void vf10() {}
    virtual void BeginDisableCapture() { m_disable_capture = 1; }
    virtual void EndDisableCapture();
    virtual int IsDisableCapture() const { return m_disable_capture; }
    virtual int IsReceivedInvite() const { return m_has_invite != 0; }
    virtual InviteData* GetInviteData() { return &m_invite_data; }
    virtual void ClearInviteData();
    virtual void Update();

private:
    void OnGameOverlayActivated(GameOverlayActivated_t* pCallback);
    void PollInviteEvents(int* count);

    CCallback<CSystem, GameOverlayActivated_t, false> m_overlay_callback;  // +0x10
    int m_initialized;           // +0x30
    int m_overlay_active;        // +0x34
    int m_unk38;                 // +0x38
    int m_disable_capture;       // +0x3c
    CMutex m_mutex;              // +0x40
    InviteData m_invite_data;    // +0x70  (0xcc)
    InviteData m_pending_invite; // +0x13c (0xcc)
    int m_has_invite;            // +0x208
    int m_has_pending_invite;    // +0x20c
    int m_show_invite_error;     // +0x210
    int m_pad214;                // +0x214 (total 0x218)
};

}  // namespace ao
}  // namespace XG
