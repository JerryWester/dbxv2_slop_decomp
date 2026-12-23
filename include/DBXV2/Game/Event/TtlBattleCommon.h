#pragma once
#include <deque>
#include <vector>
#include "Game/Battle/INetworkEvent.h"
#include "Game/Battle/TtlHudCommandSkip.h"
#include "Game/Common/Procedure/Single.h"
#include "Game/Common/TtlFigureAction.h"
#include "Game/TtlSystemLogicRandom.h"
#include "Game/Vfx/Manager.h"
#include "Job/Helper.h"

// Views of the figure battle ("TTL") that its phases share. The names of the
// HUD classes and of the sync units come from the RTTI, all others are guesses.
namespace XG {
namespace Game {
class TtlMessageData;
namespace Common {
class CmnCharaResource;
class CharaAnimation;
}

namespace Battle {
class Mob;

// Objects of the HUD, all of them inside the battle scene.
class TtlHudTimer {
public:
    void Func894C60(int unk0);  // 0x140894c60
    void Func894DA0(int unk0);  // 0x140894da0
    void Func894F80(int unk0);  // 0x140894f80
};

class TtlHudWindow {
public:
    void Close(int unk0);           // 0x140896ae0
    void Open(int text, int unk0);  // 0x140896c60
    int IsOpen() const { return m_open; }

private:
    void* m_unk00[3];
    int m_open;  // +0x18
    int m_unk1c;
};

// What the energy gauge of one player shows.
struct TtlGaugeParam {
    enum { kValueCount = 5 };

    TtlGaugeParam() : m_values(), m_frame(0), m_frame_count(0), m_remote(0) {}

    short m_values[kValueCount];
    int m_frame;        // +0x0c
    int m_frame_count;  // +0x10
    int m_remote;       // +0x14 the values come from the other player
};

class TtlBtlHudMiniGame {
public:
    void SetScore(int team, int score);                   // 0x140889850
    int Func889C80(int team);                             // 0x140889c80
    int IsBusy();                                         // 0x140889cb0
    int IsStopping(int team);                             // 0x140889cc0
    int IsReady();                                        // 0x140889cd0
    int IsWinnerShown();                                  // 0x140889ce0
    int IsStopped(int team);                              // 0x140889cf0
    int IsFinished();                                     // 0x140889d10
    void Start(int score0, int score1);                   // 0x140889db0
    void Close();                                         // 0x140889de0
    void SetGauge(int team, const TtlGaugeParam* param);  // 0x14088a340
    void ShowWinner(int team);                            // 0x14088aa50
};

// The energy ball of each team.
class TtlBtlHudGenkiAtk {
public:
    unsigned char Func87E490(int team);  // 0x14087e490
    int IsReady();                       // 0x14087e510
    void SetSize(int team, float size);  // 0x14087f110
    void SetState(int state, int unk0);  // 0x14087f410
    void SetVisible(int visible);        // folded: 0x140365150

private:
    unsigned char m_unk00[8];
};

class TtlHudDamage {
public:
    void SetVisible(int visible);  // folded: 0x140684770
    void Show(int mob, int damage, int unk2, int unk3, int unk4, int unk5);  // 0x140876430
    int IsBusy();                  // 0x140876970
    void Clear();                  // folded: 0x140706c30
};

// Text in the middle of the screen.
class TtlHudAnnounce {
public:
    int IsBusy();                    // 0x140873cf0
    void Show(int text, int unk1);  // 0x140873d60
    void Func873F50();               // 0x140873f50

private:
    void* m_unk00[1];
};

class TtlHudTurn {
public:
    void Func8961E0(int unk0);  // 0x1408961e0
    void Func8962F0();          // 0x1408962f0
    void Func8963F0();          // 0x1408963f0

private:
    void* m_unk00[1];
};

class TtlBtlHudHint {
public:
    int Func87FC80();  // 0x14087fc80, whether it opens
    int IsFinished();  // folded: 0x1403a6290

private:
    void* m_unk00[1];
};

// The dialog that ends the placing of the figures.
class TtlHudDialog {
public:
    void Close();             // 0x140874ab0
    void Open(int unk0);      // 0x140874b00
    int IsFinished();         // folded: 0x1403a6290
    int IsAccepted();         // folded: 0x1400433d0

private:
    void* m_unk00[1];
};

// The help on the buttons.
class TtlHudButtonGuide {
public:
    void Clear();         // 0x140874da0
    void Set(int guide);  // 0x140874e60

private:
    void* m_unk00[1];
};

class TtlHudBlocker {
public:
    int IsBusy();           // 0x1408789a0
    void Set(int visible);  // 0x140878c80

private:
    void* m_unk00[1];
};

// The card of a figure in full view.
class TtlHudCardDetail {
public:
    void Close();        // 0x140879810
    int IsOpen();        // 0x140879840
    void Open(int mob);  // 0x1408799a0

private:
    void* m_unk00[1];
};

// The short data of the figure under the cursor, and its skills.
class TtlHudFigureInfo {
public:
    int Func87A4D0();            // 0x14087a4d0
    void SetVisible(int unk0);   // 0x14087a4e0
    void Show(const int* mob);   // 0x14087ad90

private:
    void* m_unk00[1];
};

class TtlHudSkillInfo {
public:
    void SetVisible(int unk0);  // 0x14088be20
    void Show(int unk0);        // 0x14088c0b0

private:
    void* m_unk00[1];
};

// The board of one team.
class TtlHudTeamBoard {
public:
    void Func895950();  // 0x140895950
    void Func895A40();  // 0x140895a40

private:
    void* m_unk00[19];
};
static_assert(sizeof(TtlHudTeamBoard) == 0x98, "element size");

// The list of the actions that take place, and the card of the current one.
class TtlHudActionList {
public:
    void Close();  // 0x1408773d0
    int IsBusy() const { return m_busy; }

private:
    void* m_unk00[2];
    int m_unk10;
    int m_busy;  // +0x14
};

class TtlHudActionCard {
public:
    int IsFinished();  // folded: 0x140891160
    void Close();      // 0x140891170

private:
    void* m_unk00[1];
};

// The figures that fight and their values.
class TtlHudFight {
public:
    struct Param {

