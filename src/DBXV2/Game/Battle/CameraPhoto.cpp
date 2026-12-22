#include "Game/Battle/CameraPhoto.h"
#include "Game/Battle/CameraInternal.h"
#include "Drv/Drv.h"
#include "Game/Common/Chara.h"
#include "Game/Common/FrameTiming.h"
#include "Game/Common/GameRenderPass.h"
#include "Game/Common/Scene.h"
#include "Game/Lobby/ILobbyChara.h"
#include "Game/Lobby/LobbyCharaEntry.h"
#include "XG/Heap.h"
#include "ao/System.h"
#include <math.h>
#include <string.h>

// The original client imports the data of this specialization.
namespace XG {
extern template class RENDERPASS_API Singleton<Game::Common::GameRenderPass>;
}

// Options of the player and raw input, as in CameraSystem.
int sub_1402eef20(unsigned int button);  // whether a button of the pad is held (GUESS)
int sub_1402ed9c0(unsigned int key);     // whether a key is held
extern "C" __declspec(dllimport) void* __stdcall TlsGetValue(unsigned long index);

extern float g_1414c10a8;  // 0.3, share of the speed at the smallest field of view
extern float g_1414c10ac;  // 0.03, growth of a rate per frame
extern float g_1414c10b0;  // 1.0, speed
extern float g_1414c10b4;  // 5 degrees, smallest field of view
extern float g_1414c10b8;  // 45 degrees, largest field of view

namespace XG { namespace Game { namespace Battle {

// Partial views of other classes; names are GUESSES.
int IsPlayableMaster(int charaId);  // sub_1402900d0
int IsInputFlippedX();              // 0x140859810
int IsInputFlippedY();              // 0x140859a30

typedef PostFx::PostFxStateMgr<PostFx::PostFxState_Yebis, PostFx::IPostFxDataCtrlr_Yebis, PostFx::PostFxDataCtrlr_Yebis>
    PhotoPostFxMgr;
static inline PhotoPostFxMgr* GetPostFxMgr() {
    char* scene = reinterpret_cast<char*>(Common::Scene::GetInstancePtr());
    return *reinterpret_cast<PhotoPostFxMgr**>(scene + 0x290);
}
static inline void SetPostFxState(PhotoPostFxMgr* mgr, const PostFx::PostFxState_Yebis& state, unsigned int screen) {
    if (mgr->m_states && screen < mgr->m_screen_num) mgr->m_states[screen] = state;
}

struct PhotoPad {
    unsigned char unk000[0x100];
    Eva::EmVector m_move100;
    Eva::EmVector m_turn110;
};
struct PhotoMouse {
    int m_x00;
    int m_y04;
    int m_moveX08;
    int m_moveY0c;
    unsigned int m_buttons10;
    int unk14[2];
    int m_wheel1c;
};
struct PhotoBattle {
    unsigned char unk0000[0xd548];
    struct PhotoBattleState {
        unsigned char unk000[0x18c];
        int m_state18c;
    }* m_stated548;

    int GetWordD524();  // sub_1401562d0
};
struct PhotoLobbyMenu {
    int IsOpen();  // sub_14040da60
};
extern PhotoLobbyMenu* g_1415886c8;
struct PhotoStage {
    unsigned char unk000[0x7f4];
    float m_waterHeight7f4;
};
extern PhotoStage* g_1415851d8;

// Two parts of a costume that may be large.
struct PhotoCharaParts {
    int unk00[3];
    unsigned short m_part0c;
    unsigned short m_part0e;
};
// The table of what is large enough to hide it from further away: a costume or
// part, alone or during an action.
struct PhotoLargeEntry {
    int IsNotMaster() const;     // 0x140861c60
    int HasPart() const;         // 0x140861b90
    int HasSlot() const;         // 0x140861ba0
    short GetSlot() const;       // 0x140861b50
    int HasChara() const;        // 0x140861b80
    short GetChara() const;      // 0x140861b40
    int IsAction(unsigned short action, unsigned int time) const;  // 0x140861c20
    int IsPlace(int place) const;  // 0x140861cd0

    unsigned short m_part00;
    short m_slot02;
    char m_code04[4];
    unsigned short m_place08;    // 0: battle, 1: lobby, above: both
    short m_action0a;
    short m_firstFrame0c;
    short m_lastFrame0e;
};
struct PhotoLargeTable {
    const PhotoLargeEntry* GetEntries() const;  // 0x140861b70
    int Find(unsigned short part, short slot, int chara, int place, unsigned short action, unsigned int time) const;  // 0x14079deb0
    int FindParts(const PhotoCharaParts* parts, int chara, int place, unsigned short action, unsigned int time) const;  // 0x14079de10

