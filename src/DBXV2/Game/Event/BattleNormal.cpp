#include "XG/Heap.h"
#include "XG/HeapManager.h"
#include "Game/Event/BattleNormal.h"
#include "Game/System/UserLog.h"
#include "Game/Common/FrameTiming.h"
#include "Game/Menu/BattleSpecManager.h"

namespace XG {
namespace Game {
namespace Event {

struct ModeState {
    unsigned char unk00[0x10];
    unsigned char quest10[4];  // 0x10 quest progress object
    int mode;                  // 0x14
};

// GUESS: a fade timer embedded at +0x58 of the battle system.
struct BnFadeTimer {
    unsigned char unk00[0x24];
};

struct BnSlotSelect {
    unsigned char unk00[4];
};

// GUESS: a battle player object; slot 62 is the only virtual used here.
class BnPlayerSlot {
public:
    virtual void vf00(); virtual void vf01(); virtual void vf02(); virtual void vf03();
    virtual void vf04(); virtual void vf05(); virtual void vf06(); virtual void vf07();
    virtual void vf08(); virtual void vf09(); virtual void vf10(); virtual void vf11();
    virtual void vf12(); virtual void vf13(); virtual void vf14(); virtual void vf15();
    virtual void vf16(); virtual void vf17(); virtual void vf18(); virtual void vf19();
    virtual void vf20(); virtual void vf21(); virtual void vf22(); virtual void vf23();
    virtual void vf24(); virtual void vf25(); virtual void vf26(); virtual void vf27();
    virtual void vf28(); virtual void vf29(); virtual void vf30(); virtual void vf31();
    virtual void vf32(); virtual void vf33(); virtual void vf34(); virtual void vf35();
    virtual void vf36(); virtual void vf37(); virtual void vf38(); virtual void vf39();
    virtual void vf40(); virtual void vf41(); virtual void vf42(); virtual void vf43();
    virtual void vf44(); virtual void vf45(); virtual void vf46(); virtual void vf47();
    virtual void vf48(); virtual void vf49(); virtual void vf50(); virtual void vf51();
    virtual void vf52(); virtual void vf53(); virtual void vf54(); virtual void vf55();
    virtual void vf56(); virtual void vf57(); virtual void vf58(); virtual void vf59();
    virtual void vf60(); virtual void vf61();
    virtual int vf62();

    unsigned char unk08[0xbc - 0x08];
    unsigned int label;  // 0xbc
    unsigned char unkc0[0x15c0 - 0xc0];
    int state15c0;       // 0x15c0
    unsigned char unk15c4[0x27c4 - 0x15c4];
    int unk27c4;         // 0x27c4
};

// GUESS: the per-player battle settings, 0x1f0 bytes each.
struct BnPlayerInfo {
    int team;  // 0x00
    unsigned char unk04[0x1f0 - 4];
};

struct BnStageInfo {
    unsigned char unk00[0x928];
    unsigned int stage928;  // 0x928
};

struct BnSceneCamera {
    unsigned char unk00[4];
};

struct BnBattleScene {
    unsigned char unk00[0x1ba70];
    BnSceneCamera camera1ba70;  // 0x1ba70
};

struct BnBattleSystem {
    unsigned char unk00[0x24];
    unsigned int flags24;         // 0x24
    unsigned char unk28[0x58 - 0x28];
    BnFadeTimer fade58;           // 0x58
    BnSlotSelect select7c;        // 0x7c
    unsigned char unk80[4];
    float fadeTime84;             // 0x84
    unsigned char unk88[0xf8 - 0x88];
    BnPlayerInfo players0f8[14];  // 0xf8
    unsigned char unk1c18[0x3a58 - 0x1c18];
    BnPlayerSlot* slots3a58[14];  // 0x3a58
    unsigned char unk3ac8[0x4a58 - 0x3ac8];
    BnBattleScene* scene4a58;     // 0x4a58
    unsigned char unk4a60[8];
    BnStageInfo* stage4a68;       // 0x4a68
    unsigned char unk4a70[0x6f28 - 0x4a70];
    int unk6f28;                  // 0x6f28