        int m_attacker;
        std::vector<int> m_targets;  // +0x08
    };

    void Func8873A0();              // 0x1408873a0
    void Func8874F0(int unk0);      // 0x1408874f0
    void Show(const Param& param);  // 0x140887b20

private:
    void* m_unk00[1];
};

// The buttons that have to be pressed for a pursuit, and the time for them.
class TtlHudCommand {
public:
    int IsClosed();                       // 0x14088ca90
    int IsEnded();                        // 0x14088caa0
    int IsSucceeded();                    // 0x14088cab0
    int IsResultShown();                  // 0x14088cae0
    int IsOpen();                         // 0x14088cb10
    void Func88CB20();                    // 0x14088cb20
    void Close(int unk0);                 // 0x14088cc00
    void Select(int index);               // 0x14088cea0
    void SetResult(int index, int hit);   // 0x14088cee0
    void Open(const int* buttons);        // 0x14088d170
    void ShowSuccess();                   // 0x14088d350

private:
    void* m_unk00[1];
};

class TtlHudCommandTimer {
public:
    void Stop();             // folded: 0x1407799b0
    int IsOver();            // 0x14088dbd0
    void Close(int unk0);    // 0x14088dbf0
    void Open(float rate);   // 0x14088dde0
    void Start();            // 0x14088de90

private:
    void* m_unk00[1];
};

// The movie while the battle loads.
class TtlBtlHudLoadVs {
public:
    int IsReady();  // 0x140880850
    void Finish();  // folded: 0x14007b590

private:
    void* m_unk00[1];
};

class TtlBtlHudImage {
public:
    int IsLoaded();      // folded: 0x14029ab30
    void Func880180();   // 0x140880180
    void Func880290();   // 0x140880290

private:
    void* m_unk00[1];
};

class TtlBtlHudTeamDecision {
public:
    int Func891160();     // 0x140891160
    void Close();         // 0x140891c60
    void Show(int unk0);  // 0x140891e60

private:
    void* m_unk00[1];
};

// The part of the net library that the sync units use.
class TtlNetService {
public:
    static int IsCreated();               // 0x14076b3f0
    static TtlNetService* GetInstance();  // 0x14076ac50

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
    virtual void vf60(); virtual void vf61(); virtual void vf62();
    virtual void Send(int channel, const void* data, int size, int unk3, int unk4);
    virtual void vf64(); virtual void vf65(); virtual void vf66(); virtual void vf67();
    virtual void vf68();
    virtual int IsWaiting(int unk0);
    virtual void BeginWait(int unk0, float time);
    virtual void vf71(); virtual void vf72(); virtual void vf73();
    virtual void SetTimeout(unsigned int frames);
};

// First bytes of the packets of the sync units.
struct RawPacketTTL {
    enum { TARGET_ALL = 0xff };