    __forceinline int FindInline(const PhotoCharaParts* parts, int chara, int place, int action, unsigned int time) const {
        if (Find(parts->m_part0c, 6, chara, place, action, time)) return 1;
        if (Find(parts->m_part0e, 7, chara, place, action, time)) return 1;
        return 0;
    }
    unsigned char unk00[8];
    int m_count08;
    int m_offset0c;
};
struct PhotoDataManager {
    PhotoLargeTable* GetLargeTable();  // sub_14086acd0
};
extern Lobby::LobbyCharaTable* g_141568240;

struct PhotoMobView {
    unsigned char unk0000[0x40];
    int m_kind40;
    unsigned int m_index44;
    unsigned char unk0048[0x74 - 0x48];
    unsigned int m_flags74;       // 8: hidden, too near to the camera
    unsigned char unk0078[0xbc - 0x78];
    int m_charaId0bc;
    unsigned short m_costume0c0;
    unsigned char unk00c4[0x1288 - 0xc4];
    int m_action1288;
    unsigned char unk128c[0x12a0 - 0x128c];
    unsigned int m_actionTime12a0;
};
static inline PhotoMobView* PhotoView(Mob* mob) { return reinterpret_cast<PhotoMobView*>(mob); }

// What GetData gives: the data of an avatar as Lobby::LobbyCharaEntry, but the
// members here follow how a copy of it is made.
struct PhotoCharaData {
    struct Block00 {
        int unk00[3];
        PhotoCharaParts m_parts0c;
        int unk1c[21];
        short unk70;
    } m_block00;
    short unk74;
    short unk76;
    short unk78;
    short unk7a;
    int unk7c;
    int unk80;
    int unk84;
    int unk88;
    int unk8c;
    int unk90;
    struct Block94 {
        short unk00[8];
    } m_block94;
    short unka4;
    int unka8;
    std::string m_nameb0;
    struct Blockd0 {
        __int64 unk00[2];
    } m_blockd0;
};
static_assert(sizeof(PhotoCharaData) == 0xe0, "PhotoCharaData size");

// The model a lobby character rides on or in.
struct PhotoRideModel {
    void ShowAll();                                              // 0x140043400
    void HideNear(const Eva::EmVector* position, float radius);  // 0x14049b1d0
};
struct PhotoRide {
    PhotoRideModel* GetModel();  // 0x1404a0200
};
struct PhotoBody : CameraMobBody {};
struct PhotoCharaCostume {
    virtual void v00(); virtual void v01(); virtual void v02(); virtual void v03(); virtual void v04();
    virtual void v05(); virtual void v06(); virtual void v07(); virtual void v08(); virtual void v09();
    virtual void v10(); virtual void v11(); virtual void v12(); virtual void v13(); virtual void v14();
    virtual void v15(); virtual void v16(); virtual void v17(); virtual void v18(); virtual void v19();
    virtual void v20(); virtual void v21(); virtual void v22(); virtual void v23(); virtual void v24();
    virtual void v25(); virtual void v26(); virtual void v27(); virtual void v28();
    virtual int GetCostume();  // slot 29
};
struct PhotoCharaKind {
    unsigned char unk000[0x11c];
    int m_kind11c;
};
struct PhotoLobbyChara {
    virtual void v00(); virtual void v01(); virtual void v02(); virtual void v03(); virtual void v04();
    virtual void v05(); virtual void v06(); virtual void v07(); virtual void v08(); virtual void v09();
    virtual void v10(); virtual void v11(); virtual void v12(); virtual void v13(); virtual void v14();
    virtual void v15(); virtual void v16(); virtual void v17(); virtual void v18(); virtual void v19();
    virtual void v20(); virtual void v21(); virtual void v22(); virtual void v23(); virtual void v24();
    virtual void v25(); virtual void v26(); virtual void v27(); virtual void v28(); virtual void v29();
    virtual void v30(); virtual void v31(); virtual void v32(); virtual void v33(); virtual void v34();
    virtual void v35(); virtual void v36(); virtual void v37(); virtual void v38(); virtual void v39();
    virtual void v40(); virtual void v41(); virtual void v42(); virtual void v43(); virtual void v44();
    virtual void v45(); virtual void v46(); virtual void v47();
    virtual int IsAlwaysShown();  // slot 48

    Eva::EmVector GetCenterPos();  // 0x140487df0
    int IsState3();                // 0x1404894a0, m_word3b0 == 3
    int IsHologram();              // 0x140489040, m_word3a0 == 1

    int GetSizeKind() const { return m_kind518 ? m_kind518->m_kind11c : m_sizeKind9c4; }

    unsigned char unk008[0x380 - 8];
    int m_charaId380;
    unsigned char unk384[0x3b4 - 0x384];
    unsigned int m_flags3b4;
    unsigned char unk3b8[0x3c4 - 0x3b8];
    unsigned int m_flags3c4;      // 1: hidden, too near to the camera
    unsigned char unk3c8[0x400 - 0x3c8];
    int m_costume400;
    unsigned char unk404[0x518 - 0x404];
    PhotoCharaKind* m_kind518;
    unsigned char unk520[0x5a8 - 0x520];
    void* m_body5a8;
    unsigned char unk5b0[0x610 - 0x5b0];
    PhotoRide* m_ride610;
    unsigned char unk618[0x680 - 0x618];
    int m_action680;
    unsigned char unk684[0x694 - 0x684];
    unsigned int m_actionTime694;
    unsigned char unk698[0x9c4 - 0x698];
    int m_sizeKind9c4;
};
static inline PhotoLobbyChara* PhotoView(Lobby::ILobbyChara* chara) { return reinterpret_cast<PhotoLobbyChara*>(chara); }

struct PhotoCharaManager {
    static PhotoCharaManager* GetInstance();  // 0x1403bc240
    virtual void v00(); virtual void v01(); virtual void v02(); virtual void v03(); virtual void v04();
    virtual unsigned int GetCount();       // slot 5
    virtual void v06();
    virtual unsigned int GetId(unsigned int index); // slot 7
    virtual void v08();
    virtual int IsValid(unsigned int id);           // slot 9
    virtual void v10();
    virtual Lobby::ILobbyChara* Get(unsigned int id);  // slot 11
};

template <class T>
struct PhotoSingleton {
    static T* s_instance;
    static T* GetInstance() {
        if (!s_instance) s_instance = XG_NEW T();
        return s_instance;
    }
};
struct PhotoMap {
    unsigned char unk00[0x70];
    struct PhotoWorld* m_world70;
};
// Gives the map of the lobby or of the matching lobby.
struct PhotoMapOwner : PhotoSingleton<PhotoMapOwner> {
    PhotoMapOwner();     // 0x1403b2740
    PhotoMap* GetMap();  // 0x1403b2c30
    void* m_vtable00;
};
struct PhotoLobbyConfig : PhotoSingleton<PhotoLobbyConfig> {
    PhotoLobbyConfig();  // 0x1403d0da0
    unsigned char unk000[0x44];
    float m_cameraSize44;
    unsigned char unk048[0x130 - 0x48];
};
struct PhotoHologramManager : PhotoSingleton<PhotoHologramManager> {
    PhotoHologramManager();  // 0x1404a80c0
    float GetScale() const { return m_sets570[m_set568 == 1].scale00; }
    unsigned char unk000[0x568];
    int m_set568;
    int unk56c;
    struct Set {
        float scale00;
        unsigned char unk04[0x5c];
    } m_sets570[2];
    unsigned char unk630[0x6d0 - 0x630];
};
extern template PhotoMapOwner* PhotoSingleton<PhotoMapOwner>::s_instance;              // 0x141585210
extern template PhotoLobbyConfig* PhotoSingleton<PhotoLobbyConfig>::s_instance;        // 0x141588110
extern template PhotoHologramManager* PhotoSingleton<PhotoHologramManager>::s_instance;  // 0x141588260
void MoveLobbyCamera(Eva::EmVector* position, const Eva::EmVector* target);  // 0x1403bab60, keeps off the walls

// The physics library, as far as it is used here.
struct PhotoAllocator {
    virtual void v00();
    virtual void* BlockAlloc(int size);                 // slot 1
    virtual void v02();
    virtual void v03();
    virtual void BufferFree(void* buffer, int bytes);   // slot 4
};
struct PhotoThreadMemory {
    unsigned char unk00[0x58];
    PhotoAllocator* m_heap58;
};
extern unsigned long g_1418873e4;         // TLS index
PhotoAllocator* GetContainerAllocator();  // 0x140ab7dc0
struct PhotoShape {
    static void* operator new(size_t size) {
        PhotoThreadMemory* memory = static_cast<PhotoThreadMemory*>(TlsGetValue(g_1418873e4));
        return memory->m_heap58->BlockAlloc(static_cast<int>(size));
    }
    static void operator delete(void*, size_t) {}
    PhotoShape(const Eva::EmVector* center, float radius);  // 0x140c7de00
    void RemoveReference();                                  // 0x140ab7e60

