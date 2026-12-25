#include "Game/Battle/MobTarget.h"
#include "Game/Battle/Mob.h"
#include "Game/Common/Scene.h"
#include "Afx/IFramework.h"
#include "Eva/EmCamera.h"
#include "Eva/EmDrawContext.h"
#include "Eva/EmDrawUtil.h"
#include "Eva/EmModel.h"
#include "Game/Common/FrameTiming.h"
#include "Game/Common/GameRenderPass.h"
#include <cmath>
#include <cstring>

// Views of the objects this unit reads; only what it uses is named.
struct MobTargetButton {
    virtual void vf00(); virtual void vf01(); virtual void vf02();
    virtual void vf03(); virtual void vf04(); virtual void vf05();
    virtual int IsPressed();  // slot 6
};
struct MobTargetPad {
    unsigned char m_pad000[0x38];
    MobTargetButton* m_button38;
    unsigned char m_pad040[0x08];
    MobTargetButton* m_button48;  // changes the target
    MobTargetButton* m_button50;  // locks on
    unsigned char m_pad058[0xb8];
    XG::Eva::EmVector m_stick110;
};
struct MobTargetPlayer {
    unsigned char m_pad000[0xd48];
    MobTargetPad* m_padd48;
};
struct MobTargetGate {
    unsigned char m_pad00[0x08];
    int m_goal08;
};
struct MobTargetGates {
    void* Find(int stage, const char* name);      // StageGtFindGateByName, 0x14014afc0
    int GetExtra(int stage, const char* name);    // StageGtGetExtraByName, 0x14014b0d0; 2 while it can be used
    MobTargetGate* sub_14014b030(int stage, const XG::Game::Battle::MobLockOnTarget* marker);
};
struct MobTargetStage {
    int sub_140269b00(const XG::Game::Battle::MobLockOnTarget* marker);
    unsigned char m_pad000[0x928];
    int m_stage928;
    int m_goal92c;  // -1 for none
    unsigned char m_pad930[0x170];
    std::vector<int> m_markersaa0;
};
struct MobTargetPlayers {
    int GetLocal();  // nt_training_qol_140092050
};
struct MobTargetSubB160 {
    int sub_1401c75c0(int index);
};
struct MobTargetBattle {
    int sub_140156480(int index1, int index2);  // of the same side
    int sub_140156210(int index1, int index2);  // can be aimed at
    int sub_140155f80();                        // the screen is split
    int IsGbbMode();                            // xv2p_ProtectIsGbbMode
    template <class T>
    T* At(int offset) { return reinterpret_cast<T*>(reinterpret_cast<unsigned char*>(this) + offset); }
    XG::Game::Battle::Mob* GetMob(int index) {
        return static_cast<unsigned int>(index) < 14 ? At<XG::Game::Battle::Mob*>(0x3a58)[index] : nullptr;
    }
    XG::Game::Battle::MobPointSource* GetPoint(int index) {
        return static_cast<unsigned int>(index) < 8 ? At<XG::Game::Battle::MobPointSource*>(0xd140)[index] : nullptr;
    }
    MobTargetPlayer* GetPlayer(int index) { return At<MobTargetPlayer*>(0x3b40)[index]; }
    MobTargetGates* GetGates() { return At<MobTargetGates>(0x6f38); }
    MobTargetPlayers* GetPlayers() { return At<MobTargetPlayers>(0x7c); }
    MobTargetStage* GetStage() { return *At<MobTargetStage*>(0x4a68); }
    MobTargetSubB160* GetSubB160() { return reinterpret_cast<MobTargetSubB160*>(*At<unsigned char*>(0x4a58) + 0x1b160); }
    int GetMode90() { return *At<int>(0x90); }
};
// Quest-side record of a fighter.
struct MobTargetQuestChara {
    int GetId() {  // slot 85
        typedef int (*Function)(void*);
        return (*reinterpret_cast<Function**>(this))[85](this);
    }
    int HasFlag80() const { return (*reinterpret_cast<const unsigned int*>(reinterpret_cast<const unsigned char*>(this) + 0x304) & 0x80) != 0; }
};
struct MobTargetRoom {
    int sub_1408063d0(int id);
};
struct MobTargetAreaChange {
    int sub_1407ca470();  // Quest::AreaChange::IsChanging
};
struct MobTargetQuest {
    XG::Game::Battle::Mob* sub_140813f80(int id);
    int sub_14080f310(int index);  // the fighter can be revived
    unsigned char m_pad000[0x908];
    MobTargetAreaChange* m_area908;
    unsigned char m_pad910[0x20];
    MobTargetRoom* m_room930;
};
struct MobTargetCameras {
    XG::Eva::EmCamera* sub_1400b9180();  // the main camera
    int sub_1400b9260(int arg);          // its mode
    XG::Game::Battle::Mob* sub_1400b9210();
};
struct MobTargetRates {
    unsigned char m_pad00[0xd8];
    float m_ranged8;
};
struct MobTargetRateHolder {
    const MobTargetRates* sub_1402f5220();
};
struct MobTargetWorld {
    XG::Game::Battle::MobLockOnTarget* sub_140345d00(int index);
    unsigned char m_pad000[0x270];
    std::vector<void*> m_markers270;
};
struct MobTargetModel {
    XG::Eva::EmVector sub_1407c03e0();  // GetPosition
};
struct MobTargetEffect {
    int m_id00;
    XG::Game::Vfx::IVfxOwner* m_owner08;
    int m_bone10;
    XG::Eva::EmVector m_pos20;
    unsigned __int64 m_value30;
    unsigned int m_screen38;  // of the split screen
    int m_value3c;
};
// Eva::EMG_BOUNDING.
struct MobTargetBounds {
    XG::Eva::EmVector m_ball00;     // w is its radius
    XG::Eva::EmVector m_square10;   // w is the radius squared
    XG::Eva::EmVector m_size20;     // w is the diameter
};
struct MobTargetEffects {
    void sub_14079c570(const MobTargetEffect* param);
};
extern MobTargetBattle* dat_1415681c0;
extern MobTargetQuest* dat_1415681b8;
extern MobTargetCameras* dat_14157f168;
extern MobTargetStage* dat_1415827e8;
extern std::vector<MobTargetWorld*> dat_141587a58;
extern MobTargetRateHolder* dat_141568320;
extern MobTargetEffects* dat_14157f980;
extern const float dat_141487ca4;  // widest angle between the stick and a target

namespace XG {
namespace Game {
namespace Quest {
int IsBossQuest();  // 0x140816f80
}  // namespace Quest
}  // namespace Game
}  // namespace XG
int xv2p_ProtectIsGbbMode();
MobTargetQuestChara* sub_1408147f0(XG::Game::Battle::Mob* mob);
int sub_140279860(XG::Game::Battle::Mob* mob);  // is DM2, the giant
int sub_140818df0(int feature);
int sub_140818900(XG::Game::Battle::Mob* mob, int arg);
int sub_1401207c0(XG::Game::Battle::Mob* mob);
int sub_140120bd0(XG::Game::Battle::Mob* mob);
int sub_1401205d0(XG::Game::Battle::Mob* mob);
int sub_140120520(XG::Game::Battle::Mob* mob);
const void* sub_140335980(const XG::Game::Battle::MobLockOnTarget* marker);
float sub_140335950(const XG::Game::Battle::MobLockOnTarget* marker);
XG::Eva::EmVector sub_1400ba130(const XG::Eva::EmVector& pos, XG::Eva::EmCamera* camera);  // place on the screen
int sub_1401441f0(const XG::Eva::EmVector* from, const XG::Eva::EmVector* to, int layers, XG::Eva::EmVector* pos,
                  XG::Eva::EmVector* normal, void* hit);  // the stage is in the way