    unsigned char m_type;
    unsigned char m_unk1;
    unsigned char m_target;
    unsigned char m_unk3[5];
    unsigned char m_session;  // +0x08
};

// Exchanges one kind of value between the two players of an online battle.
template <class Packet>
class INetworkDataSyncUnit : public Job::Helper {
public:
    virtual ~INetworkDataSyncUnit();
    virtual void Start();
    virtual void vf02();
    virtual int IsFinished();

    void SetTimeout(int frames) { m_timeout = frames; }
    void Send(const Packet& packet) { m_send.push_back(packet); }

    // Waits for the other side, then sends the queued packets.
    void Update() {
        switch (m_step) {
            case STEP_BEGIN:
                if (TtlNetService::IsCreated()) TtlNetService::GetInstance()->BeginWait(1, 0.0f);
                m_step = STEP_WAIT;
                break;
            case STEP_WAIT:
                if (TtlNetService::IsCreated()) {
                    TtlNetService* service = TtlNetService::GetInstance();
                    if (!service->IsWaiting(1)) {
                        service->SetTimeout(m_timeout);
                        break;
                    }
                }
                m_step = STEP_SEND;
                break;
            case STEP_SEND:
                if (TtlNetService::IsCreated()) {
                    TtlNetService* service = TtlNetService::GetInstance();
                    for (size_t i = 0, count = m_send.size(); i < count; ++i) {
                        Packet packet = m_send[i];
                        service->Send(m_channel, &packet, sizeof(packet), 1, 0);
                    }
                    m_send.clear();
                }
                break;
        }
    }
    void Stop() {
        Clear();
        m_step = -1;
    }

protected:
    enum Step { STEP_BEGIN, STEP_WAIT, STEP_SEND };

    int m_channel;               // +0x20
    int m_timeout;               // +0x24 frames
    int m_step;                  // +0x28 Step
    std::vector<Packet> m_send;  // +0x30
    void* m_unk48[3];            // +0x48
};

struct RawPacketTTLEnergyCharge : RawPacketTTL {
    enum { TYPE = 0x56 };

    int m_score;  // +0x0c
};
static_assert(sizeof(RawPacketTTLEnergyCharge) == 0x10, "size sent");

class NdSyncUnitTTLEnergyCharge : public INetworkDataSyncUnit<RawPacketTTLEnergyCharge> {
public:
    NdSyncUnitTTLEnergyCharge();     // 0x1408982f0
    const int* GetScore(int session);  // 0x1408984a0

private:
    void* m_unk60[2];
};
static_assert(sizeof(NdSyncUnitTTLEnergyCharge) == 0x70, "unit layout");

struct RawPacketTTLReady : RawPacketTTL {
    enum { TYPE = 0x57 };

    struct Data {
        void Set(int unk0, int unk1, unsigned int seed);  // 0x14089aae0

        int m_unk0[4];
    };

    Data m_data;  // +0x0c
};
static_assert(sizeof(RawPacketTTLReady) == 0x1c, "size sent");

class NdSyncUnitTTLReady : public INetworkDataSyncUnit<RawPacketTTLReady> {
public:
    NdSyncUnitTTLReady();  // 0x14089a5c0
    void Func89A910();     // 0x14089a910

private:
    void* m_unk60[5];
};
static_assert(sizeof(NdSyncUnitTTLReady) == 0x88, "unit layout");

struct RawPacketTTLGenkiDama : RawPacketTTL {
    enum { TYPE = 0x58 };

    int m_value;  // +0x0c
};
static_assert(sizeof(RawPacketTTLGenkiDama) == 0x10, "size sent");

class NdSyncUnitTTLGenkiDama : public INetworkDataSyncUnit<RawPacketTTLGenkiDama> {
public:
    NdSyncUnitTTLGenkiDama();          // 0x1408993c0
    const int* GetValue(int session);  // folded: 0x1408984a0

private:
    void* m_unk60[2];
};
static_assert(sizeof(NdSyncUnitTTLGenkiDama) == 0x70, "unit layout");

struct RawPacketTTLFigurePlace : RawPacketTTL {
    enum { TYPE = 0x55 };