    void* m_vtable00;
    unsigned short m_memSize08;
    unsigned short m_references0a;
    unsigned char unk0c[0x50 - 0xc];
};
static inline PhotoShape* CreateShape(const Eva::EmVector* center, float radius) {
    PhotoShape* shape = new PhotoShape(center, radius);
    shape->m_memSize08 = sizeof(PhotoShape);
    return shape;
}
struct PhotoHit {
    unsigned char unk00[0x48];
    unsigned int m_body48;
    unsigned char unk4c[0x60 - 0x4c];
    unsigned __int64 m_part60;
    unsigned char unk68[8];
};
struct PhotoHits {
    PhotoHits() : m_data00(nullptr), m_size08(0), m_capacity0c(0x80000000) {}
    ~PhotoHits() {
        PhotoAllocator* allocator = GetContainerAllocator();
        m_size08 = 0;
        if (m_capacity0c >= 0) allocator->BufferFree(m_data00, (m_capacity0c & 0x3fffffff) * sizeof(PhotoHit));
    }
    PhotoHit* m_data00;
    int m_size08;
    int m_capacity0c;
};
// The objects of the bodies, by body number.
struct PhotoBodyObjects {
    void** Get(unsigned int body) const {
        const unsigned __int64 index = body;
        if (m_size18 > body && ((m_used08[index >> 5] >> (index & 31)) & 1)) return &m_objects20[index];
        return nullptr;
    }
    void* unk00;
    unsigned int* m_used08;
    int unk10[2];
    unsigned int m_size18;
    void** m_objects20;
};
struct PhotoBodyProperties {
    PhotoBodyObjects** Get(const unsigned short* key, PhotoBodyObjects** other);  // 0x140c7d3d0
};
struct PhotoWorld {
    unsigned char unk00[0x98];
    PhotoBodyProperties m_properties98;

    __forceinline void** GetOwner(unsigned int body, unsigned short key) {
        PhotoBodyObjects* none = nullptr;
        PhotoBodyObjects* objects = *m_properties98.Get(&key, &none);
        if (!objects) return nullptr;
        return objects->Get(body);
    }
};
int CollectHits(PhotoWorld* world, const PhotoShape* shape, const Eva::EmMatrix* matrix, const Eva::EmVector* position,
                int mask, PhotoHits* hits);  // 0x14030a400
int CastSphere(PhotoWorld* world, float radius, const Eva::EmVector* from, const Eva::EmVector* to, int mask,
               Eva::EmVector* hit, Eva::EmVector* normal, float* fraction);  // 0x140144db0
extern void* g_1415827e8;
extern std::vector<PhotoMap*> g_141587a58;  // the loaded stages

// Something thrown or built by a mob.
struct PhotoOwnedObject {
    unsigned char unk00[0x78];
    int m_kind78;
    int m_owner7c;
};

enum {
    KEY_UP = 0xc8,
    KEY_LEFT = 0xcb,
    KEY_RIGHT = 0xcd,
    KEY_DOWN = 0xd0,
    BUTTON_ROLL_LEFT = 0x100000,
    BUTTON_ROLL_RIGHT = 0x200000,
    BUTTON_BACK = 0x1000000,
    BUTTON_FORWARD = 0x2000000,
    BUTTON_ZOOM_OUT = 0x4000000,
    BUTTON_ZOOM_IN = 0x8000000,
};
static const int kMobs = 14;
static const float kViewScale = 2.41421356f;  // 1 / tan(22.5 degrees)

static inline void TurnDirection(Eva::EmVector* v, const Eva::EmMatrix& m) {
    v->v = _mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(v->x), m.r[0]),
                                 _mm_mul_ps(_mm_set1_ps(v->y), m.r[1])),
                      _mm_mul_ps(_mm_set1_ps(v->z), m.r[2]));
}
static inline float ClampCosine(const float& value) {
    if (value < -1.0f) return -1.0f;
    if (value > 1.0f) return 1.0f;
    return value;
}
static __forceinline Eva::EmQuat QuatFromAxis(const Eva::EmVector& axis, float angle) {
    const float s = sinf(angle * 0.5f);
    const float c = cosf(angle * 0.5f);
    Eva::EmQuat q;
    q.v = _mm_setr_ps(axis.x * s, axis.y * s, axis.z * s, c);
    return q;
}
static inline Eva::EmVector NormalizedParts(Eva::EmVector v) {
    NormalizeParts(&v);
    return v;
}
static inline void AddTo(Eva::EmVector* v, const Eva::EmVector& a) { v->v = _mm_add_ps(v->v, a.v); }
static inline Eva::EmVector MulAll(float t, const Eva::EmVector& a) {
    const Eva::EmVector all(t, t, t, t);
    Eva::EmVector r;
    r.v = _mm_mul_ps(all.v, a.v);
    return r;
}
static inline Eva::EmVector MulBy(float t, const Eva::EmVector& a) {
    Eva::EmVector r;
    r.v = _mm_set1_ps(t);
    r.v = _mm_mul_ps(r.v, a.v);
    return r;
}
static inline Eva::EmVector ScaleTo(const Eva::EmVector& v, float t) {
    Eva::EmVector r;
    r.v = _mm_mul_ps(v.v, _mm_set1_ps(t));
    return r;
}

inline PhotoModeSwitcher::PhotoModeSwitcher() {
    Common::GameRenderPassStateMgr* manager = Common::GameRenderPass::GetInstancePtr()->GetGRPStateMgr();
    if (manager) {
        Common::GameRenderPassState state;
        manager->GetCurrentState(state);
        m_enabled = state.unk4c;
    } else {
        m_enabled = 0;
    }
}

// Turns the mode of the render pass on or off, one step for each call.
__forceinline void PhotoModeSwitcher::UpdateState() {
    Common::GameRenderPassStateMgr* manager = Common::GameRenderPass::GetInstancePtr()->GetGRPStateMgr();
    if (!manager) return;
    Common::GameRenderPassState state;
    manager->GetCurrentState(state);
    if (m_enabled) {
        if (!state.unk48) {
            state.unk48 = 1;
        } else if (!state.unk4c) {
            state.unk4c = 1;
            state.unk50 = 0;
        } else if (!state.unk50) {
            state.unk50 = 1;
        } else {
            return;
        }
    } else {
        if (!state.unk4c && !state.unk50) return;
        state.unk4c = 0;
        state.unk50 = 0;
    }
    manager->UpdateState(state);
}

