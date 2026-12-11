#include "ao/System.h"
#include "ao/Account.h"
#include "ao/SysMsg.h"
#include "XG/Heap.h"
#include <cstring>

namespace XG {
namespace ao {

class Storage {
public:
    virtual ~Storage() {}
    virtual void Initialize() = 0;  // [1] +0x08
    virtual void Finalize() = 0;    // [2] +0x10
    virtual void Update() = 0;      // [3] +0x18

    static void Create();
    static void Destroy();
    static Storage* GetInstance();
    static int IsValid();
};

namespace SystemExternal {
void CreateSaveService();
void DestroySaveService();
void InitInviteQueue();
int GetInviteEventCount(int* out_count);
int PopInviteEvent(void* out_event);
int GetActiveUserId(int* out_user);
int GetUserProfile(int user_id, void* out_profile);
}  // namespace SystemExternal

struct AutoLock {
    CMutex& mutex;
    explicit AutoLock(CMutex& m) : mutex(m) { mutex.Lock(); }
    ~AutoLock() { mutex.Unlock(); }
};

System* System::s_instance = nullptr;
static CMutex s_overlay_mutex;

void SteamVideo_Init(void* pCtx) {
    *reinterpret_cast<void**>(pCtx) =
        SteamInternal_FindOrCreateUserInterface(SteamAPI_GetHSteamUser(), "STEAMVIDEO_INTERFACE_V002");
}

static inline ISteamVideo* SteamVideo() {
    static void* s_ctx[3] = { reinterpret_cast<void*>(&SteamVideo_Init), nullptr, nullptr };
    return *reinterpret_cast<ISteamVideo**>(SteamInternal_ContextInit(s_ctx));
}

inline CSystem::CSystem()
    : System()
    , m_overlay_callback(this, &CSystem::OnGameOverlayActivated) {
    SystemExternal::InitInviteQueue();
    m_initialized = 0;
    m_overlay_active = 0;
    m_unk38 = 0;
    m_disable_capture = 0;
    std::memset(&m_invite_data, 0, sizeof(m_invite_data));
    m_has_invite = 0;
    std::memset(&m_pending_invite, 0, sizeof(m_pending_invite));
    m_has_pending_invite = 0;
    m_show_invite_error = 0;
    SysMsg::Create();
    Account::Create();
    Storage::Create();
    SystemExternal::CreateSaveService();
}

inline void CSystem::Finalize() {
    EndDisableCapture();
    if (Storage::IsValid()) {
        Storage::GetInstance()->Finalize();
    }
    if (Account::IsValid()) {
        Account::GetInstance()->vf02();
    }
    if (m_initialized) {
        std::memset(&m_invite_data, 0, sizeof(m_invite_data));
        m_has_invite = 0;
        std::memset(&m_pending_invite, 0, sizeof(m_pending_invite));
        m_has_pending_invite = 0;
        m_initialized = 0;
    }
}

inline CSystem::~CSystem() {
    CSystem::Finalize();
    SystemExternal::DestroySaveService();
    Storage::Destroy();
    Account::Destroy();
    SysMsg::Destroy();
}

void System::Create() {
    s_instance = XG_NEW CSystem();
}

void System::Destroy() {
    if (s_instance != nullptr) {
        delete s_instance;
        s_instance = nullptr;
    }
}

System* System::GetInstance() {
    return s_instance;
}

int System::IsValid() {
    return s_instance != nullptr;
}

void CSystem::Initialize() {
    m_overlay_active = 0;
    m_unk38 = 0;
    std::memset(&m_invite_data, 0, sizeof(m_invite_data));
    m_has_invite = 0;
    std::memset(&m_pending_invite, 0, sizeof(m_pending_invite));
    m_has_pending_invite = 0;
    m_show_invite_error = 0;
    m_initialized = 1;
    Account::GetInstance()->Initialize();
    Storage::GetInstance()->Initialize();
}

void CSystem::EndDisableCapture() {
    m_disable_capture = 0;
}

int CSystem::IsSystemUiActive() const {
    if (SysMsg::GetInstance()->IsShowing() || m_overlay_active) {
        return 1;
    }
    return 0;
}

static inline bool IsSteamBroadcasting() {
    ISteamVideo* video = SteamVideo();
    if (video != nullptr) {
        int viewers;
        return video->IsBroadcasting(&viewers);
    }
    return false;
}

int CSystem::IsBroadcasting() const {
    return IsSteamBroadcasting();
}

void CSystem::ClearInviteData() {
    std::memset(&m_invite_data, 0, sizeof(m_invite_data));
    m_has_invite = 0;
}

void CSystem::OnGameOverlayActivated(GameOverlayActivated_t* pCallback) {
    AutoLock lock(s_overlay_mutex);
    m_overlay_active = pCallback->m_bActive;
    m_state.overlay = (m_overlay_active != 0);
}

void CSystem::PollInviteEvents(int* count) {
    struct InviteEvent {
        int type;
        InviteData data;
        unsigned char pad[0x2000 - sizeof(InviteData)];
    };

    if (*count <= 0) {
        return;
    }
    for (int i = 0; i < *count; ++i) {
        InviteEvent evt;
        std::memset(&evt, 0, sizeof(evt));
        if (SystemExternal::PopInviteEvent(&evt) == 0 && evt.type == 0) {
            m_pending_invite = evt.data;
            m_has_pending_invite = 1;
        }
    }
}

void CSystem::Update() {
    m_overlay_active = 0;

    {
        int count = 0;
        if (SystemExternal::GetInviteEventCount(&count) == 0) {
            PollInviteEvents(&count);
        }
    }

    m_mutex.Lock();
    if (m_has_invite == 0 && m_has_pending_invite != 0) {
        int user_id;
        unsigned char profile[0xa0];
        if (SystemExternal::GetActiveUserId(&user_id) == 0 &&
            SystemExternal::GetUserProfile(user_id, profile) == 0) {
            m_invite_data = m_pending_invite;
            m_has_invite = m_has_pending_invite;
        } else {
            m_show_invite_error = 1;
        }
        std::memset(&m_pending_invite, 0, sizeof(m_pending_invite));
        m_has_pending_invite = 0;
    }
    m_mutex.Unlock();

    if (m_show_invite_error != 0 && !IsSystemUiActive()) {
        if (SysMsg::GetInstance()->GetMsgData() != nullptr &&
            SysMsg::GetInstance()->IsClosed()) {
            SysMsg::GetInstance()->ShowById(0x17, 0);
            m_show_invite_error = 0;
        }
    }

    SysMsg::GetInstance()->Update();
    Account::GetInstance()->vf03();
    Storage::GetInstance()->Update();
}

}  // namespace ao
}  // namespace XG