    struct Data {
        enum { kPlaceCount = 5 };

        void Clear();  // 0x140899380

        int m_places[kPlaceCount];
        float m_time;
    };

    Data m_data;  // +0x0c
};
static_assert(sizeof(RawPacketTTLFigurePlace) == 0x24, "size sent");

class NdSyncUnitTTLFigurePlace : public INetworkDataSyncUnit<RawPacketTTLFigurePlace> {
public:
    NdSyncUnitTTLFigurePlace();  // 0x140898e60

private:
    void* m_unk60[7];
};
static_assert(sizeof(NdSyncUnitTTLFigurePlace) == 0x98, "unit layout");

struct RawPacketTTLPursuit : RawPacketTTL {
    enum { TYPE = 0x59 };

    int m_kind;   // +0x0c
    int m_count;  // +0x10
};
static_assert(sizeof(RawPacketTTLPursuit) == 0x14, "size sent");

class NdSyncUnitTTLPursuit : public INetworkDataSyncUnit<RawPacketTTLPursuit> {
public:
    NdSyncUnitTTLPursuit();  // 0x14089a0c0

private:
    void* m_unk60[3];
};
static_assert(sizeof(NdSyncUnitTTLPursuit) == 0x78, "unit layout");

// View of the body of a figure. GUESS: names.
class TtlMobBody {
public:
    virtual void vf00(); virtual void vf01(); virtual void vf02(); virtual void vf03();
    virtual void vf04(); virtual void vf05(); virtual void vf06(); virtual void vf07();
    virtual void vf08(); virtual void vf09(); virtual void vf10(); virtual void vf11();
    virtual void vf12(); virtual void vf13(); virtual void vf14(); virtual void vf15();
    virtual void vf16(); virtual void vf17(); virtual void vf18(); virtual void vf19();
    virtual void vf20(); virtual void vf21(); virtual void vf22(); virtual void vf23();
    virtual void vf24(); virtual void vf25(); virtual void vf26(); virtual void vf27();
    virtual void vf28(); virtual void vf29();
    virtual int GetKind();
    virtual void vf31(); virtual void vf32(); virtual void vf33(); virtual void vf34();
    virtual void vf35(); virtual void vf36(); virtual void vf37(); virtual void vf38();
    virtual void vf39(); virtual void vf40(); virtual void vf41(); virtual void vf42();
    virtual void vf43(); virtual void vf44(); virtual void vf45(); virtual void vf46();
    virtual void vf47(); virtual void vf48(); virtual void vf49(); virtual void vf50();
    virtual void vf51(); virtual void vf52(); virtual void vf53(); virtual void vf54();
    virtual void vf55(); virtual void vf56(); virtual void vf57(); virtual void vf58();
    virtual void vf59(); virtual void vf60(); virtual void vf61(); virtual void vf62();
    virtual void vf63(); virtual void vf64(); virtual void vf65(); virtual void vf66();
    virtual void vf67(); virtual void vf68(); virtual void vf69(); virtual void vf70();
    virtual void vf71(); virtual void vf72(); virtual void vf73(); virtual void vf74();
    virtual void vf75(); virtual void vf76(); virtual void vf77(); virtual void vf78();
    virtual void vf79();
    virtual void vf80(int unk0);
    virtual void vf81(); virtual void vf82(); virtual void vf83(); virtual void vf84();
    virtual void vf85(); virtual void vf86(); virtual void vf87(); virtual void vf88();
    virtual void vf89(); virtual void vf90(); virtual void vf91(); virtual void vf92();
    virtual void vf93(); virtual void vf94(); virtual void vf95(); virtual void vf96();
    virtual void vf97(); virtual void vf98(); virtual void vf99(); virtual void vf100();
    virtual void vf101();
    virtual void vf102(int unk0);
    virtual void vf103();
    virtual Common::CharaAnimation* GetAnimation(int index);
};

int Func2900C0(int kind);                        // 0x1402900c0
// Private functions of Mob.
void MobSetFpfValue(Mob* mob, int value);        // 0x1400d8e30
void MobSetValue6560(Mob* mob, int value);       // 0x1400d8e80
void MobFunc0D9280(Mob* mob, int value);         // 0x1400d9280

void PlayFigureAction(Mob* mob, int action);     // 0x1408a25e0
int IsFigureActionFinished(Mob* mob, int unk1);  // 0x1408a2600

}  // namespace Battle

namespace Event {

// Places 0 and 12 belong to the figures of the two teams.
const Eva::EmVector& Func89DB10();               // 0x14089db10
Eva::EmVector GetPlacePosition(int place);       // 0x14089db20
void PlaceMob(int mob, int place, int unk2, const Eva::EmVector* position, int unk4);  // 0x14089eea0
int IsSkipRequested(int unk0);                   // 0x14089e900
void ShowActions(int show, int unk1);            // 0x14089fd30
int IsWaitOver(unsigned int updates, int unk1);  // 0x14089fd90
void Func8A2B10(float unk0, float unk1, float unk2);  // 0x1408a2b10
void Func8A4340(int unk0);                       // 0x1408a4340
void Func89F110(Battle::Mob* mob, int unk1);     // 0x14089f110
void Func89F560(int mob);                        // 0x14089f560
void Func89D5C0(int unk0, int unk1);             // 0x14089d5c0
void Func89F2B0(int mob, int unk1);              // 0x14089f2b0
void Func89F810(int unk0);                       // 0x14089f810

// An action of a figure that takes place between the parts of a turn.
struct TtlEventAction {
    // GUESS: the element sizes, only the copy constructors were seen.
    struct Value {
        int m_unk0[4];
    };
    struct Item {
        int m_unk0;
    };