CameraPhoto::CameraPhoto(Mob*, int lobby)
    : m_move3a0(Eva::EmMathConst::vW), m_moveRate3b0(Eva::EmMathConst::vW), m_turnRate3c0(Eva::EmMathConst::vW),
      m_startPosition3d0(Eva::EmMathConst::vW), m_step3f0(Eva::EmMathConst::vW), m_position400(Eva::EmMathConst::vW),
      m_lastPosition410(Eva::EmMathConst::vW), m_safePosition420(Eva::EmMathConst::vW), m_waitTime440(0.0f),
      m_rollHoldTime444(0.0f), m_rollWaitTime448(0.0f), m_moved5c0(0), m_lobby610(lobby) {
    memset(&m_center620, 0, sizeof(m_center620));
    m_radius630 = 1.0f;
    m_maxHeight634 = 0.0f;
    m_minHeight638 = 1000.0f;
    m_size640 = 0.55f;
    m_minFov644 = g_1414c10b4;
    m_maxFov648 = g_1414c10b8;
    m_locked654 = false;
    m_large5c8.reserve(kMobs);
    for (unsigned int i = 0; i < kMobs; i++) m_large5c8.push_back(0);
    CameraPhoto::vf01();
}

int PhotoLargeTable::FindParts(const PhotoCharaParts* parts, int chara, int place, unsigned short action,
                               unsigned int time) const {
    if (Find(parts->m_part0c, 6, chara, place, action, time)) return 1;
    if (Find(parts->m_part0e, 7, chara, place, action, time)) return 1;
    return 0;
}

static __forceinline int IsLargeCostume(const PhotoLargeTable* table, unsigned short costume, int chara, int place,
                                        int action, unsigned int time) {
    return table->Find(costume, -1, chara, place, action, time);
}
static __forceinline int HasLargeParts(const PhotoLargeTable* table, const PhotoCharaParts* parts, int chara, int place,
                                       int action, unsigned int time) {
    return table->FindParts(parts, chara, place, action, time);
}

// Collects the characters of the lobby that are large.
void CameraPhoto::FindLargeLobbyCharas() {
    PhotoCharaManager* manager = PhotoCharaManager::GetInstance();
    const unsigned int count = manager->GetCount();
    m_largeCharas5e0.clear();
    m_largeCharaIds5f8.clear();
    m_largeCharas5e0.reserve(count);
    m_largeCharaIds5f8.reserve(count);
    PhotoLargeTable* table = reinterpret_cast<PhotoDataManager*>(g_141568308)->GetLargeTable();
    for (unsigned int i = 0; i < count; i++) {
        Lobby::ILobbyChara* chara = manager->Get(manager->GetId(i));
        const unsigned int id = manager->GetId(i);
        PhotoLobbyChara* view = PhotoView(chara);
        if (IsMasterChara(view->m_charaId380)) {
            const PhotoCharaData data = *reinterpret_cast<const PhotoCharaData*>(chara->GetData());
            const PhotoCharaParts* parts = &data.m_block00.m_parts0c;
            if (table->FindInline(parts, view->m_charaId380, 1, view->m_action680, view->m_actionTime694)) {
                m_largeCharas5e0.push_back(chara);
                m_largeCharaIds5f8.push_back(id);
            }
        } else {
            PhotoCharaCostume* body = static_cast<PhotoCharaCostume*>(view->m_body5a8);
            const int costume = body ? body->GetCostume() : view->m_costume400;
            if (IsLargeCostume(table, costume, view->m_charaId380, 1, view->m_action680, view->m_actionTime694)) {
                m_largeCharas5e0.push_back(chara);
                m_largeCharaIds5f8.push_back(id);
            }
        }
    }
}

void CameraPhoto::ShowLobbyCharas() {
    PhotoCharaManager* manager = PhotoCharaManager::GetInstance();
    const unsigned int count = manager->GetCount();
    for (unsigned int i = 0; i < count; i++) {
        PhotoLobbyChara* chara = PhotoView(manager->Get(manager->GetId(i)));
        chara->m_flags3c4 &= ~1;
        chara->m_ride610->GetModel()->ShowAll();
    }
}

int PhotoLargeTable::Find(unsigned short part, short slot, int chara, int place, unsigned short action,
                          unsigned int time) const {
    if (IsMasterChara(chara) && !IsPlayableMaster(chara)) return 0;
    const int notMaster = static_cast<unsigned int>(chara - 100) > 9;
    const PhotoLargeEntry* entry = GetEntries();
    for (int i = 0; i < m_count08; i++, entry++) {
        if (!entry->IsPlace(place)) continue;
        if (notMaster != entry->IsNotMaster()) continue;
        if (entry->HasPart() && entry->m_part00 != part) continue;
        if (entry->HasSlot() && entry->GetSlot() != slot) continue;
        if (entry->HasChara() && entry->GetChara() != chara) continue;
        if (entry->IsAction(action, time)) return 1;
    }
    return 0;
}

void CameraPhoto::vf01() {
    CameraBase::vf01();
    PhotoPostFxMgr* postFx = GetPostFxMgr();
    if (postFx) postFx->GetState(m_postFx450, 0);
    m_move3a0 = Eva::EmMathConst::vW;
    for (unsigned int i = 0; i < kMobs; i++) m_large5c8[i] = 0;
    m_minFov644 = g_1414c10b4;
    m_maxFov648 = g_1414c10b8;
    m_moved5c0 = 0;
    CameraBattleSystem* battle = g_1415681c0;
    if (!battle) return;
    for (unsigned int i = 0; i < kMobs; i++) {
        PhotoMobView* mob = PhotoView(battle->GetMob(i));
        if (!mob) continue;
        const int chara = mob->m_charaId0bc;
        PhotoLargeTable* table = reinterpret_cast<PhotoDataManager*>(g_141568308)->GetLargeTable();
        if (static_cast<unsigned int>(chara - 100) > 9) {
            m_large5c8[i] = IsLargeCostume(table, mob->m_costume0c0, chara, 0, mob->m_action1288, mob->m_actionTime12a0);
        } else {
            const Lobby::LobbyCharaEntry* entry = g_141568240->Find(i);
            if (entry) {
                m_large5c8[i] = HasLargeParts(table, &reinterpret_cast<const PhotoCharaData*>(entry)->m_block00.m_parts0c,
                                                chara, 0, mob->m_action1288, mob->m_actionTime12a0);
            }
        }
    }
}

