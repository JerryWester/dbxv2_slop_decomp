#pragma once
#include <vector>

#include "Eva/EmMath.h"
#include "Game/Battle/MobVfxParam.h"
#include "Game/Lobby/CSingleton.h"
#include "Game/Pe/Runtime.h"
#include "Game/Vfx/IVfxOwner.h"
#include "XG/Heap.h"
#include "ao/CThreadBase.h"

namespace XG {
class MapObject;

namespace Game {
namespace Lobby {

// Gives an effect of the lobby map its place: the matrix it was started with.
// RTTI: XG::Game::Lobby::CLobbyVfxOwner, vtable 0x1410a3210.
class CLobbyVfxOwner : public Vfx::IVfxOwner {
public:
    enum State { STATE_NONE = -1, STATE_PLACED = 1 };  // GUESS: names

    CLobbyVfxOwner() { Reset(); }
    ~CLobbyVfxOwner() override {}  // 0x1404bc3f0 (deleting)

    void GetMatrix(Eva::EmMatrix& out) const override;  // 0x1404bd480
    int vf04() const override { return 1; }              // 0x14001fa10 (shared body)
    void vf10(Eva::EmVector& out) override;              // 0x1404bd4b0
    void vf11(Eva::EmVector& out) override;              // 0x1404bd4b0 (the same body)
    Vfx::EffectSfix32 GetMotionStep() override;          // 0x1404bd4c0
    // Both are the shared body 0x140196e20, which was not read.
    void vf15(Eva::EmVector& out) override;
    void vf16(Eva::EmVector& out, int node) override;
    int IsVisible() override;                            // 0x1404bd4f0

    // GUESS: name. Free again, at the origin and visible.
    void Reset() {
        m_used = 0;
        m_state = STATE_NONE;
        m_object = nullptr;
        m_visible = 1;
        const Eva::EmMatrix& identity = Eva::EmMathConst::mIdentity;
        m_matrix.Row(0) = identity.Row(0);
        m_matrix.Row(1) = identity.Row(1);
        m_matrix.Row(2) = identity.Row(2);
        m_matrix.Row(3) = identity.Row(3);
    }

    int m_used;               // +0x08
    int m_state;              // +0x0c
    MapObject* m_object;      // +0x10
    Eva::EmMatrix m_matrix;   // +0x20
    int m_visible;            // +0x60
};
static_assert(sizeof(CLobbyVfxOwner) == 0x70, "CLobbyVfxOwner size");

// GUESS: name. The values of MobVfxParam as the requests keep them. A type of its own, because
// its constructor (seen in 0x1404bc010) stores the vectors in another way than that of MobVfxParam
// (seen in 0x1404bd680).
struct LobbyVfxParam {
    LobbyVfxParam()
        : m_effect(0),
          m_owner(nullptr),
          m_position(Eva::EmMathConst::vW),
          m_direction(Eva::EmMathConst::vY),
          m_rotation(Eva::EmMathConst::vW),
          m_scale(Eva::EmMathConst::vOne),
          m_unk50(0),
          m_unk54(0.0f),
          m_unk58(0),
          m_unk5c(0),
          m_unk60(0),
          m_unk64(-1),
          m_unk68(0) {
        m_unk70.x = 0.0f;
        m_unk70.y = 0.0f;
        m_unk70.z = 0.0f;
        m_unk70.w = 0.0f;
    }
    MobVfxParam& Get() { return *reinterpret_cast<MobVfxParam*>(this); }

    int m_effect;
    Vfx::IVfxOwner* m_owner;   // +0x08
    Eva::EmVector m_position;  // +0x10
    Eva::EmVector m_direction;
    Eva::EmVector m_rotation;
    Eva::EmVector m_scale;
    int m_unk50;
    float m_unk54;
    unsigned short m_unk58;
    unsigned int m_unk5c;
    unsigned int m_unk60;
    int m_unk64;
    int m_unk68;
    Eva::EmVector m_unk70;
};
static_assert(sizeof(LobbyVfxParam) == sizeof(MobVfxParam), "LobbyVfxParam size");

// GUESS: name. An effect that waits for the next Flush.
struct LobbyVfxRequest {
    LobbyVfxRequest() : m_object(nullptr), m_type(11), m_id(-1) {}