    int m_mob;                  // +0x00
    int m_kind;                 // +0x04
    std::vector<Value> m_unk08;
    std::vector<Item> m_unk20;
};
static_assert(sizeof(TtlEventAction) == 0x38, "element allocation");

// Plays one TtlEventAction.
class TtlEventPlayer {
public:
    TtlEventPlayer();   // 0x1408a2fa0
    ~TtlEventPlayer();  // 0x1408a3030

    int IsFinished();   // 0x1408a3160
    void Func8A33D0();  // 0x1408a33d0
    void Start(const TtlEventAction& action, int unk1, int unk2, int unk3, int last);  // 0x1408a3500
    void Update();      // 0x1408a3800

private:
    void* m_unk00[16];
};

struct TtlLoadState {
    int IsReady();  // folded: 0x14001fa10, returns 1
};

// A figure of a team that takes damage.
struct TtlDamage {
    int m_mob;
    int m_damage;
    int m_unk8;
};

// The skills of a figure.
struct TtlSkillId {
    int m_id;
    int m_unk04[4];
};
static_assert(sizeof(TtlSkillId) == 0x14, "element size");

struct TtlSkillList {
    void* m_unk00;
    std::vector<TtlSkillId> m_ids;  // +0x08
};

struct TtlSkillRecord {
    // Who has to be on the field for the skill to count.
    struct Condition {
        enum Kind { KIND_OWN = 1, KIND_OTHER_TARGETS = 3, KIND_OTHER = 4, KIND_BOTH = 5 };

        int m_character;
        int m_kind;
    };
    // Where the figure has to stand, or how the team has to be set up.
    enum Kind {
        KIND_ANY = 2,
        KIND_COLUMN = 3,
        KIND_ROW = 4,
        KIND_TEAM3 = 5,
        KIND_TEAM2 = 6,
        KIND_TEAM1 = 7,
        KIND_CORNER = 8
    };