void CameraPhoto::Setup(const Eva::EmCamera* camera, const Eva::EmVector* center, float radius, float maxHeight,
                        float minHeight, float waterHeight, float minFov, float maxFov, float smallDistance,
                        float largeDistance) {
    if (!camera) return;
    Eva::EmCamera* own = vf24();
    own->SetPosition(camera->GetPosition());
    own->SetInterest(camera->GetInterest());
    own->SetUpVector(camera->GetUpVector());
    own->SetFovY(camera->GetFovY());
    own->SetRoll(camera->GetRoll());
    own->SetAspect(camera->GetAspect());
    own->SetNearClip(camera->GetNearClip());
    own->SetFarClip(camera->GetFarClip());
    m_fovY048 = camera->GetFovY();
    if (center) m_center620 = *center;
    m_radius630 = radius;
    m_maxHeight634 = maxHeight;
    m_minHeight638 = minHeight;
    m_waterHeight63c = waterHeight;
    if (m_radius630 < 0.0f) m_radius630 = 0.0f;
    m_minFov644 = minFov;
    m_maxFov648 = maxFov;
    m_smallDistance64c = smallDistance;
    m_largeDistance650 = largeDistance;
    FindLargeLobbyCharas();
}

// Slides along the walls, in up to five steps.
__forceinline void CameraPhoto::MoveInBattle() {
    m_position400 = m_camera008->GetPosition();
    for (unsigned int i = 0; i < 5; i++) {
        Eva::EmVector hit;
        Eva::EmVector normal;
        float fraction;
        if (!CastSphere(0.5f, &m_lastPosition410, &m_position400, 0x1f, &hit, &normal, &fraction)) {
            m_lastPosition410 = m_position400;
            m_camera008->SetPosition(m_position400);
            return;
        }
        const Eva::EmVector way = Sub(m_position400, m_lastPosition410);
        const Eva::EmVector back = MulAll(1.5f, Mul(fraction - 1.0f, way));
        if (fraction <= 0.0f) {
            m_position400 = m_lastPosition410;
            m_lastPosition410 = m_safePosition420;
            m_camera008->SetPosition(m_position400);
            return;
        }
        if (LengthSquared(way) >= 1.1920929e-07f) {
            m_position400 = Add(back, m_position400);
            m_safePosition420 = m_lastPosition410;
        }
    }
    m_camera008->SetPosition(m_position400);
}

void CameraPhoto::Update(float dt, unsigned __int64 pad, int arg, const Eva::EmVector* move, const Eva::EmVector* turn) {
    m_switcher430.UpdateState();
    if (m_waitTime440 <= 0.0f) UpdateInput(pad, arg, move, turn);
    m_waitTime440 -= dt;
    Eva::EmQuat both;
    {
        Eva::EmVector position = m_camera008->GetPosition();
        const Eva::EmVector interest = m_camera008->GetInterest();
        Eva::EmVector axis = Sub(interest, position);
        Normalize(&axis);
        Eva::EmVector direction = axis;
        Eva::EmMatrix matrix;
        RotationAxis(&matrix, &axis, m_vector030.z * kDegToRad);
        const Eva::EmVector side = NormalizedParts(Cross(TransformPoint(Eva::EmMathConst::vY, matrix), direction));
        const Eva::EmVector up = Cross(direction, side);
        m_step3f0 = Add(Mul(m_move3a0.y, up), Mul(m_move3a0.z, direction));
        AddTo(&m_step3f0, Mul(m_move3a0.x, side));
        Eva::EmQuat pitch = QuatFromAxis(side, m_vector030.x * kDegToRad);
        const Eva::EmQuat yaw = QuatFromAxis(up, m_vector030.y * kDegToRad);
        both = yaw;
        Eva::EmQuat rotation = Eva::EmMathConst::qIdentity;
        both = *MultiplyQuat(&both, &pitch);
        MultiplyQuat(&rotation, &both);
        LimitPitch(&rotation, &axis, Eva::EmMathConst::vY);
        MatrixFromQuat(&matrix, &rotation);
        const Eva::EmVector turned = Sub(interest, TransformNormal(Sub(m_camera008->GetInterest(), position), matrix));
        position.x = turned.x;
        position.y = turned.y;
        position.z = turned.z;
        position.w = 1.0f;
        position = Add(position, m_step3f0);
        m_camera008->SetPosition(position);
        const Eva::EmVector ahead = Normalized(Sub(Add(m_step3f0, interest), position));
        m_camera008->SetInterest(Add(position, MulAll(5.0f, ahead)));
    }
    if (!m_lobby610) {
        if (!g_1415681c0 || !g_1415681c0->m_word6f28) MoveInBattle();
    } else {
        MoveInLobby(&both);
    }
    m_camera008->SetRoll(m_vector030.z * kDegToRad);
    m_camera008->SetFovY(m_fovY048);
    if (!m_switcher430.IsEnabled()) {
        PhotoPostFxMgr* postFx = GetPostFxMgr();
        if (postFx) {
            PostFx::PostFxState_Yebis state;
            postFx->GetState(state, 0);
            const float scale = tanf(m_camera008->GetFovY());
            *reinterpret_cast<float*>(&state.u2c) = *reinterpret_cast<float*>(&m_postFx450.u2c) / scale;
            SetPostFxState(postFx, state, 0);
        }
    }
    if (!m_lobby610) {
        HideNearMobs();
    } else {
        HideNearLobbyCharas();
    }
}

void CameraPhoto::vf02(float dt, unsigned __int64 pad, void*) {
    Update(dt, pad, 0, nullptr, nullptr);
}

// Grows a rate up to 1 while the value keeps its sign.
static void UpdateRate(float value, float last, float* rate, int smooth, float scale) {
    if (!smooth) {
        *rate = 1.0f;
        return;
    }
    const int sign = value > 0.0f ? 1 : (value >= 0.0f ? 0 : -1);
    const int lastSign = last > 0.0f ? 1 : (last >= 0.0f ? 0 : -1);
    if (sign == 0) {
        *rate = 0.0f;
        return;
    }
    const float step = g_1414c10ac * scale;
    if (sign == lastSign) {
        *rate += step;
        if (*rate > 1.0f) *rate = 1.0f;
    } else {
        *rate = step;
    }
}

void CameraPhoto::HideMob(Mob* mob, int part) {
    const int kind = PhotoView(mob)->m_kind40;
    if (kind == 1) {
        if (part == 7) return;
    } else if (kind == 2) {
        if (part == 7) return;
    }
    if (!mob->vf65()) PhotoView(mob)->m_flags74 |= 8;
}