    LobbyVfxParam m_param;
    MapObject* m_object;  // +0x80
    int m_type;           // +0x88 as in Vfx::Manager::Play
    int m_id;             // +0x8c
};
static_assert(sizeof(LobbyVfxRequest) == 0x90, "LobbyVfxRequest size");

// GUESS: names. A screen effect that waits for the next Flush.
struct LobbyScreenParam {
    LobbyScreenParam() {
        m_effect = -1;
        m_owner = nullptr;
        m_bone = -1;
        m_position = Eva::EmMathConst::vW;
        m_file = nullptr;
        m_screen = 0;
        m_unk3c = -1;
    }
    Pe::EffectParam& Get() { return *reinterpret_cast<Pe::EffectParam*>(this); }

    int m_effect;
    Vfx::IVfxOwner* m_owner;   // +0x08
    int m_bone;                // +0x10
    Eva::EmVector m_position;  // +0x20
    const Pe::EffectFile* m_file;
    unsigned int m_screen;     // +0x38
    int m_unk3c;
};
static_assert(sizeof(LobbyScreenParam) == sizeof(Pe::EffectParam), "LobbyScreenParam size");
struct LobbyScreenRequest {
    LobbyScreenParam m_param;
    int m_state;          // +0x40 CLobbyVfxOwner::State
    MapObject* m_object;  // +0x48
};
static_assert(sizeof(LobbyScreenRequest) == 0x50, "LobbyScreenRequest size");

// The effects of the lobby. RTTI: XG::Game::Lobby::VfxManager, vtable 0x1410a3200.
// GUESS: the names of the methods.
class VfxManager : public CSingleton<VfxManager> {
public:
    // The files Load asks for.
    enum LoadFlags {
        LOAD_11_0 = 0x1,
        LOAD_1_0 = 0x2,
        LOAD_0_3 = 0x4,
        LOAD_0_7 = 0x8,
        LOAD_0_5 = 0x10,  // only if sub_1403f7800 says so
        LOAD_0_8 = 0x20,
        LOAD_11_64 = 0x40,
        LOAD_1_64 = 0x80,
        LOAD_0_6 = 0x100
    };

    VfxManager();           // 0x1404bbf30
    virtual ~VfxManager();  // 0x1404bc0c0

    void AddMapEffect(const MobVfxParam& param, MapObject* object, int type);  // 0x1404bc480
    void Play(const MobVfxParam& param);                                       // 0x1404bc610
    // Takes a free owner, puts it at the object (or at one of its instances) and plays there.
    CLobbyVfxOwner* PlayOnObject(const MobVfxParam& param, MapObject* object, int type, int instance);  // 0x1404bc760
    void Setup();                        // 0x1404bc9a0
    void PlayMapEffects(int alternate);  // 0x1404bcb20 those of the map that is shown
    void ResetOwners();                  // 0x1404bd0c0
    void ClearRequests();                // 0x1404bd190
    void Release();                      // 0x1404bd280
    int IsLoaded();                      // 0x1404bd290
    void Load(int flags);                // 0x1404bd2d0
    int IsReady();                       // 0x1404bd500
    void SetVisible(int visible);        // 0x1404bd510
    void Init();                         // 0x1404bd560
    void Flush(const float& elapsed);    // 0x1404bd570, does not read the time
    static void PlayAtPlace(int effect, const char* place);  // 0x1404bd680

private:
    template <class T>
    static void FreeVector(std::vector<T*>& v) {  // 0x1404bbeb0
        std::vector<T*>().swap(v);
    }
    CLobbyVfxOwner* TakeOwner();
    void AddRequest(LobbyVfxRequest* request) {
        m_mutex.Lock();
        m_requests.push_back(request);
        m_mutex.Unlock();
    }
    void PlayScreen(const Pe::EffectParam& param, MapObject* object);

    ao::CMutex m_mutex;                             // +0x008 (0x30B)
    std::vector<LobbyVfxRequest*> m_requests;       // +0x038
    std::vector<LobbyVfxRequest*> m_mapEffects;     // +0x050 stay for the whole map
    std::vector<LobbyScreenRequest*> m_screenRequests;    // +0x068
    std::vector<LobbyScreenRequest*> m_mapScreenEffects;  // +0x080
    std::vector<CLobbyVfxOwner*> m_owners;          // +0x098
};
static_assert(sizeof(VfxManager) == 0xb0, "VfxManager size");

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
