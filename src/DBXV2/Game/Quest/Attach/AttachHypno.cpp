#include "Game/Quest/Attach/AttachHypno.h"
#include <cmath>
#include <cstddef>
#include "Eva/EmMath.h"
#include "Game/Quest/AreaChange.h"
#include "Game/Quest/Attach/AttachChara.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Quest {

// GUESS: names. Views of the battle player (the character's body), the
// battle and quest systems and the helpers the hypnosis uses.
struct HypnoParam {
    unsigned int m_flags00;  // 0x10: ?; 0x20: hypnotized look
    unsigned char m_unknown004[0x340 - 0x4];
};

struct HypnoMotion {
    virtual void vf00();
    virtual void vf01();
    virtual void vf02();
    virtual int GetSide();      // [3] +0x18
    virtual float GetAngle();   // [4] +0x20
};

struct HypnoAura {
    void Set(int slot, int a, int* value, int b);  // sub_14011cd40
    void Apply();                                  // sub_14011ccb0
};

struct HypnoCamera {
    virtual void vf00();
    virtual void Stop();  // [1] +0x8
    void Reset();         // sub_140070010
};

struct HypnoRide {
    void Set(int a, int b);  // sub_140102af0
    void Clear();            // sub_140102810

    unsigned char m_unknown00[0xc];
    int m_state0c;
};

struct HypnoTracker {
    virtual void vf000();
    virtual void vf001();
    virtual void vf002();
    virtual void vf003();
    virtual void vf004();
    virtual void vf005();
    virtual void vf006();
    virtual void vf007();
    virtual void vf008();
    virtual void vf009();
    virtual void vf010();
    virtual void vf011();
    virtual void vf012();
    virtual void vf013();
    virtual void vf014();
    virtual void vf015();
    virtual void vf016();
    virtual void vf017();
    virtual void vf018();
    virtual void vf019();
    virtual void vf020();
    virtual void vf021();
    virtual void vf022();
    virtual void vf023();
    virtual void vf024();
    virtual void vf025();
    virtual void vf026();
    virtual void vf027();
    virtual void vf028();
    virtual void vf029();
    virtual void vf030();
    virtual void vf031();
    virtual void vf032();
    virtual void vf033();
    virtual void vf034();
    virtual void vf035();
    virtual void vf036();
    virtual void vf037();
    virtual void vf038();
    virtual void vf039();
    virtual void vf040();
    virtual void vf041();
    virtual void vf042();
    virtual void vf043();
    virtual void vf044();
    virtual void vf045();
    virtual void vf046();
    virtual void vf047();
    virtual void vf048();
    virtual void vf049();
    virtual void vf050();
    virtual void vf051();
    virtual void vf052();
    virtual void vf053();
    virtual void vf054();
    virtual void vf055();
    virtual void vf056();
    virtual void vf057();
    virtual void vf058();
    virtual void vf059();
    virtual void vf060();
    virtual void vf061();
    virtual void vf062();
    virtual void vf063();
    virtual void vf064();
    virtual void vf065();
    virtual void vf066();
    virtual void vf067();
    virtual void vf068();
    virtual void vf069();
    virtual void vf070();
    virtual void vf071();
    virtual void vf072();
    virtual void vf073();
    virtual void vf074();
    virtual void vf075();
    virtual void vf076();
    virtual void vf077();
    virtual void vf078();
    virtual void vf079();
    virtual void vf080();
    virtual void vf081();
    virtual void vf082();
    virtual void vf083();
    virtual void vf084();
    virtual void vf085();
    virtual void vf086();
    virtual void vf087();
    virtual void vf088();
    virtual void vf089();
    virtual void vf090();
    virtual void vf091();
    virtual void vf092();
    virtual void vf093();
    virtual void vf094();
    virtual void vf095();
    virtual void vf096();
    virtual void vf097();
    virtual void vf098();
    virtual void vf099();
    virtual void vf100();
    virtual void vf101();
    virtual void vf102();
    virtual void vf103();
    virtual void vf104();
    virtual void vf105();
    virtual void vf106();
    virtual void vf107();
    virtual void vf108();
    virtual void vf109();
    virtual void vf110();
    virtual void vf111();
    virtual void vf112();
    virtual void vf113();
    virtual void vf114();
    virtual void vf115();
    virtual void vf116();
    virtual void vf117();
    virtual void vf118();
    virtual void vf119();
    virtual void vf120();
    virtual void vf121();
    virtual void vf122();
    virtual void vf123();
    virtual void vf124();
    virtual void vf125();
    virtual void vf126();
    virtual void vf127();
    virtual void vf128();
    virtual void vf129();
    virtual void vf130();
    virtual void vf131();
    virtual void vf132();
    virtual void vf133();
    virtual void Detach();  // [134] +0x430
};