// Adds to the turn what keeps the direction 60 degrees away from straight up and down.
void CameraPhoto::LimitPitch(Eva::EmQuat* turn, const Eva::EmVector* direction, const Eva::EmVector& up) {
    const float limit = 1.04719755f;
    Eva::EmVector turned = *direction;
    Eva::EmMatrix matrix;
    MatrixFromQuat(&matrix, turn);
    TurnDirection(&turned, matrix);
    NormalizeParts(&turned);
    const float above = acosf(ClampCosine(Dot(up, turned)));
    if (limit > above) {
        Eva::EmQuat back = QuatFromAxis(Cross(turned, Negate(up)), limit - above);
        MultiplyQuat(turn, &back);
    }
    const float below = acosf(Dot(Negate(up), turned));
    if (limit > below) {
        Eva::EmQuat back = QuatFromAxis(Cross(turned, up), limit - below);
        MultiplyQuat(turn, &back);
    }
}

// Keeps the camera inside the sphere, between the heights and off the walls.
void CameraPhoto::MoveInLobby(const Eva::EmQuat*) {
    if (g_1415681c0 && g_1415681c0->m_word6f28) return;
    Eva::EmVector position = m_camera008->GetPosition();
    if (m_radius630 > 0.0f) {
        const Eva::EmVector offset = Sub(position, m_center620);
        const float squared = LengthSquared(offset);
        if (squared > m_radius630 * m_radius630) {
            const float distance = sqrtf(squared);
            position = Sub(position, ScaleTo(offset, (distance - m_radius630) / distance));
        }
    }
    if (m_maxHeight634 > 0.0f) {
        float limit = m_maxHeight634;
        if (m_waterHeight63c > -1000.0f && g_1415851d8) limit += g_1415851d8->m_waterHeight7f4 - m_waterHeight63c;
        if (position.y > limit) position.y = limit;
    }
    if (m_minHeight638 < 1000.0f && position.y < m_minHeight638) position.y = m_minHeight638;
    m_position400 = position;
    const float size = m_size640;
    PhotoMap* map = PhotoMapOwner::GetInstance()->GetMap();
    if (!map) return;
    PhotoWorld* world = map->m_world70;
    if (!world) return;
    for (unsigned int i = 0; i < 5; i++) {
        Eva::EmVector hit;
        Eva::EmVector normal;
        float fraction;
        if (!CastSphere(world, size, &m_lastPosition410, &m_position400, 0x16, &hit, &normal, &fraction)) {
            m_safePosition420 = m_lastPosition410;
            m_lastPosition410 = m_position400;
            break;
        }
        const Eva::EmVector way = Sub(m_position400, m_lastPosition410);
        const Eva::EmVector back = MulAll(1.5f, Mul(fraction - 1.0f, way));
        const float distance = LengthSquared(way);
        if (fraction > 0.0f) {
            if (distance >= 1.1920929e-07f) {
                m_position400 = Add(back, m_position400);
                m_safePosition420 = m_lastPosition410;
            }
        } else if (distance < 1.1920929e-07f) {
            m_position400 = Add(m_position400, MulAll(0.1f, normal));
            m_lastPosition410 = Add(m_lastPosition410, MulAll(0.1f, normal));
        } else {
            m_position400 = m_lastPosition410;
            m_lastPosition410 = m_safePosition420;
        }
    }
    m_camera008->SetPosition(m_position400);
    const Eva::EmVector& interest = m_camera008->GetInterest();
    m_camera008->SetInterest(Add(interest, Sub(m_position400, position)));
}

void CameraPhoto::SetLocked(int locked) { m_locked654 = locked != 0; }

void CameraPhoto::SetCenter(const Eva::EmVector& center) {
    m_startPosition3d0 = m_camera008->GetPosition();
    m_startInterest3e0 = m_camera008->GetInterest();
    m_waitTime440 = 0.6f;
    m_rollHoldTime444 = 0.0f;
    m_sideTo210 = center;
    float fraction;
    if (CastSphere(0.5f, &m_sideTo210, &m_startPosition3d0, 0x1f, nullptr, nullptr, &fraction)) {
        const Eva::EmVector direction = Normalized(Sub(m_sideTo210, m_startPosition3d0));
        const Eva::EmVector away = MulBy(0.5f, direction);
        m_startPosition3d0 = Add(Add(m_sideTo210, Mul(fraction, Sub(m_startPosition3d0, m_sideTo210))), away);
        m_camera008->SetPosition(m_startPosition3d0);
    }
    m_position400 = m_startPosition3d0;
    m_lastPosition410 = m_startPosition3d0;
    m_safePosition420 = m_startPosition3d0;
    if (m_lobby610 != 1) return;
    PhotoLobbyConfig* config = PhotoLobbyConfig::GetInstance();
    const float size = config->m_cameraSize44;
    const Eva::EmVector way = Sub(m_position400, m_startInterest3e0);
    const float squared = LengthSquared(way);
    Eva::EmVector target;
    if (squared > 2.0f * (m_size640 * m_size640)) {
        target = Add(m_startInterest3e0, Mul(m_size640, Normalized(way)));
    } else {
        const Eva::EmVector two(2.0f, 2.0f, 2.0f, 2.0f);
        target = Add(m_startInterest3e0, Mul(0.99f, Mul(sqrtf(squared), Normalized(way)) / two));
    }
    config->m_cameraSize44 = m_size640 + 0.1f;
    MoveLobbyCamera(&m_position400, &target);
    PhotoLobbyConfig::GetInstance()->m_cameraSize44 = size;
    m_lastPosition410 = m_position400;
    m_safePosition420 = m_position400;
    m_camera008->SetPosition(m_position400);
}

static inline void SetTranslation(Eva::EmMatrix* matrix, const Eva::EmVector& position) {
    SetIdentity(matrix);
    matrix->m[3][0] = position.x;
    matrix->m[3][1] = position.y;
    matrix->m[3][2] = position.z;
}
static inline float MaxRef(float a, float b) { return a > b ? a : b; }