    BnPlayerSlot* GetSlot(int index) const {
        if (static_cast<unsigned int>(index) < 14) {
            return slots3a58[index];
        }
        return nullptr;
    }
};

struct BnMatchManager {
    unsigned char unk00[0xa0];
    int lobbyState0a0;         // 0xa0
    int memberIndex0a4;        // 0xa4
    unsigned char unka8[0xc8 - 0xa8];
    unsigned __int64 flagsc8;  // 0xc8
    unsigned char unkd0[0x928 - 0xd0];
    void* members928;          // 0x928

    bool IsPending() const { return (static_cast<unsigned int>(flagsc8) >> 1) & 1; }
    bool IsOnline() const { return (flagsc8 >> 31) & 1; }
};

// GUESS: the object returned by sub_14076ac50.
class BnHudMovie {
public:
    virtual int vf00();
    virtual void vf01(); virtual void vf02(); virtual void vf03(); virtual void vf04();
    virtual void vf05(); virtual void vf06(); virtual void vf07(); virtual void vf08();
    virtual void vf09(); virtual void vf10(); virtual void vf11(); virtual void vf12();
    virtual void vf13(); virtual void vf14(); virtual void vf15(); virtual void vf16();
    virtual void vf17(); virtual void vf18(); virtual void vf19(); virtual void vf20();
    virtual void vf21(); virtual void vf22(); virtual void vf23(); virtual void vf24();
    virtual void vf25(); virtual void vf26(); virtual void vf27(); virtual void vf28();
    virtual void vf29(); virtual void vf30(); virtual void vf31(); virtual void vf32();
    virtual void vf33(); virtual void vf34(); virtual void vf35(); virtual void vf36();
    virtual void vf37(); virtual void vf38(); virtual void vf39(); virtual void vf40();
    virtual void vf41(); virtual void vf42(); virtual void vf43(); virtual void vf44();
    virtual void vf45(); virtual void vf46(); virtual void vf47(); virtual void vf48();
    virtual void vf49(); virtual void vf50(); virtual void vf51();
    virtual int vf52();
    virtual void vf53(); virtual void vf54(); virtual void vf55(); virtual void vf56();
    virtual void vf57(); virtual void vf58(); virtual void vf59(); virtual void vf60();
    virtual void vf61(); virtual void vf62(); virtual void vf63(); virtual void vf64();
    virtual void vf65(); virtual void vf66(); virtual void vf67(); virtual void vf68();
    virtual int vf69(int arg);
    virtual void vf70(int arg, float value);
};

// GUESS: the objects returned by sub_1402d6fc0 and sub_14078c720.
class BnNotifier {
public:
    virtual void vf00(); virtual void vf01(); virtual void vf02(); virtual void vf03();
    virtual void vf04();
    virtual int vf05();
    virtual void vf06(); virtual void vf07(); virtual void vf08(); virtual void vf09();
    virtual void vf10(); virtual void vf11(); virtual void vf12();
    virtual void vf13();
};

struct BnSaveRoot {
    unsigned char unk00[0x6530];
    void* data6530;  // 0x6530
    void* GetData() const { return data6530; }
};

// Scoped save-data reference (sub_1406a3b90 / sub_1406a3f20).
void sub_1406a3b90();
void sub_1406a3f20();
namespace {
struct BnSaveReference {
    BnSaveReference() { sub_1406a3b90(); }
    ~BnSaveReference() { sub_1406a3f20(); }
};
}  // namespace

extern void* g_141568310;
extern ModeState* g_14157f2b8;
extern BnMatchManager* g_1415681b8;
extern void* g_141568230;
extern BnBattleSystem* g_1415681c0;
extern void* g_141568188;
extern void* g_14157f0b0;
extern void* g_141581a78;
extern BnSaveRoot* g_14158d110;
extern void* g_14157f168;
extern void* g_14157f5b8;

// GUESS: a global listener notified when a battle event is created.
class BnEventListener {
public:
    virtual void vf00();
    virtual void OnCreate();
};
extern BnEventListener* g_1415819b8;

void* sub_140828ce0(void* mgr);
unsigned int shared_vfunc_1402DA3A0(void* obj);
int sub_14080f110(BnMatchManager* mgr);
int sub_140813160(BnMatchManager* mgr);
int sub_1402c50e0(void* mgr);
int sub_140813120(BnMatchManager* mgr);
int sub_140810f50(BnMatchManager* mgr);
void sub_140812590(BnMatchManager* mgr, unsigned int flag, int arg);
void sub_14080d340(BnMatchManager* mgr);
void sub_140390f70();
int sub_1403909f0(BattleNormal* self);
int sub_140390bd0(BattleNormal* self, float dt);
void sub_140396520(BattleNormal* self, float dt);
float sub_14017aaa0(BnFadeTimer* timer);
void sub_14017ab10(BnFadeTimer* timer, float time);
void sub_14017ab70(BnFadeTimer* timer, float time);
void sub_14017c490(BattleNormalOwnedPoly* obj);
int sub_14017c480(BattleNormalOwnedPoly* obj);
int sub_14076b3f0();
BnHudMovie* sub_14076ac50();
int sub_14078cc40();
BnNotifier* sub_14078c720();
BnNotifier* sub_1402d6fc0();
int sub_1401fda40(void* obj);
void sub_140224240(void* obj, void* data);
// ICF entries: 0x14001f590 returns zero and 0x14001f580 is an empty body.
extern "C" int sub_14001f590(...);
extern "C" void sub_14001f580(...);
void sub_140278520(void* training);
void sub_1402787a0(void* training);
int sub_140092960(void* quest);
unsigned int sub_1400433e0(void* quest);
void sub_140092370(void* obj);
int sub_14057fef0(Menu::MatchingDialog* dialog);
void sub_14057fa80(Menu::MatchingDialog* dialog);
void sub_14057fb70(Menu::MatchingDialog* dialog, int id, int a, int b);
void sub_1402c7560(Menu::MatchingDialog* dialog, int id, int a);
void sub_1402c52e0(void* fade, unsigned int* color);
int sub_1402c50a0(void* fade);
int sub_14017aae0(void* fade);
int sub_1400431e0(void* fade);
void sub_14017ab20(void* fade, int id);
void sub_1402c52f0(void* fade, float time);
void sub_1402c5340(void* fade);
int sub_140092050(BnSlotSelect* select);
void sub_140850460(void* obj);
void sub_140153e00(BnBattleSystem* sys);
// GUESS: the global edit/customize system (g_141568310); GetSaveData is the
// folded `this + 8` getter shared with EditCharacter/TitleMenu.
struct BnSaveData {
    void Func834F50(unsigned int stage);  // sub_140834f50
    // Inline accessor boundary (same object and call shape as
    // EditCharacter::Start): retail sets up the argument before the receiver.
    void SetStage(unsigned int stage) { Func834F50(stage); }  // GUESS name
};
struct BnGameSystem {
    BnSaveData* GetSaveData();  // shared_vfunc_14004B9B0
};
int sub_1401fdb60();
int sub_1401fdb30(void* obj);
int sub_140155dd0(BnBattleSystem* sys);
int sub_1400cf790(BnPlayerSlot* player);
void sub_1401b4240(BnBattleScene* scene, int mode);
void sub_1401565c0(BnBattleSystem* sys);
void sub_1400d9990(BnPlayerSlot* player, int arg);
void sub_1401e0a00(BnSceneCamera* camera);
void sub_1400d6f70(BnPlayerSlot* player);
int sub_1400b9500(void* obj);
void sub_1402d1040(void* obj, int enable, int mask, int arg);
int sub_140817920();
BattleNormalOwnedPoly* sub_14017c590();
void sub_140667ad0(BattleNormalOwnedPoly* load);
struct BnMemberInfo {
    unsigned char unk00[0x110];
    int unk110;  // 0x110
};
BnMemberInfo* sub_140808d10(void* members, int state, int index);
int sub_140155f70(BnBattleSystem* sys);
void sub_1404e0910(BattleNormalOwnedPoly* obj, int mode);
void sub_140155400(BnBattleSystem* sys, int mode);
void sub_14017ab00(BnFadeTimer* timer, float time);
void* sub_1402da3b0();
void sub_1402da4f0(void* obj, int arg);

// GUESS: the online check that every caller performs as a one-case switch.
inline bool IsOnlineMode() {
    switch (g_14157f2b8->mode) {
    case 1:
        return true;
    default:
        return false;
    }
}

inline BattleNormal::BattleNormal()
    : m_unk0c(0),
      m_unk10(0),
      m_unk18(nullptr),
      m_unk20(nullptr),
      m_unk28(nullptr),
      m_unk30(nullptr),
      m_unk38(nullptr),
      m_unk40(nullptr),
      m_unk48(0.0f),
      m_unk4c(0),
      m_unk50(0),
      m_unk54(0),
      m_unk58(0.0f),
      m_unk5c(0),
      m_unk60(0),
      m_unk64(1),
      m_unk68(1),
      m_unk6c(0),
      m_unk70(0),
      m_unk74(0x2b),
      m_unk78(0),
      m_unk7c(0),
      m_unk80(-1),
      m_unk84(0),
      m_unk88(-1),
      m_unk90(nullptr),
      m_unk98(nullptr),
      m_unka0(0),
      m_unka4(-1),
      m_unka8(-1),
      m_unkac(-1),
      m_unkb0(nullptr),
      m_unkb8(nullptr),
      m_unkc0(nullptr),
      m_unkc8(nullptr),
      m_unkd0(nullptr),
      m_unkd8(nullptr),
      m_unke0(nullptr),
      m_unke8(nullptr) {
    m_unk08 = 2;
    sub_1402da4f0(sub_1402da3b0(), 0);
    m_unk64 = 0;
    if (g_1415819b8) {
        g_1415819b8->OnCreate();
    }
}

BattleEventBase* BattleNormal::Create(int mode) {
    BattleNormal* event = XG_NEW BattleNormal();
    if (mode == 2) {
        event->m_unk08 &= ~2u;
    }
    return event;
}

BattleNormal::~BattleNormal() {
    unsigned int label = 0;
    if (sub_140828ce0(g_141568310)) {
        label = shared_vfunc_1402DA3A0(sub_140828ce0(g_141568310));
    }
    System::UserLog::Send(0xe, 0x21, label, 0);
    Common::SetFrameDeltaScale(1.0f);

    if (m_unk18) {
        delete m_unk18;
        m_unk18 = nullptr;
    }
    if (m_unk20) {
        delete m_unk20;
        m_unk20 = nullptr;
    }
    if (m_unk28) {
        delete m_unk28;
        m_unk28 = nullptr;
    }
    if (m_unk30) {
        delete m_unk30;
        m_unk30 = nullptr;
    }
    if (m_unk38) {
        delete m_unk38;
        m_unk38 = nullptr;
    }
    if (m_unk40) {
        delete m_unk40;
        m_unk40 = nullptr;
    }
    if (m_unk90) {
        delete m_unk90;
        m_unk90 = nullptr;
    }
    if (m_unke0) {
        delete m_unke0;
        m_unke0 = nullptr;
    }
    if (m_unke8) {
        delete m_unke8;
        m_unke8 = nullptr;
    }
}

int BattleNormal::vf05() {
    switch (m_unk10) {
    case 3:
    case 4:
        return 0x18;
    case 5:
        break;
    default:
        return 0x17;
    }
    return 0x18;
}

int BattleNormal::vf08(int* team) {
    int counts[3] = {};
    BnBattleSystem* sys = g_1415681c0;
    for (int i = 0; i < 14; ++i) {
        BnPlayerSlot* player = sys->GetSlot(i);
        if (!player || sub_1400cf790(player) == 1) {
            continue;
        }
        if (player->vf62() && player->state15c0 != 0x10) {
            continue;
        }
        int t = sys->players0f8[i].team;
        if (static_cast<unsigned int>(t) <= 2) {
            ++counts[t];
        }
    }
    if (counts[0] > 1) {
        return 0;
    }
    int teams = 0;
    for (int i = 0; i < 3; ++i) {
        if (counts[i] > 0) {
            ++teams;
        }
    }
    if (teams > 1) {
        return 0;
    }
    for (int i = 0; i < 3; ++i) {
        if (counts[i] > 0) {
            *team = i;
            return 1;
        }
    }
    return 1;
}

void BattleNormal::vf11() {
    if (IsOnlineMode() && sub_140813120(g_1415681b8)) {
        m_unk0c = 1;
        return;
    }
    vf13();
}

void BattleNormal::vf13() { m_unk0c = 2; }

void BattleNormal::vf14() { vf15(); }

void BattleNormal::vf15() { m_unk0c = 3; }

void BattleNormal::vf16() {
    void* training = g_141568188;
    if (training) {
        sub_140278520(training);
        ModeState* state = g_14157f2b8;
        if (sub_140092960(state->quest10) || sub_1400433e0(state->quest10)) {
            sub_1402787a0(training);
        }
    }
    vf17();
}

void BattleNormal::vf19() {
    m_unk0c = 5;
    if (m_unk18) {
        delete m_unk18;
        m_unk18 = nullptr;
    }
    BnBattleSystem* sys = g_1415681c0;
    int mode = 3;
    sys->flags24 |= 0x20;
    sub_1401b4240(sys->scene4a58, mode);
    switch (g_14157f2b8->mode) {
    case 0:
        if (m_unk08 & 2) {
            m_unk18 = sub_14017c590();
        }
        if (m_unk20) {
            sub_140667ad0(m_unk20);
        }
        break;
    case 1: {
        BnMatchManager* mm = g_1415681b8;
        unsigned int color = 0xff000000;
        if (sub_140817920()) {
            m_unk18 = sub_14017c590();
            if (m_unk20) {
                sub_140667ad0(m_unk20);
            }
        } else {
            int state = mm->lobbyState0a0;
            if (state < 0x13 && state == 0) {
                BnMemberInfo* member = sub_140808d10(mm->members928, state, mm->memberIndex0a4);
                if (member && member->unk110 == 0) {
                    color = 0xffffffff;
                }
            }
            void* fade = g_141568230;
            sub_14017ab20(fade, 0x2a);
            unsigned int fadeColor = color;
            sub_1402c52e0(fade, &fadeColor);
            sub_1402c52f0(fade, 1.0f);
            sub_1402c5340(fade);
        }
        g_1415681c0->unk6f28 = 0;
        break;
    }
    }
    if (m_unk38) {
        sub_1404e0910(m_unk38, sub_140155f70(sys) ? 0x13 : mode);
    }
    if (m_unk18) {
        sub_140155400(sys, g_14157f2b8->mode);
    }
    sub_14017ab00(&sys->fade58, sys->fadeTime84);
    if (!m_unk64) {
        sub_1402da4f0(sub_1402da3b0(), 1);
    }
    m_unk64 = 1;
}

void BattleNormal::vf21() {
    m_unk0c = 6;
    SetFadeTime(0.0f);
    if (m_unk18) {
        delete m_unk18;
        m_unk18 = nullptr;
    }
    sub_140850460(sub_140828ce0(g_141568310));
    sub_14017ab20(g_141568230, 0x2a);
    if (g_1415681c0) {
        sub_140153e00(g_1415681c0);
    }
    unsigned int stage = g_1415681c0->stage4a68->stage928;
    static_cast<BnGameSystem*>(g_141568310)->GetSaveData()->SetStage(stage);
    System::UserLog::Send(10, 6, stage, 1);
    if (sub_1401fda40(g_14157f0b0)) {
        System::UserLog::Send(0xe, 0x20, shared_vfunc_1402DA3A0(sub_140828ce0(g_141568310)), 0);
    }
    System::UserLog::Send(0xd, 2, 0, 0);
    if (sub_1401fdb60() && !sub_1401fdb30(g_14157f0b0) && !sub_140155dd0(g_1415681c0)) {
        sub_14001f580(1);
    }
}

void BattleNormal::vf23() {
    if (!IsOnlineMode()) {
        if (sub_1401fda40(g_14157f0b0)) {
            if (sub_14078cc40() && sub_14078c720()->vf05()) {
                BnSaveReference ref;
                sub_140224240(g_141581a78, g_14158d110->GetData());
            }
            if (sub_14076b3f0()) {
                if (!sub_14076ac50()->vf00() && !sub_14076ac50()->vf52()) {
                    sub_14001f580();
                }
                sub_14076ac50()->vf70(1, 1.0f);
            }
        }
    }
    m_unk0c = 7;
}

void BattleNormal::vf24() {
    if (!sub_14076b3f0() || sub_14076ac50()->vf69(1)) {
        vf25();
    }
}

inline float BattleNormal::GetFadeTime() const {
    float time = 0.0f;
    if (BnFadeTimer* timer = &g_1415681c0->fade58) {
        time = sub_14017aaa0(timer);
    }
    return time;
}

inline void BattleNormal::SetFadeTime(float time) {
    if (BnFadeTimer* timer = &g_1415681c0->fade58) {
        m_unk48 = time;
        sub_14017ab10(timer, time);
    }
    if (BnFadeTimer* timer = &g_1415681c0->fade58) {
        sub_14017ab70(timer, time);
    }
}

void BattleNormal::vf27() {
    m_unk0c = 10;
    if (m_unk18) {
        delete m_unk18;
        m_unk18 = nullptr;
    }
    BattleNormal::vf04();
    SetFadeTime(0.0f);
    ++m_unk50;
}

void BattleNormal::vf28(float dt) {
    if (GetFadeTime() > 0.0f) {
        vf01();
        return;
    }
    SetFadeTime(GetFadeTime() + dt);
}

void BattleNormal::vf31() { m_unk0c = 0xb; }

void BattleNormal::vf32(float dt) {
    if (m_unk18) {
        sub_14017c490(m_unk18);
        if (!sub_14017c480(m_unk18)) {
            return;
        }
    }
    BnMatchManager* mm = g_1415681b8;
    if (!sub_140810f50(mm) || sub_140390bd0(this, dt)) {
        return;
    }
    if (IsOnlineMode()) {
        BnMatchManager* mm2 = g_1415681b8;
        if (mm2->IsOnline()) {
            if (m_unke0) {
                delete m_unke0;
                m_unke0 = nullptr;
                if (sub_1403909f0(this)) {
                    return;
                }
                sub_140812590(mm2, 0x80000000, 0);
            } else {
                sub_1403909f0(this);
                return;
            }
        }
    }
    sub_140396520(this, dt);
    if (mm->IsPending()) {
        vf33();
    }
}

void BattleNormal::vf33() {
    m_unk0c = 0xc;
    sub_140390f70();
}

void BattleNormal::vf34() {
    if (IsOnlineMode() && g_1415681b8) {
        sub_14080d340(g_1415681b8);
    }
    if (sub_14001f590() != 6) {
        if (!m_unk5c) {
            sub_1402d6fc0()->vf13();
            m_unk5c = 1;
            return;
        }
        if (sub_1402d6fc0()->vf05()) {
            return;
        }
        m_unk5c = 0;
    }
    BnBattleSystem* sys = g_1415681c0;
    if (BnPlayerSlot* player = sys->GetSlot(sub_140092050(&sys->select7c))) {
        System::UserLog::Send(10, 7, player->label, 1);
    }
    unsigned int label = shared_vfunc_1402DA3A0(sub_140828ce0(g_141568310));
    System::UserLog::Send(0xe, 0x21, label, 0);
    System::UserLog::Send(10, 1, label, m_unk88);
    System::UserLog::Send(0xd, 3, 0, 0);
    m_unk08 &= ~1u;
    m_unk10 = 1;
}

void BattleNormal::vf35() {
    void* fade = g_141568230;
    unsigned int color = 0xff000000;
    if (IsOnlineMode()) {
        color = 0xffffffff;
    }
    sub_1402c52e0(fade, &color);
    if (!sub_1402c50a0(fade)) {
        m_unk70 = sub_14017aae0(fade);
        m_unk74 = sub_1400431e0(fade);
        sub_14017ab20(fade, 0x2a);
        sub_1402c52f0(fade, 30.0f);
        sub_1402c5340(fade);
        m_unk6c = 1;
    }
    m_unk0c = 0xf;
}

void BattleNormal::vf37() {
    BnBattleSystem* sys = g_1415681c0;
    if (sub_1401fdb60() && !sub_1401fdb30(g_14157f0b0)) {
        sub_14001f580();
    }
    if (m_unk18) {
        delete m_unk18;
        m_unk18 = nullptr;
    }
    sub_1401565c0(sys);
    sub_1401b4240(sys->scene4a58, 3);
    for (int i = 0; i < 14; ++i) {
        if (BnPlayerSlot* player = sys->GetSlot(i)) {
            sub_1400d9990(player, 0);
            player->unk27c4 = 0;
        }
    }
    if (BnPlayerSlot* player = sys->GetSlot(sub_140092050(&sys->select7c))) {
        sub_1401e0a00(&sys->scene4a58->camera1ba70);
        sub_1400d6f70(player);
        void* hud = g_14157f5b8;
        if (sub_1400b9500(g_14157f168)) {
            sub_1402d1040(hud, 1, ~0x20000, 0);
        } else {
            sub_1402d1040(hud, 0, -1, 0);
        }
    }
    System::UserLog::Send(0xe, 0x21, shared_vfunc_1402DA3A0(sub_140828ce0(g_141568310)), 0);
    m_unk0c = 0xd;
}

void BattleNormal::vf38(float) {
    if (sub_14001f590() != 6) {
        if (!m_unk5c) {
            sub_1402d6fc0()->vf13();
            m_unk5c = 1;
            return;
        }
        if (sub_1402d6fc0()->vf05()) {
            return;
        }
        m_unk5c = 0;
    }
    if (!m_unk40) {
        m_unk40 = XG_NEW Menu::MatchingDialog();
    }
    if (m_unk40) {
        sub_14057fb70(m_unk40, 0x41, 0, 0);
        sub_1402c7560(m_unk40, 0x17, 1);
    }
    m_unk58 = 0.0f;
    m_unk0c = 0xe;
}

void BattleNormal::vf39(float dt) {
    m_unk58 += dt;
    if (!m_unk40) {
        m_unk08 &= ~1u;
        m_unk10 = 7;
        sub_140092370(Menu::BattleSpecManager::GetInstancePtr()->GetSession());
        return;
    }
    if (m_unk58 > 6.0f && !sub_14057fef0(m_unk40)) {
        sub_14057fa80(m_unk40);
    }
}

void BattleNormal::vf12() {
    switch (g_14157f2b8->mode) {
    case 1:
        if (!sub_14080f110(g_1415681b8)) {
            return;
        }
        break;
    default:
        break;
    }
    vf13();
}

void BattleNormal::vf10() {
    switch (g_14157f2b8->mode) {
    case 1:
        if (!sub_140813160(g_1415681b8)) {
            return;
        }
        break;
    default:
        break;
    }
    vf11();
}

void BattleNormal::vf36() {
    if (!m_unk6c || sub_1402c50e0(g_141568230)) {
        m_unk08 &= ~1u;
        m_unk10 = 1;
    }
}

}  // namespace Event
}  // namespace Game
}  // namespace XG