struct HypnoBody {
    int GetControl();                 // nt_training_qol_1400c9340
    int GetPhase();                   // sub_1400c8bb0
    void SetFlag(int flag, int value);  // sub_1400c9a20
    void SetCondition(int condition);   // sub_1400d9270
    void StartMotion(int a, int b, int c, int d, int e, int f, float g);  // nt_awoken_skills_1400ca320
    void SetVisible(int visible);     // nt_awoken_skills_1400c4570
    void ResetBody(int flag);         // sub_1400d6f00

    virtual void vf000(); virtual void vf001(); virtual void vf002(); virtual void vf003();
    virtual void vf004(); virtual void vf005(); virtual void vf006(); virtual void vf007();
    virtual void vf008(); virtual void vf009(); virtual void vf010(); virtual void vf011();
    virtual void vf012(); virtual void vf013(); virtual void vf014(); virtual void vf015();
    virtual void vf016(); virtual void vf017(); virtual void vf018(); virtual void vf019();
    virtual void vf020(); virtual void vf021(); virtual void vf022(); virtual void vf023();
    virtual void vf024();
    virtual void Stop();          // [25] +0xc8
    virtual void vf026(); virtual void vf027();
    virtual void vf028(); virtual void vf029(); virtual void vf030(); virtual void vf031();
    virtual void vf032(); virtual void vf033(); virtual void vf034(); virtual void vf035();
    virtual void vf036(); virtual void vf037(); virtual void vf038(); virtual void vf039();
    virtual void vf040(); virtual void vf041(); virtual void vf042(); virtual void vf043();
    virtual void vf044(); virtual void vf045(); virtual void vf046(); virtual void vf047();
    virtual void vf048(); virtual void vf049(); virtual void vf050(); virtual void vf051();
    virtual void vf052(); virtual void vf053(); virtual void vf054(); virtual void vf055();
    virtual void vf056(); virtual void vf057(); virtual void vf058(); virtual void vf059();
    virtual void vf060(); virtual void vf061();
    virtual int IsVisible();      // [62] +0x1f0
    virtual void ResetCamera();   // [63] +0x1f8

    HypnoBody* GetLockTarget() {
        if (m_lockKind2134 >= 2) {
            return nullptr;
        }
        if (m_lockKind2134 < 0) {
            return nullptr;
        }
        return m_lock2020;
    }
    // The position is read unaligned (movups).
    Eva::EmVector GetPos() const {
        Eva::EmVector pos;
        pos.v = _mm_loadu_ps(m_pos1a70);
        return pos;
    }
    void ClearLock() {
        m_lockKind2134 = -1;
        m_lock2020 = nullptr;
        m_lockValue2028 = 0;
    }

    unsigned char m_unknown0008[0x44 - 0x8];
    int m_index44;
    unsigned char m_unknown0048[0x68 - 0x48];
    unsigned int m_flags68;
    unsigned char m_unknown006c[0x90 - 0x6c];
    HypnoMotion m_motion90;
    unsigned char m_unknown0098[0xb0 - 0x98];
    HypnoParam m_param0b0;
    unsigned char m_unknown03f0[0x4b8 - 0x3f0];
    int m_kind4b8;
    unsigned char m_unknown04bc[0x4d8 - 0x4bc];
    HypnoTracker* m_tracker4d8;
    unsigned char m_unknown04e0[0x9e0 - 0x4e0];
    unsigned char m_sound9e0[0x20];
    HypnoRide* m_ridea00;
    unsigned char m_unknown0a08[0x11a0 - 0xa08];
    HypnoCamera* m_camera11a0;
    HypnoAura* m_aura11a8;
    unsigned char m_unknown11b0[0x15c0 - 0x11b0];
    int m_state15c0;
    unsigned char m_unknown15c4[0x1a70 - 0x15c4];
    float m_pos1a70[4];
    unsigned char m_unknown1a80[0x1e30 - 0x1a80];
    HypnoBody* m_holder1e30;
    unsigned char m_unknown1e38[0x2020 - 0x1e38];
    HypnoBody* m_lock2020;
    int m_lockValue2028;
    unsigned char m_unknown202c[0x2134 - 0x202c];
    int m_lockKind2134;
    unsigned char m_unknown2138[0x2300 - 0x2138];
    int m_marker2300;
};