    int m_unk00[4];
    int m_enabled;               // +0x10
    int m_kind;                  // +0x14
    int m_unk18[7];
    Condition m_conditions[2];   // +0x34
};

struct TtlSkillTable {
    static TtlSkillTable* Get();                      // 0x140907240
    void* Func907370(int id);                         // 0x140907370
    const TtlSkillRecord* Find(const TtlSkillId& id);  // 0x1409073b0
};

// The places that a skill of a figure covers.
struct TtlSkillRange {
    int IsUsed();              // 0x140907520
    int Contains(int offset);  // 0x140907530
};

struct TtlTeam {
    int GetPlace();                        // folded: 0x1400431a0
    void SetPlace(int place);              // folded: 0x140684770
    int Func1131A0();                      // folded: 0x1401131a0
    float GetTime();                       // folded: 0x14017c470
    void Func90CE20(float unk0);           // 0x14090ce20
    int GetFormation();                    // 0x14090cf80
    const std::vector<int>& GetMobs();     // folded: 0x1403d0ed0
    const std::vector<int>& GetTargets();  // folded: 0x14034e670
    float GetStartSize();                  // folded: 0x1402a6b50
    float GetSize();                       // folded: 0x14017c470
    int IsFirst();                         // folded: 0x14007ce70
    void Func90CE60(int unk0, int unk1);   // 0x14090ce60
    int Func90CFE0();                      // 0x14090cfe0
    int Func90D000();                      // 0x14090d000
    void Func90D020();                     // 0x14090d020
};

struct TtlFigureRecord {
    int m_unk00[2];
    int m_character;  // +0x08
};

struct TtlFigure {
    int GetMob();                  // folded: 0x1400ba720
    int GetCharacter();            // folded: 0x1400431e0
    int GetStartForm();                 // folded: 0x1401131a0, -1 for none
    TtlFigureRecord* GetRecord();  // folded: 0x1401074d0
    int Func90A3D0();              // 0x14090a3d0
    float Func909D00();        // 0x140909d00, percent
    int GetVfx();              // 0x140909ac0, the index of its effect less 1
    int GetPlace();            // folded: 0x140043140
    int Func90A1F0();          // 0x14090a1f0
    int Func90A360();          // 0x14090a360
    int Func90A410();          // 0x14090a410
    int HasSkill(int skill);  // 0x14090a220
    void SetPlace(int place);      // folded: 0x14007d760
    int GetValue();                // folded: 0x140046ee0
    int GetMaxValue();             // folded: 0x140047740
    int GetLevel();                // folded: 0x1402b53c0
    int Func9099F0(int skill);     // 0x1409099f0
    int Func90A380();              // 0x14090a380
    int GetPosition();             // 0x140909ae0, where it stands on the board of its team, or -1
    int GetTeam();                 // 0x140909cf0
    void RemoveSkill(int skill);   // 0x14090a510
    TtlSkillList* GetSkillList(int index);    // 0x140909b00
    TtlSkillRange* GetSkillRange(int index);  // 0x140909b90
    const TtlSkillRecord* GetSkillRecord(int index, int unk1);  // 0x140909bc0

private:
    void* m_unk000[59];
};
static_assert(sizeof(TtlFigure) == 0x1d8, "element size");

// The places of both teams.
struct TtlBoard {
    int CountPlaced(int team);                // 0x14090b600
    int Func90B990(int team, int position);   // 0x14090b990
    int IsRowComplete(int team, int position);     // 0x14090ba00
    int IsColumnComplete(int team, int position);  // 0x14090bb20
};

// What the strongest attack of a figure looks like. GUESS.
struct TtlAttackRecord {
    unsigned char m_unk00[0x14];
    char m_combo;                    // +0x14 letter of the combo
    unsigned char m_unk15;
    unsigned short m_hits;           // +0x16
    unsigned char m_unk18[0xc];
    unsigned short m_special_hits;   // +0x24
};

// Rules and state of the figure battle.
struct TtlBattleLogic {
    void CollectActions(int timing, std::deque<TtlEventAction>* actions);  // 0x140917bf0
    void Func912A90(int timing, const TtlEventAction* action);  // 0x140912a90
    int IsFirstTurn();               // 0x140917fc0, also the number of the attack
    int GetAttacker();               // 0x140917fb0, index of the fighter
    unsigned int GetAttackKind();    // 0x140917fd0, a single bit
    const std::vector<int>& GetTargets();         // 0x140918230
    TtlAttackRecord* GetAttackRecord(int mob);    // 0x1409182e0
    int Func9183B0(int team);                     // 0x1409183b0
    std::deque<int> GetFightingFigures(int team);  // 0x1409184d0
    int GetTargetMob();                           // 0x1409186c0
    static int GetTeamOfMob(int mob);             // 0x140918ac0
    int Func918C90();                // 0x140918c90
    int IsSkipFast();                // 0x140918ee0
    int IsSkipRequested();           // 0x140918ef0
    int IsSkipReady();               // 0x140918fb0
    int Func9195B0(int team);        // 0x1409195b0
    int Func9196C0(int team);        // 0x1409196c0
    int HasSpecialAttack(int mob);   // 0x1409198d0
    void SetSkipRequest(int unk0, int unk1);  // 0x140919d30
    void SetSkippable(int skippable);         // 0x140919d40
    void Func91A5C0();               // 0x14091a5c0
    void Func91A7C0();               // 0x14091a7c0
    void Func91BF70();               // 0x14091bf70
    std::deque<int>* GetFigures(int team);  // 0x1409181b0
    TtlFigure (&GetAllFigures())[14];  // 0x140918210
    TtlFigure* GetFigure(int mob);     // 0x1409181d0
    int Func9183F0();                // 0x1409183f0
    int Func918420();                // 0x140918420
    TtlBoard* GetBoard();            // 0x140918400
    static int GetMobIndex(int team);  // 0x140918450
    // The type below is wrong, but TtlPhaseMain still uses it: this is the same
    // function as GetMessageData.
    Common::CmnCharaResource* GetCharaResource();  // 0x140918480
    TtlMessageData* GetMessageData();              // 0x140918480
    float GetSyncTime();             // 0x1409184b0
    int Func918710();                // 0x140918710
    static int GetOffset(int position);  // 0x140918720
    int GetPicked();                 // 0x1409187c0, the figure that is moved, or -1
    int Func9187B0();                // 0x1409187b0
    TtlLoadState* Func918AB0();      // 0x140918ab0
    TtlTeam* GetTeam(int team);      // 0x140918ad0
    int GetScore(int team);          // 0x140918bc0
    int Func918F00(int unk0);        // 0x140918f00
    int Func918FC0(int team);        // 0x140918fc0
    int Func9193F0(int mob, int skill);  // 0x1409193f0
    int Func919410();                // 0x140919410
    int Func919490();                // 0x140919490
    void Func913990(float time);     // 0x140913990
    void Func917780(int team);       // 0x140917780
    void SetWinner(int team);        // 0x140919d60
    void SetPicked(int mob);         // 0x14091a1d0
    void Func91A5D0();               // 0x14091a5d0
    void Func91A710();               // 0x14091a710
    void Func91AD20();               // 0x14091ad20
    void Func91AD70();               // 0x14091ad70
    void Func91B1C0();               // 0x14091b1c0
    std::deque<TtlEventAction> TakeActions();  // 0x14091b1e0
    void Func91B380();               // 0x14091b380
    void Func91B3D0();               // 0x14091b3d0
    void CollectDamages(int team, std::vector<TtlDamage>* damages);  // 0x14091bcf0
    void Func91BED0();               // 0x14091bed0
    int GetSide();                   // folded: 0x140043140
    int Func433D0();                 // folded: 0x1400433d0
    void Func43410(int unk0);        // folded: 0x140043410
};
extern TtlBattleLogic* g_141581440;

struct TtlBattleScene {
    void Func1B4240(int mode);            // 0x1401b4240
    void Func1B8430(int unk0, int unk1);  // 0x1401b8430
    int Func1B8FB0();                     // 0x1401b8fb0
    void Func1B8FC0();                    // 0x1401b8fc0
    void Func1B8FE0();                    // 0x1401b8fe0
    int Func1B8FF0();                     // 0x1401b8ff0
    int Func1B9070();                     // 0x1401b9070
    void Func1B90D0(int unk0);            // 0x1401b90d0
    void Func1B9170();                    // 0x1401b9170
    void Func1B91B0(int unk0, int unk1);  // 0x1401b91b0
    void Func1B9250();                    // 0x1401b9250