// Hides the mobs the camera is inside of, and large ones from further away.
void CameraPhoto::HideNearMobs() {
    const Eva::EmVector position = m_camera008->GetPosition();
    if (!g_1415827e8 || static_cast<int>(g_141587a58.size()) <= 0) return;
    PhotoMap* map = g_141587a58[0];
    if (!map) return;
    PhotoWorld* world = map->m_world70;
    if (!world) return;
    int hidden[kMobs];
    memset(hidden, 0, sizeof(hidden));
    const float radius = MaxRef(m_camera008->GetNearClip(), 0.01f);
    Eva::EmVector zero;
    zero.v = _mm_setzero_ps();
    PhotoShape* shape = CreateShape(&zero, radius);
    Eva::EmMatrix matrix;
    SetTranslation(&matrix, position);
    PhotoHits hits;
    if (CollectHits(world, shape, &matrix, &position, 0xe, &hits)) {
        for (int i = 0; i < hits.m_size08; i++) {
            const PhotoHit& hit = hits.m_data00[i];
            const unsigned int body = hit.m_body48 & 0xffffff;
            if (body == 0xffffff) continue;
            const unsigned __int64 part = hit.m_part60;
            void** owner = world->GetOwner(body, 100);
            if (!owner) continue;
            Mob* mob = static_cast<Mob*>(*owner);
            hidden[PhotoView(mob)->m_index44] = 1;
            HideMob(mob, static_cast<int>(part));
        }
    } else if (CollectHits(world, shape, &matrix, &position, 0x22, &hits)) {
        CameraBattleSystem* battle = g_1415681c0;
        for (int i = 0; i < hits.m_size08; i++) {
            const PhotoHit& hit = hits.m_data00[i];
            const unsigned int body = hit.m_body48 & 0xffffff;
            if (body == 0xffffff) continue;
            const unsigned __int64 part = hit.m_part60;
            void** owner = world->GetOwner(body, 0x66);
            if (!owner) continue;
            PhotoOwnedObject* object = static_cast<PhotoOwnedObject*>(*owner);
            if (object->m_kind78 != 0x21) continue;
            hidden[object->m_owner7c] = 1;
            HideMob(battle->GetMob(object->m_owner7c), static_cast<int>(part));
        }
    } else if (CollectHits(world, shape, &matrix, &position, 0x20, &hits)) {
        CameraBattleSystem* battle = g_1415681c0;
        for (int i = 0; i < hits.m_size08; i++) {
            const PhotoHit& hit = hits.m_data00[i];
            const unsigned int body = hit.m_body48 & 0xffffff;
            if (body == 0xffffff) continue;
            const unsigned __int64 part = hit.m_part60;
            void** owner = world->GetOwner(body, 0x66);
            if (!owner) continue;
            PhotoOwnedObject* object = static_cast<PhotoOwnedObject*>(*owner);
            if (object->m_kind78 != 0x23) continue;
            hidden[object->m_owner7c] = 1;
            HideMob(battle->GetMob(object->m_owner7c), static_cast<int>(part));
        }
    }
    CameraBattleSystem* battle = g_1415681c0;
    if (battle) {
        if (m_moved5c0) {
            for (int i = 0; i < kMobs; i++) {
                Mob* mob = battle->GetMob(i);
                if (!mob || hidden[i] || !m_large5c8[i]) continue;
                Eva::EmVector center;
                if (View(mob)->m_body4d8) {
                    View(mob)->m_body4d8->GetBonePosition(&center, 4);
                } else {
                    center = mob->GetCenterPos();
                }
                const float distance = Length(Sub(center, position));
                if (tanf(m_fovY048 * 0.5f) * distance * kViewScale > 2.0f) continue;
                if (!mob->vf65()) PhotoView(mob)->m_flags74 |= 8;
                hidden[PhotoView(mob)->m_index44] = 1;
            }
        }
        for (int i = 0; i < kMobs; i++) {
            Mob* mob = battle->GetMob(i);
            if (mob && !hidden[i]) ShowMob(mob);
        }
    }
    shape->RemoveReference();
}

// The same for the characters of the lobby.
void CameraPhoto::HideNearLobbyCharas() {
    const Eva::EmVector position = m_camera008->GetPosition();
    PhotoMap* map = PhotoMapOwner::GetInstance()->GetMap();
    if (!map) return;
    PhotoWorld* world = map->m_world70;
    if (!world) return;
    PhotoCharaManager* manager = PhotoCharaManager::GetInstance();
    const unsigned int count = manager->GetCount();
    const float nearClip = MaxRef(m_camera008->GetNearClip(), 0.01f);
    for (unsigned int i = 0; i < count; i++) {
        PhotoLobbyChara* chara = PhotoView(manager->Get(manager->GetId(i)));
        chara->m_flags3c4 &= ~1;
        const int size = chara->GetSizeKind();
        if (chara->IsState3() || (chara->m_flags3b4 & 0x20000)) {
            chara->m_flags3c4 |= 1;
        } else if ((size == 2 && m_smallDistance64c > 0.0f) || size == 3) {
            Eva::EmVector center;
            CameraMobBody* body = static_cast<CameraMobBody*>(chara->m_body5a8);
            if (body) {
                body->GetBonePosition(&center, 4);
            } else {
                center = chara->GetCenterPos();
            }
            const float distance = tanf(m_fovY048 * 0.5f) * Length(Sub(center, position)) * kViewScale;
            if (size == 2) {
                if (distance < m_smallDistance64c) chara->m_flags3c4 |= 1;
            } else if (size == 3) {
                if (distance < m_largeDistance650) chara->m_flags3c4 |= 1;
            }
        }
        chara->m_ride610->GetModel()->HideNear(&position, nearClip);
    }
    const float radius = MaxRef(m_camera008->GetNearClip(), 0.01f);
    Eva::EmVector zero;
    zero.v = _mm_setzero_ps();
    PhotoShape* shape = CreateShape(&zero, radius);
    Eva::EmMatrix matrix;
    SetTranslation(&matrix, position);
    PhotoHits hits;
    if (CollectHits(world, shape, &matrix, &position, 0xe, &hits)) {
        for (int i = 0; i < hits.m_size08; i++) {
            const unsigned int body = hits.m_data00[i].m_body48 & 0xffffff;
            if (body == 0xffffff) continue;
            void** owner = world->GetOwner(body, 200);
            if (!owner) continue;
            PhotoLobbyChara* chara = static_cast<PhotoLobbyChara*>(*owner);
            if (!chara->IsAlwaysShown()) chara->m_flags3c4 |= 1;
        }
    }
    for (int i = 0; i < m_largeCharas5e0.size(); i++) {
        if (!manager->IsValid(m_largeCharaIds5f8[i])) {
            m_largeCharaIds5f8[i] = 0xffffffff;
            continue;
        }
        Lobby::ILobbyChara* found = manager->Get(m_largeCharaIds5f8[i]);
        if (m_largeCharas5e0[i] != found) {
            m_largeCharaIds5f8[i] = 0xffffffff;
            continue;
        }
        PhotoLobbyChara* chara = PhotoView(found);
        Eva::EmVector center;
        CameraMobBody* body = static_cast<CameraMobBody*>(chara->m_body5a8);
        if (body) {
            body->GetBonePosition(&center, 4);
        } else {
            center = chara->GetCenterPos();
        }
        float distance = tanf(m_fovY048 * 0.5f) * Length(Sub(center, position)) * kViewScale;
        if (chara->IsHologram()) distance /= PhotoHologramManager::GetInstance()->GetScale();
        if (distance <= 2.0f && !chara->IsAlwaysShown()) chara->m_flags3c4 |= 1;
    }
    shape->RemoveReference();
}