static_assert(offsetof(HypnoBody, m_index44) == 0x44, "");
static_assert(offsetof(HypnoBody, m_flags68) == 0x68, "");
static_assert(offsetof(HypnoBody, m_motion90) == 0x90, "");
static_assert(offsetof(HypnoBody, m_param0b0) == 0xb0, "");
static_assert(offsetof(HypnoBody, m_state15c0) == 0x15c0, "");

struct HypnoCast {
    unsigned char m_unknown000[0x358];
    int m_away358;
};

struct HypnoHud {
    void Hide(int team);               // sub_140068f70
    int FindSlot(HypnoBody* body);     // sub_140064ce0
    void Refresh(int slot);            // sub_140068570
};
HypnoHud* GetHud();                    // sub_140064940

struct HypnoMarkers {
    void Show(int player);    // sub_1407fa790
    void Hide(int player);    // sub_1407fa5d0
    void Release(int player); // sub_1407fa820
    void Select(int marker);  // sub_1407fa8b0
    void ShowAlly();          // sub_1407fa560
    void ShowEnemy();         // sub_1407fa660
};
extern HypnoMarkers* g_14157f958;

struct HypnoMap {
    int GetCount();                      // sub_1407e2eb0
    Attach::AttachChara* GetCast(int index);  // sub_1407e2e30
    Attach::AttachChara* GetLeader();    // sub_1407e3290
};
struct HypnoSession {
    int IsActive();  // sub_140806580
};
struct HypnoQuestSystem {
    int GetSide(int stage);  // sub_14080dba0
    int GetCastCount() {
        if (m_map960 == nullptr) {
            return 0;
        }
        return m_map960->GetCount();
    }

    unsigned char m_unknown000[0x908];
    AreaChange* m_area908;
    unsigned char m_unknown910[0x930 - 0x910];
    HypnoSession* m_session930;
    unsigned char m_unknown938[0x960 - 0x938];
    HypnoMap* m_map960;
};
extern HypnoQuestSystem* g_1415681b8;

struct HypnoLocal {
    int GetIndex();  // sub_140092050
};
struct HypnoBattle {
    HypnoBody* GetPlayer(int index) { return static_cast<unsigned int>(index) < 14 ? m_players3a58[index] : nullptr; }

    unsigned char m_unknown0000[0x7c];
    HypnoLocal m_local7c;
    unsigned char m_unknown007d[0x3a58 - 0x7d];
    HypnoBody* m_players3a58[14];
    unsigned char m_unknown3ac8[0x6f20 - 0x3ac8];
    int m_stage6f20;
    int m_unknown6f24;
    int m_loading6f28;
};
extern HypnoBattle* g_1415681c0;

struct HypnoSoundSystem {
    void Stop(void* sound, unsigned int a, int b);  // sub_140963930
};
extern HypnoSoundSystem* g_141568368;
struct HypnoSoundList {
    void Remove(void* sound);  // sub_14079c2e0
};
extern HypnoSoundList* g_14157f980;
struct HypnoView {
    virtual void vf00(); virtual void vf01(); virtual void vf02(); virtual void vf03();
    virtual void vf04(); virtual void vf05(); virtual void vf06(); virtual void vf07();
    virtual void vf08(); virtual void vf09(); virtual void vf10(); virtual void vf11();
    virtual void vf12(); virtual void vf13(); virtual void vf14(); virtual void vf15();
    virtual void vf16(); virtual void vf17(); virtual void vf18(); virtual void vf19();
    virtual void vf20(); virtual void vf21(); virtual void vf22(); virtual void vf23();
    virtual void vf24(); virtual void vf25();
    virtual void Reset(int flag);  // [26] +0xd0
};
struct HypnoViewManager {
    HypnoView* GetView(int index);  // sub_1400b9ec0
};
extern HypnoViewManager* g_14157f168;