extern "C" void MobMatrixLookAt(XG::Eva::EmMatrix* out, const XG::Eva::EmVector* eye, const XG::Eva::EmVector* at, const XG::Eva::EmVector* up);

namespace XG {
namespace Game {
namespace Battle {

namespace {

enum { kStateDown = 0x30, kStateDown2 = 0x51 };

inline float LengthSquared(const Eva::EmVector& v) {
    return v.y * v.y + v.x * v.x + v.z * v.z;
}
inline float Length(const Eva::EmVector& v) { return std::sqrt(LengthSquared(v)); }
inline void Normalize(Eva::EmVector* v) {
    float length = Length(*v);
    if (length != 0.0f) {
        v->v = _mm_mul_ps(_mm_set1_ps(1.0f / length), v->v);
    }
}
}  // namespace

inline const Eva::EmVector& MobTarget::Center(const Mob* mob) { return mob->m_snapshot400.m_center30; }
inline MobTargetPad* MobTarget::PadOf(Mob* mob) { return static_cast<MobTargetPad*>(mob->GetPad()); }
inline bool MobTarget::IsDowned(const Mob* mob) {
    return mob->m_sub11d0.m_state3f0 == kStateDown || mob->m_sub11d0.m_state3f0 == kStateDown2;
}
inline float MobTarget::StickLengthSquared(Mob* owner) {
    Eva::EmVector stick = PadOf(owner)->m_stick110;
    return LengthSquared(stick);
}
// The player of a fighter that is out watches through another pad.
__forceinline int MobTarget::IsLockOnPressed(Mob* owner) {
    int pressed = owner->m_state4e8->vf26();
    if (owner->vf62()) {
        MobTargetPlayer* player = dat_1415681c0 != nullptr ? dat_1415681c0->GetPlayer(owner->m_index44) : nullptr;
        if (player != nullptr) {
            pressed = player->m_padd48->m_button50->IsPressed();
        }
    }
    return pressed;
}

// ---- The parts of a fighter.

void MobPartRing::Resize(int capacity) {
    int* data = new (nullptr, -1, nullptr) int[capacity];
    int old = m_capacity08;
    m_capacity08 = capacity;
    m_count0c = m_count0c < static_cast<unsigned int>(capacity) ? m_count0c : capacity;
    unsigned int next = m_last10 + 1;
    int first = m_powerOfTwo18 != 0 ? next & (old - 1) : next % static_cast<unsigned int>(old);
    int end = m_next14;
    if (end <= first) {
        int tail = old - first;
        tail = tail < capacity ? tail : capacity;
        int head = capacity - tail;
        head = end < head ? end : head;
        if (tail > 0) {
            std::memcpy(data, m_data00 + first, static_cast<__int64>(tail) * 4);
        }
        if (head > 0) {
            std::memcpy(data + tail, m_data00, static_cast<__int64>(head) * 4);
        }
    } else {
        int count = end - first;
        count = count < capacity ? count : capacity;
        std::memcpy(data, m_data00 + first, static_cast<__int64>(count) * 4);
    }
    HeapFree(m_data00);
    m_data00 = data;
    m_powerOfTwo18 = (m_capacity08 & (m_capacity08 - 1)) == 0 || m_capacity08 == 0 ? 1 : 0;
    m_last10 = m_capacity08 - 1;
    m_next14 = m_powerOfTwo18 != 0 ? m_count0c & (m_capacity08 - 1) : m_count0c % m_capacity08;
}

inline void MobPartQueue::Push(int part) {
    XG::MonitorLock lock(m_lock20);
    if (m_ring00.m_count0c == m_ring00.m_capacity08) {
        m_ring00.Resize(m_ring00.m_capacity08 * 2);
    }
    m_ring00.m_data00[m_ring00.m_next14] = part;
    m_ring00.m_next14 = Wrap(m_ring00.m_next14 + 1);
    ++m_ring00.m_count0c;
}

inline int MobPartQueue::Get(int index) const { return m_ring00.m_data00[Wrap(static_cast<int>(m_ring00.m_last10) + 1 + index)]; }

// ---- Where the target is.

MobTarget::~MobTarget() {}

__forceinline int MobTarget::PartOf(const Mob* mob, int index) {
    if (index >= 0 && mob != nullptr && static_cast<int>(mob->m_sub1fd0.m_parts008.m_ring00.m_count0c) > 0) {
        return mob->m_sub1fd0.m_parts008.Get(index);
    }
    return -1;
}

__forceinline Eva::EmVector MobTarget::GetOwnMarkerPosInline() const {
    Eva::EmVector pos = Eva::EmMathConst::vW;
    if (m_owner000->m_sub1fd0.GetMarker() != nullptr) {
        pos = m_owner000->m_sub1fd0.GetMarkerPosInline();
    }
    return pos;
}

__forceinline Eva::EmVector MobTarget::GetOwnObjectPosInline() const {
    Eva::EmVector pos = Eva::EmMathConst::vW;
    if (m_owner000->m_sub1fd0.GetQuestObjectInline() != nullptr) {
        pos = m_owner000->m_sub1fd0.GetObjectPos();
    }
    return pos;
}

__forceinline Eva::EmVector MobTarget::GetOwnPointPosInline() const {
    Eva::EmVector pos = Eva::EmMathConst::vW;
    if (m_owner000->m_sub1fd0.m_point060 != nullptr) {
        pos = *m_owner000->m_sub1fd0.m_point060->vf11();
        pos.w = 1.0f;
    }
    return pos;
}

Eva::EmVector MobTarget::GetMarkerDir() {
    Eva::EmVector dir = Eva::EmMathConst::vW;
    dir = GetOwnMarkerPosInline() - m_owner000->GetCenterPos();
    Normalize(&dir);
    return dir;
}

Eva::EmVector MobTarget::GetOwnMarkerPos() { return GetOwnMarkerPosInline(); }

Eva::EmVector MobTarget::GetBodyPos() {
    if (HasFighter()) {
        Mob* target = m_target050;
        int parts = static_cast<int>(target->m_sub1fd0.m_parts008.m_ring00.m_count0c) > 1 ? 1 : 0;
        int bone = PartOf(target, m_part058);
        if (sub_140279860(target) != 0) {
            bone = target->m_body4d8->GetRootNode(6);
            parts = 1;
        }
        if (bone < 0) {
            parts = 0;
        }
        if (parts != 0) {
            Eva::EmVector pos;
            target->m_body4d8->vf67(&pos, bone);
            return pos;
        }
        if (target->m_body4d8 != nullptr) {
            Eva::EmVector pos;
            target->m_body4d8->vf67(&pos, 4);
            return pos;
        }
        return target->GetCenterPos();
    }
    return Eva::EmMathConst::vW;
}

Eva::EmVector MobTarget::GetFootPos() {
    if (HasFighter()) {
        Mob* target = m_target050;
        int parts = static_cast<int>(target->m_sub1fd0.m_parts008.m_ring00.m_count0c) > 1 ? 1 : 0;
        int bone = PartOf(target, m_part058);
        if (sub_140279860(target) != 0) {
            bone = target->m_body4d8->GetRootNode(6);
            parts = 1;
        }
        if (bone < 0) {
            parts = 0;
        }
        if (parts != 0) {
            Eva::EmVector pos;
            target->m_body4d8->vf67(&pos, bone);
            return pos;
        }
        float height = m_owner000->m_body4d8->vf98();
        float other = target->m_body4d8->vf98();
        Eva::EmVector pos = Eva::EmMathConst::vW;
        if (height == other) {
            pos = target->GetCenterPos();
        } else {
            target->m_body4d8->vf66(&pos, 0);
            float up = 0.0f;
            if (height >= 0.0f) {
                up = height < 0.9f ? height : 0.9f;
            }
            pos.y += up;
        }
        return pos;
    }
    return Eva::EmMathConst::vW;
}

Eva::EmVector MobTarget::GetObjectDir() {
    Eva::EmVector dir = Eva::EmMathConst::vW;
    dir = GetOwnObjectPosInline() - m_owner000->GetCenterPos();
    Normalize(&dir);
    return dir;
}

Eva::EmVector MobTarget::GetPointDir() {
    Eva::EmVector dir = Eva::EmMathConst::vW;
    dir = GetOwnPointPosInline() - m_owner000->GetCenterPos();
    Normalize(&dir);
    return dir;
}

// Without limit for a fighter that its quest record says so.
float MobTarget::GetRange() { return GetRangeInline(); }

__forceinline float MobTarget::GetRangeInline() const {
    MobTargetBattle* battle = dat_1415681c0;
    if (battle != nullptr && dat_1415681b8 != nullptr && battle->IsGbbMode() &&
        static_cast<unsigned int>(battle->GetMode90() - 12) <= 1) {
        MobTargetQuestChara* chara = sub_1408147f0(m_owner000);
        if (chara != nullptr && chara->HasFlag80()) {
            return 9999.0f;
        }
    }
    return m_range1e0;
}

Eva::EmVector MobTarget::GetPos() {
    Eva::EmVector out;
    const MobLockOnTarget* marker = GetMarker();
    if (marker != nullptr) {
        out = marker->m_posd0;
        return out;
    }
    if (GetQuestObjectInline() != nullptr) {
        Eva::EmVector pos = GetObjectPos();
        out = pos;
        return out;
    }
    if (m_point060 != nullptr) {
        Eva::EmVector pos = *m_point060->vf11();
        pos.w = 1.0f;
        out = pos;
        return out;
    }
    if (HasFighter()) {
        Eva::EmVector pos = m_target050->GetCenterPos();
        if (m_part058 < 0) {
            if ((GetTarget()->m_flags68 & 1) != 0) {
                GetTarget()->m_body4d8->vf66(&pos, 0);
                pos.y += 1.0f;
                out = pos;
                return out;
            }
            GetTarget()->m_body4d8->vf66(&pos, 1);
            out = pos;
            return out;
        }
        MobBody* body = GetTarget()->m_body4d8;
        int bone = GetPart();
        body->vf66(&pos, 1);
        if (bone >= 0) {
            body->vf67(&pos, bone);
        }
        out = pos;
        return out;
    }
    out = Eva::EmMathConst::vW;
    return out;
}

int MobTarget::GetKind() {
    int kind = m_target_mode164;
    if (static_cast<unsigned int>(kind) <= 1) {
        return kind;
    }
    if (GetMarker() != nullptr) {
        return MobTargetEntry::kMarker;
    }
    if (GetQuestObject() != nullptr) {
        return MobTargetEntry::kObject;
    }
    return m_point060 != nullptr ? MobTargetEntry::kPoint : -1;
}

int MobTarget::GetPartOf(const Mob* mob, int index) const { return PartOf(mob, index); }

int MobTarget::GetPart() const {
    if (m_part058 >= 0 && HasFighter()) {
        return PartOf(m_target050, m_part058);
    }
    return -1;
}

MobLockOnTarget* MobTarget::GetMarker() const { return GetMarkerInline(); }

__forceinline MobLockOnTarget* MobTarget::GetMarkerInline() const {
    if (dat_1415827e8 != nullptr && static_cast<int>(dat_141587a58.size()) > 0) {
        MobTargetWorld* world = dat_141587a58[0];
        if (world != nullptr && m_value0d8 >= 0 && m_value0d8 < static_cast<int>(world->m_markers270.size())) {
            MobLockOnTarget* marker = world->sub_140345d00(m_value0d8);
            if (marker != nullptr) {
                return marker;
            }
        }
    }
    return nullptr;
}

Eva::EmVector MobTarget::GetMarkerPos() { return GetMarkerPosInline(); }

__forceinline Eva::EmVector MobTarget::GetMarkerPosInline() const {
    Eva::EmVector pos = Eva::EmMathConst::vW;
    const MobLockOnTarget* marker = GetMarker();
    if (marker != nullptr) {
        pos = marker->m_posd0;
        pos.w = 1.0f;
    }
    return pos;
}

MobTargetObject* MobTarget::GetQuestObject() { return GetQuestObjectInline(); }

__forceinline MobTargetObject* MobTarget::GetQuestObjectInline() {
    if (static_cast<unsigned int>(m_objectIndex0dc) >= m_objects0f8.size()) {
        return nullptr;
    }
    return m_objects0f8.at(m_objectIndex0dc);
}

Eva::EmVector MobTarget::GetObjectPos() { return GetObjectPosInline(); }

__forceinline Eva::EmVector MobTarget::GetObjectPosInline() {
    Eva::EmVector pos = Eva::EmMathConst::vW;
    MobTargetObject* object = GetQuestObjectInline();
    if (object != nullptr) {
        if (object->sub_14021c260() == 1) {
            if (object->m_modelc8 != nullptr) {
                pos = object->m_modelc8->sub_1407c03e0();
            } else {
                pos = Eva::EmMathConst::vW;
            }
        } else {
            pos = *object->sub_1403d0e40();
        }
        pos.w = 1.0f;
    }
    return pos;
}

MobPointSource* MobTarget::GetPoint() { return m_point060; }

int MobTarget::GetPointIndex() { return m_pointIndex068; }

Eva::EmVector MobTarget::GetPointPos() {
    Eva::EmVector pos = Eva::EmMathConst::vW;
    if (m_point060 != nullptr) {
        pos = *m_point060->vf11();
        pos.w = 1.0f;
    }
    return pos;
}

// Aims at a gate that is near and in front, and notes where it leads.
int MobTarget::IsGateInView() {
    const MobLockOnTarget* marker = GetMarker();
    if (marker == nullptr) {
        return 0;
    }
    int form = m_owner000->GetFormKind();
    if (((form - 11) & ~3) == 0 && form != 13) {
        return 0;
    }
    if (LengthSquared(marker->m_posd0 - Center(m_owner000)) > 225.0f) {
        return 0;
    }
    MobTargetStage* stage = dat_1415681c0->GetStage();
    if (stage == nullptr) {
        return 0;
    }
    MobTargetGate* gate = dat_1415681c0->GetGates()->sub_14014b030(stage->m_stage928, marker);
    if (gate == nullptr) {
        return 0;
    }
    stage->m_goal92c = gate->m_goal08;
    if (stage->m_goal92c == -1) {
        return 0;
    }
    Mob* mob = m_owner000;
    if (mob == nullptr || sub_140335980(marker) == nullptr) {
        return 0;
    }
    const Eva::EmVector* eye = &Center(mob);
    Eva::EmVector at = mob->GetDir() + *eye;
    Eva::EmMatrix view;
    MobMatrixLookAt(&view, eye, &at, &Eva::EmMathConst::vUp);
    MobTargetBounds bounds;
    std::memset(&bounds, 0, sizeof(bounds));
    bounds.m_ball00.w = sub_140335950(marker);
    bounds.m_square10.w = std::pow(sub_140335950(marker), 2.0f);
    bounds.m_size20.w = bounds.m_ball00.w * 2.0f;
    bounds.m_ball00 = marker->m_posd0;  // the game loses the radius here
    Eva::EmVector out;
    if (Eva::emCalcViewFrustumCulling(&out, &Eva::EmMathConst::mIdentity, &view,
                                      reinterpret_cast<const Eva::EmFrustum*>(reinterpret_cast<const unsigned char*>(mob) + 0x23c),
                                      reinterpret_cast<const Eva::EMG_BOUNDING*>(&bounds)) == 0) {
        return 0;
    }
    return 1;
}

void MobTarget::Focus(int kind, int index, float time) {
    XG::MonitorLock lock(m_lock200);
    for (std::vector<Request>::iterator it = m_requests1e8.begin(); it != m_requests1e8.end(); ++it) {
        if (it->m_kind00 == kind && it->m_index04 == index) {
            return;
        }
    }
    Request request = {kind, index, time};
    m_requests1e8.push_back(request);
}

// ---- Resets.

__forceinline void MobTarget::ClearMarkersInline() {
    m_value0d4 = -1;
    m_value0d8 = -1;
    m_objectIndex0dc = -1;
    m_reviving1d0 = 0;
    m_markers0e0.clear();
    m_objects0f8.clear();
    m_target_mode164 = -1;
}

void MobTarget::Reset() {
    m_target050 = nullptr;
    m_part058 = -1;
    m_point060 = nullptr;
    m_pointIndex068 = -1;
    m_stickFree16c = 0;
    m_mob070 = nullptr;
    Pos080() = Eva::EmMathConst::vW;
    m_seen090 = 0;
    m_value094 = 0;
    m_value098 = 0;
    std::memset(m_unseenFrames09c, 0, sizeof(m_unseenFrames09c));
    ClearMarkersInline();
    m_list1b0.Reset();
    m_reviving1d0 = 0;
    m_input1d4 = 0;
    m_target_mode164 = -1;
    m_value170 = 0;
    m_value174 = 0;
    m_pressed168 = 0;
    m_forAction1d8 = 0;
    m_stick1dc = 0;
    m_button228 = 0;
    m_near110.clear();
    m_frames128 = 0;
    {
        XG::MonitorLock lock(m_lock200);
        m_requests1e8.clear();
    }
    m_range1e0 = 50.0f;
    if (dat_141568320 != nullptr) {
        m_range1e0 = dat_141568320->sub_1402f5220()->m_ranged8;
    }
    std::memset(m_values12c, 0, sizeof(m_values12c));
}

void MobTarget::Forget(Mob* mob) {
    if (mob != nullptr) {
        if (m_target050 == mob) {
            m_target050 = nullptr;
        }
        if (m_mob070 == mob) {
            m_mob070 = nullptr;
        }
        m_seen090 &= ~(1 << mob->m_index44);
        m_unseenFrames09c[static_cast<unsigned int>(mob->m_index44)] = 0;
    }
}

void MobTarget::ClearMarkers() { ClearMarkersInline(); }

void MobTarget::SetParts(const int* parts, int count) {
    m_parts008.m_ring00.m_count0c = 0;
    m_parts008.m_ring00.m_last10 = m_parts008.m_ring00.m_capacity08 - 1;
    m_parts008.m_ring00.m_next14 = 0;
    if (parts != nullptr) {
        for (int i = 0; i < count; ++i) {
            m_parts008.Push(parts[i]);
        }
    }
}

void MobTarget::Clear() { return ClearInline(); }

__forceinline void MobTarget::ClearInline() {
    m_reviving1d0 = 0;
    m_target050 = nullptr;
    m_part058 = -1;
    m_point060 = nullptr;
    m_pointIndex068 = -1;
    m_value0d8 = -1;
    m_objectIndex0dc = -1;
}

// ---- The search.

int MobTarget::IsSame(const MobTargetEntry* a, const MobTargetEntry* b) const { return IsSameInline(a, b); }

__forceinline int MobTarget::IsSameInline(const MobTargetEntry* a, const MobTargetEntry* b) const {
    if (b != nullptr && a != nullptr && a->m_kind00 == b->m_kind00) {
        switch (m_target_mode164) {
        case MobTargetEntry::kEnemy:
            if (a->m_part0c != b->m_part0c) {
                break;
            }
        case MobTargetEntry::kAlly:
            if (a->m_mob10 == b->m_mob10) {
                return 1;
            }
            break;
        case MobTargetEntry::kMarker:
            if (a->m_marker18 == b->m_marker18) {
                return 1;
            }
            break;
        case MobTargetEntry::kObject:
            if (a->m_object20 == b->m_object20) {
                return 1;
            }
            break;
        case MobTargetEntry::kPoint:
            if (a->m_point28 == b->m_point28) {
                return 1;
            }
            break;
        }
    }
    return 0;
}

// Each frame, for the fighters that this machine moves.
void MobTarget::Update() {
    if (m_owner000->IsLocalPlayer() || m_owner000->IsRemote()) {
        MobTargetEntry previous = m_current178;
        Search();
        ApplyRequests();
        if (IsSameInline(&previous, &m_current178)) {
            m_value094 = 2;
            m_value098 = 0;
        } else {
            ++m_value098;
        }
    }
}

// Whether the target can not be kept. An ally that is down gets another try.
int MobTarget::CheckLost() {
    MobTargetBattle* battle = dat_1415681c0;
    int lost = 0;
    if (battle == nullptr) {
        return 0;
    }
    if (m_owner000->vf62()) {
        MobTargetPlayer* player = battle->GetPlayer(m_owner000->m_index44);
        if (player != nullptr && player->m_padd48->m_button38->IsPressed() && player->m_padd48->m_button50->IsPressed()) {
            lost = 1;
        }
        if (m_target_mode164 == 1 && (m_target050 == nullptr || m_target050->vf62())) {
            lost = 1;
        }
        if (battle->GetPlayers()->GetLocal() == m_owner000->m_index44) {
            Mob* watched = dat_14157f168->sub_1400b9210();
            if (watched != nullptr && watched->m_index44 != m_owner000->m_index44) {
                lost = 1;
            }
        }
    }
    if (HasFighter() && (m_owner000->m_sub1fd0.m_seen090 & (1 << m_target050->m_index44)) == 0 &&
        (m_owner000->GetControlKind() & ~2) == 0) {
        lost = 1;
    }
    if (GetTarget() != nullptr && (GetTarget()->m_sub11d0.m_state3f0 == 0x43 || GetTarget()->m_sub11d0.m_state3f0 == 0x44)) {
        lost = 1;
    }
    if (GetTarget() != nullptr && (GetTarget()->m_flags58 & 0x100000) != 0) {
        lost = 1;
    }
    if (GetTarget() != nullptr && !m_owner000->vf62()) {
        if (m_target_mode164 == 0) {
            MobTargetSubB160* fallen = battle->GetSubB160();
            switch (m_reviving1d0) {
            case 0:
                if (m_target050->vf62()) {
                    m_reviving1d0 = 1;
                }
                break;
            case 1:
                if (fallen->sub_1401c75c0(m_target050->m_index44)) {
                    m_reviving1d0 = 2;
                }
                break;
            case 2: {
                m_reviving1d0 = 0;
                int kind = m_owner000->GetControlKind();
                if (kind != 1 && kind != 3) {
                    Collect();
                    if (!Select(-1, 1, 0)) {
                        lost = 1;
                    }
                }
                break;
            }
            }
        } else if (m_target_mode164 == 1) {
            if (!IsDowned(m_target050) && !m_target050->vf62()) {
                lost = 1;
            }
        }
    }
    if (m_point060 != nullptr) {
        int found = 0;
        for (int i = 0; i < 8; ++i) {
            MobPointSource* point = battle->GetPoint(i);
            if (point == m_point060 && point->vf14()) {
                found = 1;
            }
        }
        if (!found) {
            lost = 1;
        }
    }
    MobTargetStage* stage = dat_1415827e8;
    const MobLockOnTarget* marker = GetMarkerInline();
    if (marker != nullptr) {
        if (marker->m_enabled20 == 0) {
            lost = 1;
        }
        if ((marker->m_flags52 & 1) != 0) {
            lost = 1;
        }
        if (stage->sub_140269b00(marker)) {
            lost = 1;
        }
    }
    if (!lost) {
        return 0;
    }
    if ((m_owner000->GetControlKind() & ~2) == 0) {
        battle = dat_1415681c0;
        if (battle != nullptr && dat_1415681b8 != nullptr && battle->IsGbbMode() &&
            static_cast<unsigned int>(battle->GetMode90() - 12) <= 1) {
            MobTargetQuestChara* chara = sub_1408147f0(m_owner000);
            if (chara != nullptr && chara->HasFlag80() && HasFighter() &&
                (m_owner000->m_sub1fd0.m_seen090 & (1 << m_target050->m_index44)) != 0 && m_target_mode164 == 0 && m_target050->vf62()) {
                ClearInline();
                m_current178.Clear();
                m_target_mode164 = -1;
                Collect();
                Select(-1, -1, 0);
                if (HasFighter()) {
                    m_value170 = 1;
                    m_value174 = 1;
                    return 0;
                }
            }
        }
    }
    ClearInline();
    m_current178.Clear();
    m_target_mode164 = -1;
    m_value170 = 0;
    battle = dat_1415681c0;
    if (battle != nullptr && dat_1415681b8 != nullptr && battle->IsGbbMode()) {
        MobStatusHook* hook = m_owner000->m_bad_status.m_hook1f0;
        if (hook != nullptr) {
            int& value = *reinterpret_cast<int*>(reinterpret_cast<unsigned char*>(hook) + 0x128);
            if (value != 0) {
                value = 0;
            }
        }
    }
    return lost;
}

// The lock-on button switches it on and off; the stick changes the target while it is on.
void MobTarget::UpdateButton() {
    m_pressed168 = 0;
    int pressed = IsLockOnPressed(m_owner000);
    m_stick1dc = 0;
    m_button228 = 0;
    if (HasAny()) {
        float stick = StickLengthSquared(m_owner000);
        if (stick >= 0.0025f || PadOf(m_owner000)->m_button48->IsPressed()) {
            m_stick1dc = 1;
        } else {
            m_stick1dc = stick >= 0.0025f ? 1 : 0;
            m_button228 = PadOf(m_owner000)->m_button48->IsPressed();
            if (m_stick1dc == 0 && m_button228 == 0) {
                m_stickFree16c = 1;
            }
        }
    }
    if (pressed != 0) {
        int locked = m_value170;
        m_pressed168 = 1;
        m_value170 = locked ^ 1;
        if (locked == 1) {
            ClearInline();
            m_target_mode164 = -1;
        } else {
            m_value174 = 1;
        }
    }
}

MobTargetEntry* MobTarget::UpdateCurrent() {
    int id = m_current178.m_index08;
    m_current178.Clear();
    switch (m_target_mode164) {
    case MobTargetEntry::kEnemy:
        m_current178.SetMob(m_target050, 0, 1, m_part058);
        return &m_current178;
    case MobTargetEntry::kAlly:
        m_current178.SetMob(m_target050, 0, 0, m_part058);
        return &m_current178;
    case MobTargetEntry::kMarker:
        m_current178.SetMarker(GetMarker(), id, -1);
        return &m_current178;
    case MobTargetEntry::kObject:
        m_current178.SetObject(GetQuestObject(), id, -1);
        return &m_current178;
    case MobTargetEntry::kPoint:
        m_current178.SetPoint(m_point060, m_pointIndex068, id, -1);
        return &m_current178;
    }
    return nullptr;
}

MobTargetEntry* MobTarget::GetNearer(MobTargetEntry* a, MobTargetEntry* b) {
    float distanceA = LengthSquared(Center(m_owner000) - a->GetPos());
    float distanceB = LengthSquared(Center(m_owner000) - b->GetPos());
    return distanceB >= distanceA ? a : b;
}

// On the screen, and on the far side of the owner as the camera sees it.
int MobTarget::IsOnScreen(MobTargetEntry* entry) {
    Eva::EmCamera* camera = dat_14157f168->sub_1400b9180();
    Eva::EmViewportRange viewport;
    std::memset(&viewport, 0, sizeof(viewport));
    Eva::EmDraw::GetInstance()->GetGeDeviceContext(0)->GetViewport(viewport);
    Eva::EmVector place = sub_1400ba130(entry->GetPos(), camera);
    if (place.x < 0.0f || place.y < 0.0f || place.x > static_cast<float>(viewport.width) ||
        place.y > static_cast<float>(viewport.height) || place.z < 0.0f) {
        return 0;
    }
    Eva::EmVector ahead = camera->GetInterest() - camera->GetPosition();
    Eva::EmVector back = Center(m_owner000) - entry->GetPos();
    Normalize(&ahead);
    Normalize(&back);
    return back.y * ahead.y + back.x * ahead.x + back.z * ahead.z > 0.0f ? 0 : 1;
}

// Takes the nearest of the kinds in `kinds` (a bit per kind). `places` says how good a place has to be: near
// and on the screen comes first, then near, then on the screen, then any. Allies that are down come before others.
int MobTarget::Select(int places, int kinds, int quiet) {
    int count = m_list1b0.GetCount();
    MobTargetEntry* downedNearSeen = nullptr;
    MobTargetEntry* downedNear = nullptr;
    MobTargetEntry* nearSeen = nullptr;
    MobTargetEntry* nearby = nullptr;
    MobTargetEntry* downedSeen = nullptr;
    MobTargetEntry* downed = nullptr;
    MobTargetEntry* seen = nullptr;
    MobTargetEntry* any = nullptr;
    MobTargetCameras* cameras = dat_14157f168;
    ClearInline();
    m_target_mode164 = -1;
    if (cameras->sub_1400b9260(0) == 1) {
        places = -1;
    }
    for (int i = 0; i < count; ++i) {
        MobTargetEntry* entry = m_list1b0.Get(i);
        if (((kinds & 1) == 0 && entry->m_kind00 == MobTargetEntry::kEnemy) ||
            ((kinds & 2) == 0 && entry->m_kind00 == MobTargetEntry::kAlly) ||
            ((kinds & 4) == 0 && entry->m_kind00 == MobTargetEntry::kMarker) ||
            ((kinds & 8) == 0 && entry->m_kind00 == MobTargetEntry::kObject) ||
            ((kinds & 0x10) == 0 && entry->m_kind00 == MobTargetEntry::kPoint)) {
            continue;
        }
        int isDowned = 0;
        if (XG::Game::Quest::IsBossQuest() && entry->m_kind00 == MobTargetEntry::kAlly) {
            if (entry->m_mob10 != nullptr && entry->m_mob10->m_sub11d0.m_state3f0 == kStateDown) {
                isDowned = 1;
            }
            if (entry->m_mob10 != nullptr && entry->m_mob10->m_sub11d0.m_state3f0 == kStateDown2) {
                isDowned = 1;
            }
        }
        if (isDowned) {
            downed = downed != nullptr ? GetNearer(downed, entry) : entry;
            if (!IsOnScreen(entry)) {
                if (LengthSquared(entry->GetPos() - Center(m_owner000)) < 225.0f) {
                    downedNear = downedNear != nullptr ? GetNearer(downedNear, entry) : entry;
                }
            } else {
                downedSeen = downedSeen != nullptr ? GetNearer(downedSeen, entry) : entry;
                if (LengthSquared(entry->GetPos() - Center(m_owner000)) < 225.0f) {
                    // The game compares with the nearest of the others here, not with its own.
                    downedNearSeen = nearSeen != nullptr ? GetNearer(nearSeen, entry) : entry;
                }
            }
        } else {
            any = any != nullptr ? GetNearer(any, entry) : entry;
            if (!IsOnScreen(entry)) {
                if (LengthSquared(entry->GetPos() - Center(m_owner000)) < 100.0f) {
                    nearby = nearby != nullptr ? GetNearer(nearby, entry) : entry;
                }
            } else {
                seen = seen != nullptr ? GetNearer(seen, entry) : entry;
                if (LengthSquared(entry->GetPos() - Center(m_owner000)) < 100.0f) {
                    nearSeen = nearSeen != nullptr ? GetNearer(nearSeen, entry) : entry;
                }
            }
        }
    }
    MobTargetEntry* best = nullptr;
    if (downedNearSeen != nullptr) {
        if ((places & 1) != 0) {
            best = downedNearSeen;
        }
    } else if (downedNear != nullptr) {
        if ((places & 2) != 0) {
            best = downedNear;
        }
    } else if (nearSeen != nullptr) {
        if ((places & 4) != 0) {
            best = nearSeen;
        }
    } else if (nearby != nullptr) {
        if ((places & 8) != 0) {
            best = nearby;
        }
    } else if (downedSeen != nullptr) {
        if ((places & 0x10) != 0) {
            best = downedSeen;
        }
    } else if (downed != nullptr) {
        if ((places & 0x20) != 0) {
            best = downed;
        }
    } else if (seen != nullptr) {
        if ((places & 0x40) != 0) {
            best = seen;
        }
    } else if (any != nullptr) {
        if ((places & 0x80) != 0) {
            best = any;
        }
    }
    if (cameras->sub_1400b9260(0) == 1) {
        best = nearSeen != nullptr ? nearSeen : seen;
    }
    if (best != nullptr) {
        if (IsSameInline(best, UpdateCurrent()) && best->m_kind00 == MobTargetEntry::kEnemy && quiet == 0) {
            PlayEffect();
        }
        SetTarget(best);
        return 1;
    }
    m_value170 = 0;
    return 0;
}

// The one that lies the way the stick points, as seen on the screen from the current one.
MobTargetEntry* MobTarget::SelectByStick(const Eva::EmVector* stick) {
    MobTargetCameras* cameras = dat_14157f168;
    if (static_cast<unsigned int>(cameras->sub_1400b9260(0) - 2) <= 1) {
        return nullptr;
    }
    MobTargetEntry* current = UpdateCurrent();
    if (current == nullptr) {
        return nullptr;
    }
    if (m_stickFree16c == 0) {
        return nullptr;
    }
    m_stickFree16c = 0;
    Eva::EmVector way = *stick;
    Normalize(&way);
    way.x *= -1.0f;
    Eva::EmVector from = sub_1400ba130(current->GetPos(), cameras->sub_1400b9180());
    MobTargetEntry* best = nullptr;
    float bestScore = 0.0f;
    const Afx::ScreenInfo screen = *Afx::IFramework::GetInstance()->DoGetScreenInfo(0);
    float width = static_cast<float>(screen.screen_width);
    float height = static_cast<float>(screen.screen_height);
    float nearestDistance = 500.0f;
    MobTargetEntry* nearest = nullptr;
    MobTargetEntry* next = nullptr;
    int count = m_list1b0.GetCount();
    for (int i = 0; i < count; ++i) {
        MobTargetEntry* entry = m_list1b0.Get(i);
        if (entry == nullptr) {
            continue;
        }
        if (IsSame(current, entry)) {
            next = m_list1b0.Get(i + 1 < count ? i + 1 : 0);
            continue;
        }
        float distance = Length(current->GetPos() - entry->GetPos());
        if (distance < nearestDistance) {
            nearestDistance = distance;
            nearest = entry;
        }
        if (cameras->sub_1400b9260(0) == 1 && !IsOnScreen(entry)) {
            continue;
        }
        const Eva::EmVector& zero = Eva::EmMathConst::vZero;
        if (way.x == zero.x && way.y == zero.y && way.z == zero.z && way.w == zero.w) {
            continue;
        }
        Eva::EmVector to = from - sub_1400ba130(entry->GetPos(), cameras->sub_1400b9180());
        Eva::EmVector dir = to;
        Normalize(&dir);
        float cosine = dir.y * way.y + dir.x * way.x + dir.z * way.z;
        cosine = cosine < -1.0f ? -1.0f : (cosine < 1.0f ? cosine : 1.0f);
        float angle = std::acos(cosine);
        if (!(angle > 0.00001f)) {
            angle = 0.0f;
        }
        union {
            float f;
            unsigned int u;
        } bits;
        bits.f = angle;
        if ((bits.u & 0x7fffffff) == 0x7f800000) {
            angle = 0.0f;
        }
        if (angle >= dat_141487ca4) {
            continue;
        }
        float length = Length(to);
        float turn = angle != 0.0f ? angle / dat_141487ca4 : 0.0f;
        float away = length != 0.0f ? 0.5f / std::sqrt((height * height + width * width) * 0.25f) * length : 0.0f;
        float score = (1.0f - turn) * 0.5f + (0.5f - away);
        if (best == nullptr || score > bestScore) {
            best = entry;
            bestScore = score;
        }
    }
    const Eva::EmVector& zero = Eva::EmMathConst::vZero;
    if (way.x == zero.x && way.y == zero.y && way.z == zero.z && way.w == zero.w && best == nullptr) {
        best = next;
    }
    return best != nullptr ? best : nearest;
}

void MobTarget::SetTarget(const MobTargetEntry* entry) { SetTargetInline(entry); }

__forceinline void MobTarget::SetTargetInline(const MobTargetEntry* entry) {
    if (entry == nullptr) {
        return;
    }
    switch (entry->m_kind00) {
    case MobTargetEntry::kEnemy:
        if (entry->m_mob10->m_mode40 == 1 || entry->m_mob10->m_mode40 == 2) {
            m_target050 = entry->m_mob10;
            m_part058 = entry->m_part0c;
            break;
        }
    case MobTargetEntry::kAlly:
        m_target050 = entry->m_mob10;
        m_part058 = -1;
        break;
    case MobTargetEntry::kMarker:
        m_value0d8 = entry->m_index08;
        break;
    case MobTargetEntry::kObject:
        m_objectIndex0dc = entry->m_index08;
        break;
    case MobTargetEntry::kPoint:
        if (entry->m_point28 != nullptr) {
            m_point060 = entry->m_point28;
            m_pointIndex068 = entry->m_part0c;
        }
        break;
    }
    m_target_mode164 = entry->m_kind00;
    UpdateCurrent();
}

// The gates that can be used and the markers of the goal, within the range.
int MobTarget::CollectMarkers() {
    if (static_cast<unsigned int>(dat_14157f168->sub_1400b9260(0) - 2) <= 1) {
        return 0;
    }
    m_markers0e0.clear();
    MobTargetBattle* battle = dat_1415681c0;
    MobTargetStage* stage = dat_1415827e8;
    MobTargetWorld* world = static_cast<int>(dat_141587a58.size()) > 0 ? dat_141587a58[0] : nullptr;
    if (world != nullptr) {
        for (int i = 0; i < static_cast<int>(world->m_markers270.size()); ++i) {
            MobLockOnTarget* marker = world->sub_140345d00(i);
            if (marker == nullptr) {
                continue;
            }
            if (battle->GetGates()->Find(stage->m_stage928, marker->m_name28.c_str()) == nullptr ||
                battle->GetGates()->GetExtra(stage->m_stage928, marker->m_name28.c_str()) != 2) {
                continue;
            }
            float range = GetRangeInline();
            if (LengthSquared(Center(m_owner000) - marker->m_posd0) < range * range) {
                Marker found = {marker, i};
                m_markers0e0.push_back(found);
            }
        }
        __int64 count = static_cast<int>(stage->m_markersaa0.size());
        for (__int64 i = 0; i < count; ++i) {
            int index = i >= 0 && static_cast<int>(i) < static_cast<int>(stage->m_markersaa0.size()) ? stage->m_markersaa0[i] : -1;
            MobLockOnTarget* marker = world->sub_140345d00(index);
            if (marker == nullptr) {
                continue;
            }
            float distance = LengthSquared(Center(m_owner000) - marker->m_posd0);
            float range = GetRangeInline();
            if (distance < range * range) {
                Marker found = {marker, index};
                m_markers0e0.push_back(found);
            }
        }
    }
    return m_markers0e0.size() != 0 ? 1 : 0;
}

// Fills the list with what can be aimed at from here.
void MobTarget::Collect() {
    MobTargetBattle* battle = dat_1415681c0;
    if (battle == nullptr) {
        return;
    }
    for (int i = 0; i < 14; ++i) {
        if ((m_seen090 & (1 << i)) == 0) {
            continue;
        }
        Mob* mob = battle->GetMob(i);
        if (mob == nullptr || mob == m_owner000 || mob->vf65() || (mob->m_flags58 & 0x100000) != 0) {
            continue;
        }
        float distance = LengthSquared(Center(m_owner000) - Center(mob));
        float range = GetRange();
        if (distance >= range * range) {
            continue;
        }
        if (xv2p_ProtectIsGbbMode() && sub_140818df0(0xd) && battle->sub_140156480(m_owner000->m_index44, mob->m_index44) == 1 &&
            sub_140818900(mob, 0) == 1 && mob->vf62()) {
            continue;
        }
        int enemy = 1;
        if (battle->sub_140156480(m_owner000->m_index44, mob->m_index44)) {
            // Of its own side, only the ones that can be helped up.
            if (m_owner000->vf62()) {
                if (mob->vf62()) {
                    continue;
                }
            } else if (!mob->vf62()) {
                if (!IsDowned(mob)) {
                    continue;
                }
                MobTargetQuest* quest = dat_1415681b8;
                if (quest != nullptr && battle->IsGbbMode()) {
                    MobTargetQuestChara* chara = sub_1408147f0(mob);
                    if (chara != nullptr) {
                        int id = chara->GetId();
                        Mob* other = quest->sub_140813f80(id);
                        if (other != nullptr) {
                            int moving = (other->GetControlKind() & ~2) == 0 ? quest->m_room930->sub_1408063d0(id)
                                                                              : quest->m_area908->sub_1407ca470();
                            if (moving) {
                                continue;
                            }
                        }
                    }
                }
            }
            MobTargetQuest* quest = dat_1415681b8;
            if (quest != nullptr && battle->IsGbbMode()) {
                if (battle->GetMode90() == 0 || !quest->sub_14080f310(mob->m_index44)) {
                    continue;
                }
            }
            enemy = 0;
        } else {
            if (mob->vf62() || m_owner000->vf62()) {
                continue;
            }
        }
        Eva::EmVector head;
        mob->m_body4d8->vf66(&head, 2);
        if (!mob->vf62() || enemy) {
            Eva::EmVector to = head;
            Eva::EmVector from;
            m_owner000->m_body4d8->vf66(&from, 2);
            if (m_owner000->vf62()) {
                from = m_owner000->GetCenterPos();
            }
            if (sub_1401441f0(&to, &from, 0x16, nullptr, nullptr, nullptr)) {
                continue;
            }
            if (enemy && (mob->m_mode40 == 1 || mob->m_mode40 == 2)) {
                unsigned int parts = mob->m_sub1fd0.m_parts008.m_ring00.m_count0c;
                for (unsigned int part = 0; part < parts; ++part) {
                    m_list1b0.AddMob(mob, enemy, part);
                }
                continue;
            }
        }
        m_list1b0.AddMob(mob, enemy, -1);
    }
    CollectMarkers();
    int markers = static_cast<int>(m_markers0e0.size());
    for (int i = 0; i < markers; ++i) {
        MobLockOnTarget* marker = m_markers0e0[i].m_marker00;
        int index = m_markers0e0[i].m_index08;
        MobTargetStage* stage = dat_1415827e8;
        MobTargetGates* gates = battle->GetGates();
        if (gates->Find(stage->m_stage928, marker->m_name28.c_str()) != nullptr) {
            if (gates->GetExtra(stage->m_stage928, marker->m_name28.c_str()) != 2) {
                continue;
            }
            MobTargetEntry entry;
            entry.SetMarker(marker, 0, 0);
            if (!IsOnScreen(&entry)) {
                continue;
            }
        }
        float distance = LengthSquared(Center(m_owner000) - marker->m_posd0);
        float range = GetRangeInline();
        if (distance < range * range && marker->m_enabled20 != 0 && (marker->m_flags52 & 1) == 0 && !stage->sub_140269b00(marker) &&
            !m_owner000->vf62()) {
            m_list1b0.AddMarker(marker, index);
        }
    }
    for (int i = 0; i < 8; ++i) {
        MobPointSource* point = battle->GetPoint(i);
        if (point != nullptr && point->vf14()) {
            m_list1b0.AddPoint(point, i, i);
        }
    }
    // The current one stays in the list even when it is out of sight.
    if (UpdateCurrent() == nullptr) {
        return;
    }
    int count = m_list1b0.GetCount();
    MobTargetEntry* current = UpdateCurrent();
    for (int i = 0; i < count; ++i) {
        if (IsSameInline(m_list1b0.Get(i), current)) {
            return;
        }
    }
    switch (current->m_kind00) {
    case MobTargetEntry::kEnemy:
    case MobTargetEntry::kAlly:
        if (current->m_mob10 != nullptr) {
            m_list1b0.AddMob(current->m_mob10, 1, -1);
        }
        break;
    case MobTargetEntry::kMarker:
        if (current->m_marker18 != nullptr) {
            m_list1b0.AddMarker(current->m_marker18, -1);
        }
        break;
    case MobTargetEntry::kObject:
        if (current->m_object20 != nullptr) {
            m_list1b0.AddObject(current->m_object20, -1);
        }
        break;
    case MobTargetEntry::kPoint:
        if (current->m_point28 != nullptr) {
            m_list1b0.AddPoint(current->m_point28, current->m_part0c, -1);
        }
        break;
    }
}

// The mark over the head of the fighter that was picked.
void MobTarget::PlayEffect() {
    if (m_target050 == nullptr) {
        return;
    }
    MobTargetEffects* effects = dat_14157f980;
    if (effects == nullptr) {
        return;
    }
    Eva::EmVector head = Eva::EmMathConst::vW;
    m_target050->m_body4d8->vf66(&head, 4);
    Eva::EmVector pos = m_target050->GetPos();
    pos.y = pos.y + 1.2f > head.y ? pos.y + 1.2f : head.y;
    pos.w = 1.0f;
    MobTargetEffect param;
    param.m_owner08 = &m_target050->m_vfx9e0;
    param.m_screen38 = 0;
    param.m_value30 = 0;
    param.m_value3c = -1;
    param.m_id00 = 0x10;
    param.m_bone10 = 4;
    param.m_pos20 = pos;
    if (dat_1415681c0 != nullptr && dat_1415681c0->sub_140155f80() != 0) {
        unsigned int screens = 1;
        Common::GameRenderPass* pass = Common::GameRenderPass::GetInstancePtr();
        if (pass != nullptr) {
            Common::GameRenderPassStateMgr* state = pass->GetGRPStateMgr();
            if (state != nullptr) {
                screens = state->GetRenderingScreenNum();
            }
        }
        param.m_screen38 = static_cast<unsigned int>(m_owner000->m_index44) % screens;
    }
    effects->sub_14079c570(&param);
}

// Who has been in range. A fighter that leaves it stays known for 60 frames.
void MobTarget::UpdateSeen() {
    if (static_cast<unsigned int>(dat_14157f168->sub_1400b9260(0) - 2) <= 1) {
        return;
    }
    MobTargetBattle* battle = dat_1415681c0;
    for (int i = 0; i < 14; ++i) {
        unsigned int bit = 1 << i;
        Mob* mob = battle->GetMob(i);
        if (mob == nullptr || mob == m_owner000 || static_cast<unsigned int>(mob->m_sub11d0.m_state3f0 - 0x43) <= 1) {
            m_seen090 &= ~bit;
            continue;
        }
        int marked = 0;
        int out = mob->vf62();
        if (battle->sub_140156480(m_owner000->m_index44, mob->m_index44)) {
            if ((m_owner000->m_flags5c & 0x40000000) != 0 && out && !m_owner000->vf62()) {
                m_seen090 &= ~bit;
                continue;
            }
            out = 0;
        }
        if (battle->sub_140156210(m_owner000->m_index44, mob->m_index44) && !out && !mob->vf65()) {
            Eva::EmVector to = Center(m_owner000) - Center(mob);
            float range = GetRange();
            if (LengthSquared(to) >= range * range) {
                if ((m_owner000->m_flags5c & 0x10) != 0 && m_owner000->m_sub_b10.Func108630()) {
                    marked = 1;
                }
                if (sub_140120520(m_owner000) || marked) {
                    m_seen090 |= bit;
                    m_unseenFrames09c[i] = 0;
                    continue;
                }
            } else {
                m_seen090 |= bit;
                m_unseenFrames09c[i] = 0;
                continue;
            }
        }
        ++m_unseenFrames09c[i];
        if ((m_seen090 & bit) != 0 && m_unseenFrames09c[i] > 60) {
            m_seen090 &= ~bit;
        }
    }
}

void MobTarget::Search() {
    MobTargetBattle* split = dat_1415681c0;
    m_input1d4 = 0;
    m_value174 = 0;
    m_near110.clear();
    MobTargetBattle* battle = dat_1415681c0;
    for (int i = 0; i < 14; ++i) {
        if ((m_seen090 & (1 << i)) == 0) {
            continue;
        }
        Mob* mob = battle->GetMob(i);
        if (mob == nullptr || mob == m_owner000 || mob->vf65()) {
            continue;
        }
        Eva::EmVector to = Center(m_owner000) - Center(mob);
        float range = GetRange() + 5.0f;
        if (LengthSquared(to) < range * range && !battle->sub_140156480(m_owner000->m_index44, mob->m_index44)) {
            m_near110.push_back(mob);
        }
    }
    ++m_frames128;
    if (m_frames128 > 60) {
        m_frames128 = 0;
    }
    if (split != nullptr && split->sub_140155f80()) {
        return;
    }
    if ((m_owner000->m_flags68 & 0x10) != 0 || sub_1401207c0(m_owner000)) {
        if (StickLengthSquared(m_owner000) >= 0.0025f || PadOf(m_owner000)->m_button48->IsPressed()) {
            m_input1d4 = 1;
        }
        if (IsLockOnPressed(m_owner000)) {
            m_input1d4 = 1;
        }
    }
    if ((m_owner000->m_flags68 & 0x10) != 0 && HasFighter()) {
        return;
    }
    m_list1b0.Reset();
    UpdateSeen();
    if (m_owner000->GetSlotCount() || CheckLost() || sub_1401207c0(m_owner000)) {
        return;
    }
    m_forAction1d8 = 0;
    if ((m_owner000->m_sub11d0.m_state3f0 == 0x12 || sub_140120bd0(m_owner000) || sub_1401205d0(m_owner000)) &&
        (m_owner000->m_sub11d0.m_pad020[0] & 2) == 0) {
        if (m_target_mode164 != -1) {
            return;
        }
        int action = m_owner000->m_sub11d0.m_bacId0b8;
        if (static_cast<unsigned int>(action - 300) > 0x6d && action != 0x1b3) {
            return;
        }
        m_forAction1d8 = 1;
        Collect();
        Select(4, 1, 0);
        if (HasFighter()) {
            m_value170 = 1;
            m_value174 = 1;
        }
        return;
    }
    UpdateButton();
    --m_value094;
    if (m_value170 == 0) {
        return;
    }
    if (m_stick1dc == 0 && m_button228 == 0) {
        if (m_pressed168 != 0) {
            Collect();
            Select(-1, -1, 0);
        }
        return;
    }
    Collect();
    if (!HasAny()) {
        return;
    }
    Eva::EmVector stick = PadOf(m_owner000)->m_stick110;
    if (LengthSquared(stick) >= 0.0025f || PadOf(m_owner000)->m_button48->IsPressed()) {
        m_input1d4 = 1;
        MobTargetEntry* entry = SelectByStick(&stick);
        if (entry == nullptr) {
            Select(-1, -1, 1);
        } else if (!IsSame(entry, UpdateCurrent())) {
            ClearInline();
            SetTarget(entry);
            if (m_target_mode164 == MobTargetEntry::kEnemy) {
                PlayEffect();
            }
        }
    }
}

// Takes the first target that was asked for and is there. A request ends after its time.
void MobTarget::ApplyRequests() {
    XG::MonitorLock lock(m_lock200);
    float frames = Common::GetFrameDelta();
    MobTargetBattle* battle = dat_1415681c0;
    MobTargetEntry entry;
    std::vector<Request>::iterator it = m_requests1e8.begin();
    while (it != m_requests1e8.end()) {
        int kind = it->m_kind00;
        int index = it->m_index04;
        it->m_time08 -= frames;
        int done = it->m_time08 < 0.0f ? 1 : 0;
        entry.Clear();
        switch (kind) {
        case 2:
            if (static_cast<unsigned __int64>(static_cast<__int64>(index)) < m_markers0e0.size() && index >= 0) {
                entry.SetMarker(m_markers0e0[index].m_marker00, 0, -1);
                done = 1;
            }
            break;
        case 4:
            if (static_cast<unsigned int>(index) <= 13) {
                MobPointSource* point = battle->GetPoint(index);
                if (point != nullptr && point->vf14()) {
                    entry.SetPoint(point, index, 1, -1);
                    done = 1;
                }
            }
            break;
        case 5: {
            Mob* mob = battle->GetMob(index);
            if (mob != nullptr) {
                entry.SetMob(mob, 0, 1, -1);
                done = 1;
            }
            break;
        }
        default:
            done = 1;
            break;
        }
        if (entry.m_used30 != 0) {
            ClearInline();
            m_target_mode164 = -1;
            SetTargetInline(&entry);
            m_value170 = 1;
            m_value174 = 1;
        }
        if (done) {
            it = m_requests1e8.erase(it);
        } else {
            ++it;
        }
    }
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