// Reads the pad, the keys and the mouse into the move and the turn of this frame.
void CameraPhoto::UpdateInput(unsigned __int64 pad, int, const Eva::EmVector* move, const Eva::EmVector* turn) {
    const Eva::EmVector lastMove = m_move3a0;
    const Eva::EmVector lastTurn = m_vector030;
    if (m_locked654) {
        m_move3a0 = Eva::EmMathConst::vW;
        m_word030 = 0;
        return;
    }
    PhotoBattle* battle = reinterpret_cast<PhotoBattle*>(g_1415681c0);
    if (battle && (battle->GetWordD524() || (battle->m_stated548 && battle->m_stated548->m_state18c != 2))) {
        m_move3a0 = Eva::EmMathConst::vW;
        m_word030 = 0;
        return;
    }
    if (m_lobby610 == 1 && g_1415886c8 && g_1415886c8->IsOpen()) {
        m_move3a0 = Eva::EmMathConst::vW;
        m_word030 = 0;
        return;
    }
    int hasInput = 1;
    const float speed = g_1414c10b0;
    float moveSpeed = speed * 0.05f;
    if (pad) {
        move = &reinterpret_cast<PhotoPad*>(pad)->m_move100;
        turn = &reinterpret_cast<PhotoPad*>(pad)->m_turn110;
    } else if (!move || !turn) {
        hasInput = 0;
    }
    if (ao::System::GetInstance()->IsSystemUiActive()) {
        m_move3a0 = Eva::EmMathConst::vW;
        m_moveRate3b0 = Eva::EmMathConst::vW;
        m_turnRate3c0 = Eva::EmMathConst::vW;
        m_vector030 = Eva::EmMathConst::vW;
    } else if (hasInput) {
        const PhotoMouse mouse = reinterpret_cast<const PhotoMouse&>(Drv::Mouse::GetInput(0));
        const float lastFov = m_fovY048;
        if (!m_switcher430.IsEnabled()) {
            if (sub_1402eef20(BUTTON_ZOOM_OUT) || sub_1402ed9c0(KEY_DOWN)) {
                m_fovY048 += 0.01f;
            } else if (sub_1402eef20(BUTTON_ZOOM_IN) || sub_1402ed9c0(KEY_UP)) {
                m_fovY048 -= 0.01f;
            }
            m_fovY048 = m_fovY048 < m_minFov644 ? m_minFov644 : (m_fovY048 < m_maxFov648 ? m_fovY048 : m_maxFov648);
            const float rate =
                (m_fovY048 - m_minFov644) / (m_maxFov648 - m_minFov644) * (1.0f - g_1414c10a8) + g_1414c10a8;
            moveSpeed *= rate;
            const float turnSpeed = rate * speed;
            const float x = moveSpeed * move->x;
            const float y = moveSpeed * move->y;
            UpdateRate(x, lastMove.x, &m_moveRate3b0.x, m_moved5c0, 1.0f);
            UpdateRate(y, lastMove.y, &m_moveRate3b0.y, m_moved5c0, 1.0f);
            m_move3a0.x = x * m_moveRate3b0.x;
            m_move3a0.y = y * m_moveRate3b0.y;
            m_move3a0.z = 0.0f;
            float turnX;
            float turnY;
            if (mouse.m_buttons10 & 4) {
                turnX = static_cast<float>(mouse.m_moveX08);
                turnY = static_cast<float>(-mouse.m_moveY0c);
            } else {
                turnX = turn->x;
                turnY = turn->y;
            }
            const float yawInput = turnSpeed * turnX;
            const float pitchInput = -(turnSpeed * turnY);
            const float yaw = IsInputFlippedX() ? -yawInput : yawInput;
            const float pitch = IsInputFlippedY() ? -pitchInput : pitchInput;
            UpdateRate(pitch, lastTurn.x, &m_turnRate3c0.x, m_moved5c0, 1.0f);
            UpdateRate(yaw, lastTurn.y, &m_turnRate3c0.y, m_moved5c0, 1.0f);
            m_vector030.y = yaw * m_turnRate3c0.y;
            m_vector030.x = pitch * m_turnRate3c0.x;
            if (m_rollWaitTime448 < 0.0f) {
                if ((sub_1402eef20(BUTTON_ROLL_LEFT) && sub_1402eef20(BUTTON_ROLL_RIGHT)) ||
                    (sub_1402ed9c0(KEY_LEFT) && sub_1402ed9c0(KEY_RIGHT))) {
                    m_rollHoldTime444 += Common::GetFrameDelta();
                } else {
                    if (sub_1402eef20(BUTTON_ROLL_RIGHT) || sub_1402ed9c0(KEY_RIGHT)) {
                        m_vector030.z += 1.0f;
                    } else if (sub_1402eef20(BUTTON_ROLL_LEFT) || sub_1402ed9c0(KEY_LEFT)) {
                        m_vector030.z -= 1.0f;
                    }
                    m_rollHoldTime444 = 0.0f;
                }
            }
            if (sub_1402eef20(BUTTON_FORWARD)) {
                const float z = 0.08f;
                UpdateRate(z, lastMove.z, &m_moveRate3b0.z, m_moved5c0, 1.0f);
                m_move3a0.z = m_moveRate3b0.z * z;
            } else if (sub_1402eef20(BUTTON_BACK)) {
                const float z = -0.08f;
                UpdateRate(z, lastMove.z, &m_moveRate3b0.z, m_moved5c0, 1.0f);
                m_move3a0.z = m_moveRate3b0.z * z;
            } else {
                m_move3a0.z = mouse.m_wheel1c * 0.005f;
            }
        } else {
            m_move3a0 = Eva::EmMathConst::vW;
            m_moveRate3b0 = Eva::EmMathConst::vW;
            m_turnRate3c0 = Eva::EmMathConst::vW;
        }
        if (m_rollHoldTime444 > 1.0f) {
            m_vector030.z = 0.0f;
            m_rollHoldTime444 = 0.0f;
            m_rollWaitTime448 = 0.5f;
        }
        if (!m_moved5c0 &&
            (Length(m_move3a0) != 0.0f || Length(m_vector030) != 0.0f || lastFov != m_fovY048)) {
            m_moved5c0 = 1;
        }
    }
    m_vector030.z = Clamp(m_vector030.z, -90.0f, 90.0f);
    m_fovY048 = Clamp(m_fovY048, m_minFov644, m_maxFov648);
    m_rollWaitTime448 -= Common::GetFrameDelta();
}
}}}