extern const char* g_1414c1bb0;

int GetPlayerCount();             // sub_140815fa0
int GetCurrentStage();            // sub_140816b70
int IsNetwork();                  // sub_140818590
Attach::AttachChara* QmlIdToEventCast(int index);  // sub_140814790
HypnoCast* FindPlayerCast(HypnoBody* body);        // sub_1408147f0
int IsHypnoLocked(HypnoBody* body);                // sub_1400d0230
void PlaySe(int id, int flag);                     // sub_140855310

namespace Attach {

extern const int g_14110bf40[2];  // pose motions by side: 0x3b, 0x3e

AttachHypno::AttachHypno() {
}

void AttachHypno::vf01(AttachChara* chara, const AttachParam* param, const AttachOwner* owner) {
    if (chara != nullptr) {
        chara->m_lifeSaved3a0 = chara->m_life308;
    }
}

void AttachHypno::RestoreParam(AttachChara* chara) {
    if (chara == nullptr) {
        return;
    }
    HypnoBody* body = reinterpret_cast<HypnoBody*>(chara->GetBody());
    if (body != nullptr) {
        body->SetFlag(1, 0);
        HypnoParam param = body->m_param0b0;
        if (m_saved0c == 0) {
            param.m_flags00 &= ~0x20u;
        }
        body->m_param0b0 = param;
    }
}

int AttachHypno::vf06(AttachChara* chara, int which) {
    switch (which) {
    case 0:
        return m_player18;
    case 1:
        return m_from10;
    case 2:
        return m_to14;
    }
    return -1;
}

void AttachHypno::ResetPlayer(AttachChara* chara) {
    HypnoBattle* battle = g_1415681c0;
    if (battle == nullptr) {
        return;
    }
    HypnoMarkers* markers = g_14157f958;
    markers->Release(chara->GetPlayerIndex());
    if (m_player18 >= 0 && m_player18 < GetPlayerCount()) {
        HypnoBody* body = battle->GetPlayer(m_player18);
        if (body != nullptr) {
            g_14157f958->Select(body->m_marker2300);
            if (IsHypnoLocked(body)) {
                PlaySe(0x17, 1);
            }
        }
    }
}

void AttachHypno::Release(AttachChara* chara, int mode) {
    if (chara == nullptr || chara->GetTeam() < 0) {
        return;
    }
    m_mode1c = mode;
    if (IsNetwork()) {
        chara->PlayEffect(6, m_mode1c, 0);
    }
    HypnoQuestSystem* quest = g_1415681b8;
    if (chara->IsLocal()) {
        if (m_to14 == 0x28) {
            HypnoQuestSystem* system = g_1415681b8;
            if (system != nullptr && system->m_session930->IsActive()) {
                for (int i = 0; i < system->GetCastCount(); i++) {
                    AttachChara* cast = QmlIdToEventCast(i);
                    if (cast != nullptr && cast->GetCharaCode() == 0x28) {
                        cast->m_flags2fc |= 8;
                    }
                }
            }
        }
        int to = m_to14;
        AreaChange* area = quest->m_area908;
        area->SetupFade(chara->GetTeam(), to, nullptr, 1, 2, 2.0f, 2.0f, -1, -1);
        chara->m_flags2f8 &= ~0x4000u;
        m_state20 = &AttachHypno::StateRelease;
    } else {
        Recover(chara, m_mode1c);
        m_state20 = nullptr;
    }
}

void AttachHypno::Recover(AttachChara* chara, int mode) {
    HypnoBody* body = reinterpret_cast<HypnoBody*>(chara->GetBody());
    if (body != nullptr) {
        body->Stop();
    }
    if (!(chara->m_flags2f8 & 0x80000)) {
        return;
    }
    chara->StopAction();
    HypnoHud* hud = GetHud();
    if (hud != nullptr) {
        hud->Hide(chara->GetTeam());
    }
    HypnoMarkers* markers = g_14157f958;
    if (mode == -1) {
        if (markers != nullptr) {
            markers->Hide(chara->GetPlayerIndex());
            if (chara->m_kind2dc == 2) {
                markers->ShowAlly();
            } else {
                markers->ShowEnemy();
            }
        }
        SetPlayer(chara, chara->GetTeam());
    }
    float full = 1.0f;
    chara->m_account40.SetStatus00(full);
    chara->m_account40.SetStatus01(full);
    chara->m_account40.SetStatus02(full);
    chara->m_account40.SetStatus03(full);
    chara->m_account40.SetStatus04(full);
    chara->m_account40.SetStatus05(full);
    chara->m_account40.SetStatus06(full);
    chara->m_account40.SetStatus07(full);
    chara->m_account40.SetStatus08(full);
    chara->m_account40.SetStatus09(full);
    chara->m_account40.SetStatus10(g_141112ee0 < full ? g_141112ee0 : full);
    chara->m_account40.SetStatus11(g_141112ee0 < full ? g_141112ee0 : full);
    chara->SetMode(1);
    if (mode == 1) {
        chara->SetState(0, 1);
    } else {
        chara->ClearState(-1);
    }
    chara->ResetMotion();
    if (GetCurrentStage() == m_to14) {
        chara->Warp(m_to14, 0);
    }
    HypnoBody* self = reinterpret_cast<HypnoBody*>(chara->GetBody());
    if (self != nullptr) {
        switch (self->GetControl()) {
        case 1:
        case 3:
            self->m_camera11a0->Stop();
            chara->SetSkin(chara->m_account40.GetSkin());
            break;
        }
        if (chara->IsLocal()) {
            self->ResetCamera();
        }
        ClearMarks(chara);
        self->ClearLock();
        HypnoBattle* battle = g_1415681c0;
        if (battle != nullptr) {
            for (int i = 0; i < GetPlayerCount(); i++) {
                HypnoBody* other = battle->GetPlayer(i);
                if (other != nullptr && other != self && other->GetLockTarget() == self) {
                    other->ClearLock();
                }
            }
        }
        if (self->m_tracker4d8 != nullptr) {
            self->m_tracker4d8->Detach();
        }
    }
    if (chara->IsLeaving()) {
        chara->SetGuard(chara->IsLocal() ? 0 : 2);
    }
    int restore = 0;
    if (!chara->IsPlayerSide() && chara->IsLocal()) {
        restore = 1;
    }
    if (chara->IsPlayerSide() && chara->IsDown()) {
        restore = 1;
    }
    if (chara->IsPlayerSide()) {
        chara->SetMaster(m_to14);
    }
    if (restore) {
        if (mode == 1) {
            chara->m_life308 = chara->m_lifeSaved3a0;
        } else {
            chara->m_life308 = 0.0f;
        }
    }
    chara->SetTarget(0);
    RestoreParam(chara);
    chara->m_flags2f8 &= ~0x80000u;
    ResetPlayer(chara);
}

void AttachHypno::Hypnotize(AttachChara* chara, int from, int to) {
    HypnoBody* body = reinterpret_cast<HypnoBody*>(chara->GetBody());
    if (body != nullptr) {
        body->Stop();
    }
    if (chara->m_flags2f8 & 0x80000) {
        return;
    }
    HypnoQuestSystem* quest = g_1415681b8;
    chara->m_lifeSaved3a0 = chara->m_life308;
    chara->SetTeamSide(quest->GetSide(GetCurrentStage()));
    if (chara->IsLocal()) {
        return;
    }
    m_from10 = from;
    m_to14 = to;
    if (quest->m_map960 != nullptr) {
        AttachChara* leader = quest->m_map960->GetLeader();
        if (leader != nullptr) {
            if (!(leader->m_flags2f8 & 0x80000)) {
                int stage = m_to14;
                if (GetCurrentStage() == stage) {
                    chara->JoinAlly();
                } else {
                    chara->JoinEnemy();
                }
            } else {
                int leaderIndex = leader->GetPlayerIndex();
                if (chara->GetPlayerIndex() != leaderIndex && !(chara->m_flags2fc & 0x8000)) {
                    chara->JoinEnemy();
                }
            }
        }
    }
    chara->m_life308 = chara->m_lifeMax314;
    chara->SetMode(2);
    HypnoBody* self = reinterpret_cast<HypnoBody*>(chara->GetBody());
    if (self != nullptr) {
        chara->SetGuard(1);
        switch (self->GetControl()) {
        case 1:
        case 3:
            self->m_camera11a0->Stop();
            self->m_camera11a0->Reset();
            if (quest->m_map960 != nullptr) {
                int caster = m_caster08;
                if (caster >= 0 && caster < quest->m_map960->GetCount()) {
                    AttachChara* cast = quest->m_map960->GetCast(caster);
                    if (cast != nullptr) {
                        if (cast->m_skin3fc >= 0) {
                            chara->SetSkin(cast->m_skin3fc);
                        }
                        CopyStatus(chara, cast);
                    }
                }
            }
            break;
        }
    }
    chara->m_flags2f8 |= 0x80000;
    HypnoBody* look = reinterpret_cast<HypnoBody*>(chara->GetBody());
    if (look != nullptr) {
        look->SetFlag(1, 0);
        look->SetCondition(0xf);
        HypnoParam param = look->m_param0b0;
        m_saved0c = (param.m_flags00 >> 5) & 1;
        param.m_flags00 |= 0x20;
        look->m_param0b0 = param;
        look->StartMotion(-1, 1, -1, 0, 0, 0, 0.0f);
    }
    m_state20 = &AttachHypno::StateHypnotized;
    chara->SetTarget(0);
    ClearMarks(chara);
}

namespace {
inline Eva::EmVector Negate(const Eva::EmVector& v) {
    return Eva::EmVector(-v.x, -v.y, -v.z, -v.w);
}
}  // namespace

void AttachHypno::Pose(AttachChara* chara) {
    HypnoBody* body = reinterpret_cast<HypnoBody*>(chara->GetBody());
    if (body == nullptr) {
        return;
    }
    HypnoMotion* motion = &body->m_motion90;
    int pose = g_14110bf40[motion->GetSide() & 1];
    HypnoBattle* battle = g_1415681c0;
    Eva::EmVector dir = Negate(Eva::EmMathConst::vY);
    Eva::EmVector pos = Eva::EmMathConst::vZero;
    if (battle != nullptr) {
        HypnoBody* player = battle->GetPlayer(battle->m_local7c.GetIndex());
        if (player != nullptr) {
            float pitch = motion->GetAngle() * 3.1415927f;
            dir.x = cosf(pitch);
            dir.z = -sinf(pitch);
            dir.y = cosf(pitch);
            float yaw = motion->GetAngle() * 3.1415927f;
            dir.x *= cosf(yaw);
            dir.y *= sinf(yaw);
            pos = (Negate(dir) * Eva::EmVector(2.0f, 2.0f, 2.0f, 2.0f)) * player->GetPos();
        }
    }
    chara->SetPose(3, pose, &pos, &dir);
}

void AttachHypno::ClearMarks(AttachChara* chara) {
    if (chara == nullptr) {
        return;
    }
    HypnoBody* body = reinterpret_cast<HypnoBody*>(chara->GetBody());
    if (body == nullptr) {
        return;
    }
    HypnoAura* aura = body->m_aura11a8;
    if (aura != nullptr) {
        for (int i = 0; i < 13; i++) {
            int value = 0;
            aura->Set(i, 0, &value, -1);
        }
        aura->Apply();
    }
    if (body->m_flags68 & 4) {
        body->m_flags68 &= ~4u;
    }
    if (body->m_flags68 & 0x10) {
        body->m_flags68 &= ~0x10u;
    }
    if (body->m_flags68 & 8) {
        body->m_flags68 &= ~8u;
    }
    if (body->m_flags68 & 2) {
        body->m_flags68 &= ~2u;
    }
    if (body->m_flags68 & 1) {
        body->m_flags68 &= ~1u;
    }
    if (body->m_flags68 & 0x20) {
        body->m_flags68 &= ~0x20u;
    }
    HypnoHud* hud = GetHud();
    if (hud != nullptr) {
        hud->Refresh(hud->FindSlot(body));
    }
}

void AttachHypno::vf05(AttachChara* chara, int kind, int value, int extra) {
    switch (static_cast<unsigned int>(kind)) {
    case 0:
        m_caster08 = value;
        break;
    case 1:
        if (chara != nullptr) {
            m_to14 = extra;
            m_from10 = value;
            m_player18 = -1;
            if (chara->GetTeam() >= 0) {
                HypnoMarkers* markers = g_14157f958;
                markers->Show(chara->GetPlayerIndex());
                HypnoQuestSystem* quest = g_1415681b8;
                HypnoBattle* battle = g_1415681c0;
                if (chara->IsLocal()) {
                    m_to14 = battle->m_stage6f20;
                    int from = m_from10;
                    AreaChange* area = quest->m_area908;
                    area->SetupFade(chara->GetTeam(), from, g_1414c1bb0, 1, 3, 2.0f, 2.0f, 0x3b, 0x125);
                    if (IsNetwork()) {
                        chara->PlayEffect(5, m_from10, m_to14);
                    }
                    chara->m_flags2f8 |= 0x4000;
                    Hypnotize(chara, m_from10, m_to14);
                    m_state20 = &AttachHypno::StateEnter;
                } else if (!chara->IsLeaving()) {
                    if (IsNetwork()) {
                        chara->PlayEffect(5, m_from10, m_to14);
                    } else {
                        Hypnotize(chara, m_from10, m_to14);
                    }
                }
            }
        }
        break;
    case 2:
        Release(chara, value);
        break;
    case 3:
        Hypnotize(chara, value, extra);
        break;
    case 4:
        Recover(chara, value);
        break;
    case 5:
        if (chara != nullptr) {
            Recover(chara, value);
            RestoreParam(chara);
            HypnoBody* body = reinterpret_cast<HypnoBody*>(chara->GetBody());
            if (body != nullptr) {
                HypnoSoundList* list = g_14157f980;
                g_141568368->Stop(body->m_sound9e0, -1, -1);
                list->Remove(body->m_sound9e0);
                if (body->m_ridea00 != nullptr) {
                    body->m_ridea00->Set(1, 1);
                }
                if ((body->m_ridea00->m_state0c >= 0 || (body->m_param0b0.m_flags00 & 0x10)) &&
                    !(body->m_flags68 & 1)) {
                    body->m_ridea00->Clear();
                }
                body->ResetBody(0);
            }
            if (chara->IsLocal() && g_14157f168 != nullptr) {
                HypnoView* view = g_14157f168->GetView(0);
                if (view != nullptr) {
                    view->Reset(0);
                }
            }
        }
        break;
    case 6:
        Pose(chara);
        break;
    case 7:
        SetPlayer(chara, value);
        break;
    case 8:
        ResetPlayer(chara);
        break;
    }
}

void AttachHypno::vf02(AttachChara* chara, float delta) {
    HypnoBody* body = reinterpret_cast<HypnoBody*>(chara->GetBody());
    if (body != nullptr && (body->m_kind4b8 == 0x30 || (chara->m_flags2f8 & 0x80000)) && chara->IsSpawned()) {
        HypnoBody* self = reinterpret_cast<HypnoBody*>(chara->GetBody());
        if (self != nullptr) {
            HypnoBody* holder = self->m_holder1e30;
            if (holder != nullptr) {
                HypnoCast* cast = FindPlayerCast(holder);
                if (cast != nullptr && cast->m_away358 == 0) {
                    m_player18 = holder->m_index44;
                }
            }
        }
    }
    if (m_state20 != nullptr) {
        (this->*m_state20)(chara, delta);
    }
}

void AttachHypno::SetPlayer(AttachChara* chara, int player) {
    HypnoBattle* battle = g_1415681c0;
    if (battle != nullptr && player >= 0) {
        HypnoBody* body = battle->GetPlayer(player);
        if (body != nullptr) {
            HypnoCast* cast = FindPlayerCast(body);
            if (cast != nullptr && cast->m_away358 == 0) {
                m_player18 = player;
            }
        }
    }
}

namespace {
// GUESS: the status setters skip negative values; the last two clamp.
inline float ClampStatus(float value) {
    float low = value > 0.0f ? value : 0.0f;
    return low < g_141112ee0 ? low : g_141112ee0;
}
}  // namespace

#define HYPNO_COPY(get, set)                         \
    if (src.get() >= 0.0f) {                         \
        float value = src.get();                     \
        if (value >= 0.0f) {                         \
            chara->m_account40.set(value);                          \
        }                                            \
    }
#define HYPNO_COPY_CLAMP(get, set)                   \
    if (src.get() >= 0.0f) {                         \
        float value = src.get();                     \
        if (value >= 0.0f) {                         \
            chara->m_account40.set(ClampStatus(value));             \
        }                                            \
    }

void AttachHypno::CopyStatus(AttachChara* chara, AttachChara* caster) {
    AttachAccount& src = caster->m_account40;
    HYPNO_COPY(GetStatus00, SetStatus00)
    HYPNO_COPY(GetStatus01, SetStatus01)
    HYPNO_COPY(GetStatus02, SetStatus02)
    HYPNO_COPY(GetStatus03, SetStatus03)
    HYPNO_COPY(GetStatus04, SetStatus04)
    HYPNO_COPY(GetStatus05, SetStatus05)
    HYPNO_COPY(GetStatus06, SetStatus06)
    HYPNO_COPY(GetStatus07, SetStatus07)
    HYPNO_COPY(GetStatus08, SetStatus08)
    HYPNO_COPY(GetStatus09, SetStatus09)
    HYPNO_COPY_CLAMP(GetStatus10, SetStatus10)
    HYPNO_COPY_CLAMP(GetStatus11, SetStatus11)
}

#undef HYPNO_COPY
#undef HYPNO_COPY_CLAMP

void AttachHypno::StateRelease(AttachChara* chara, float delta) {
    HypnoBattle* battle = g_1415681c0;
    if (m_to14 != battle->m_stage6f20 || battle->m_loading6f28 != 0) {
        return;
    }
    Recover(chara, m_mode1c);
    chara->m_flags2f8 &= ~0x80000u;
    HypnoBody* body = reinterpret_cast<HypnoBody*>(chara->GetBody());
    if (body != nullptr) {
        if ((body->m_param0b0.m_flags00 & 0x10) && body->GetPhase() == 0xc) {
            body->SetFlag(1, 0);
        }
        if (!body->IsVisible()) {
            body->SetVisible(1);
        }
    }
    if (IsNetwork()) {
        chara->PlayEffect(7, m_mode1c, 0);
    }
    m_state20 = nullptr;
}

void AttachHypno::StateWait(AttachChara* chara, float delta) {
    if (chara == nullptr || !chara->IsActionDone()) {
        return;
    }
    HypnoBody* body = reinterpret_cast<HypnoBody*>(chara->GetBody());
    if (body == nullptr || body->m_state15c0 == 0xf) {
        m_state20 = nullptr;
        if (chara->m_flags2f8 & 0x4000) {
            Release(chara, -1);
        }
    }
}

void AttachHypno::StateEnter(AttachChara* chara, float delta) {
    HypnoBattle* battle = g_1415681c0;
    if (m_from10 != battle->m_stage6f20 || battle->m_loading6f28 != 0) {
        return;
    }
    chara->m_flags2f8 |= 0x80000;
    if (IsNetwork()) {
        chara->PlayEffect(5, m_from10, m_to14);
    }
    HypnoBody* body = reinterpret_cast<HypnoBody*>(chara->GetBody());
    if (body != nullptr) {
        chara->SetGuard(0);
        body->Stop();
    }
    ClearMarks(chara);
    m_state20 = &AttachHypno::StateWait;
}

void AttachHypno::StateHypnotized(AttachChara* chara, float delta) {
    if (!chara->IsActionDone()) {
        return;
    }
    HypnoBody* body = reinterpret_cast<HypnoBody*>(chara->GetBody());
    if (body == nullptr || body->m_state15c0 == 0xf) {
        m_state20 = nullptr;
        if (!chara->IsLeaving()) {
            Release(chara, 1);
        }
    }
}

}  // namespace Attach
}  // namespace Quest
}  // namespace Game
}  // namespace XG