    unsigned char m_unk00000[0x23a60];
    Battle::TtlHudAnnounce m_announce;              // +0x23a60
    unsigned char m_unk23a68[0x88];
    Battle::TtlHudButtonGuide m_guide;              // +0x23af0
    unsigned char m_unk23af8[0x18];
    Battle::TtlHudCommandSkip m_skip_guide;         // +0x23b10
    unsigned char m_unk23c70[0x40];
    Battle::TtlHudDamage m_damage;                  // +0x23cb0
    unsigned char m_unk23cb1[0x17f];
    Battle::TtlHudBlocker m_blocker;                // +0x23e30
    unsigned char m_unk23e38[0xb88];
    Battle::TtlHudTimer m_timer;                    // +0x249c0
    unsigned char m_unk249c1[0x9f];
    Battle::TtlHudTurn m_turn;                      // +0x24a60
    unsigned char m_unk24a68[0x38];
    Battle::TtlHudWindow m_window;                  // +0x24aa0
    unsigned char m_unk24ac0[0xa0];
    Battle::TtlHudActionList m_action_list;         // +0x24b60
    unsigned char m_unk24b78[0x2c8];
    Battle::TtlHudFigureInfo m_figure_info;         // +0x24e40
    unsigned char m_unk24e48[0xde8];
    Battle::TtlHudSkillInfo m_skill_info;           // +0x25c30
    unsigned char m_unk25c38[0x88];
    Battle::TtlHudFight m_fight;                    // +0x25cc0
    unsigned char m_unk25cc8[0x850];
    Battle::TtlHudCardDetail m_card;                // +0x26518
    unsigned char m_unk26520[0x20];
    Battle::TtlBtlHudMiniGame m_minigame;           // +0x26540
    unsigned char m_unk26541[0xbbf];
    Battle::TtlHudTeamBoard m_boards[2];            // +0x27100
    Battle::TtlBtlHudGenkiAtk m_genki;              // +0x27230
    unsigned char m_unk27238[0x528];
    Battle::TtlBtlHudLoadVs m_load;                 // +0x27760
    unsigned char m_unk27768[0x8];
    Battle::TtlHudCommand m_command;                // +0x27770
    unsigned char m_unk27778[0x258];
    Battle::TtlHudActionCard m_action_card;         // +0x279d0
    unsigned char m_unk279d8[0x50];
    Battle::TtlHudCommandTimer m_command_timer;     // +0x27a28
    unsigned char m_unk27a30[0x80];
    Battle::TtlBtlHudImage m_image;                 // +0x27ab0
    unsigned char m_unk27ab8[0x1b8];
    Battle::TtlBtlHudTeamDecision m_team_decision;  // +0x27c70
    unsigned char m_unk27c78[0x30];
    Battle::TtlBtlHudHint m_hint;                   // +0x27ca8
    unsigned char m_unk27cb0[0x30];
    Battle::TtlHudDialog m_dialog;                  // +0x27ce0
};

struct TtlFadeTimer {
    void SetTime(float time);  // folded: 0x14017ab00
};

struct TtlBattleSystem {
    enum { kMobCount = 14 };
    enum Flag { FLAG_LOADED = 0x10, FLAG_20 = 0x20, FLAG_READY = 0x40, FLAG_CONNECTED = 0x400 };

    void SetupMob(int index);      // 0x140169910
    void ActivateMob(int index);   // 0x140153e60
    int IsWaiting();               // 0x140169cd0
    void Func1580E0(int unk0);     // 0x1401580e0

    Battle::Mob* GetMob(int index) {
        if (static_cast<unsigned int>(index) >= kMobCount) return nullptr;
        return m_mobs[index];
    }

    unsigned char m_unk0000[0x24];
    unsigned int m_flags;            // +0x0024
    unsigned char m_unk0028[0x30];
    TtlFadeTimer m_fade;             // +0x0058
    unsigned char m_unk0059[0x2b];
    float m_fade_time;               // +0x0084
    int m_stage;                     // +0x0088
    unsigned char m_unk008c[0x39cc];
    Battle::Mob* m_mobs[kMobCount];  // +0x3a58
    unsigned char m_unk3ac8[0xf90];
    TtlBattleScene* m_scene;         // +0x4a58
};
extern TtlBattleSystem* g_1415681c0;

// The callback of the effect manager (+0x90, private there): called for every
// effect that is about to start.
struct VfxCallbackEntry {
    typedef void (*Function)(MobVfxParam*, int, int, int*, int, int, void*);

    Function m_function;
    void* m_context;
};

static inline VfxCallbackEntry& GetVfxCallback() {
    unsigned char* manager = reinterpret_cast<unsigned char*>(Singleton<Vfx::Manager>::GetInstancePtr());
    return *reinterpret_cast<VfxCallbackEntry*>(manager + 0x90);
}

// Calls function(position in the team, system, index of the fighter, figure) for
// the figures of a team. GUESS: the helper itself; every place where retail
// expands it looks up the figure, even if only the fighter is needed.
template <class Function>
static inline void ForEachFigure(int team, const Function& function) {
    TtlBattleLogic* logic = g_141581440;
    TtlBattleSystem* system = g_1415681c0;
    std::deque<int>* figures = logic->GetFigures(team);
    for (__int64 i = 0, count = figures->size(); i < count; ++i) {
        int index = figures->at(i);
        function(i, system, index, logic->GetFigure(index));
    }
}

}  // namespace Event
}  // namespace Game
}  // namespace XG
