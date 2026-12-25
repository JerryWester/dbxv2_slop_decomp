#pragma once
#include <deque>
#include <vector>
#include "Game/Battle/INetworkEvent.h"
#include "Game/Battle/TtlBtlHudCmnDialog.h"
#include "Game/Battle/TtlBtlHudGenkiAtk.h"
#include "Game/Battle/TtlBtlHudHint.h"
#include "Game/Battle/TtlBtlHudImage.h"
#include "Game/Battle/TtlBtlHudMiniGame.h"
#include "Game/Battle/TtlBtlHudProjection.h"
#include "Game/Battle/TtlBtlHudPursuit.h"
#include "Game/Battle/TtlBtlHudSkill.h"
#include "Game/Battle/TtlHudAnnounce.h"
#include "Game/Battle/TtlHudCommand.h"
#include "Game/Battle/TtlHudCommandSkip.h"
#include "Game/Battle/TtlHudCutIn.h"
#include "Game/Battle/TtlHudDamage.h"
#include "Game/Battle/TtlHudDetailWindow.h"
#include "Game/Common/Procedure/Single.h"
#include "Game/Common/TtlFigureAction.h"
#include "Game/TtlSystemLogicRandom.h"
#include "Game/TtlTdbData.h"
#include "Game/Vfx/Manager.h"
#include "Job/Helper.h"

// Views of the figure battle ("TTL") that its phases share. The names of the
// HUD classes and of the sync units come from the RTTI, all others are guesses.
namespace XG {
namespace Eva {
class Skeleton;
}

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

class TtlHudTurn {
public:
    void Func8961E0(int unk0);  // 0x1408961e0
    void Func8962F0();          // 0x1408962f0
    void Func8963F0();          // 0x1408963f0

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

// The board of one team.
class TtlHudTeamBoard {
public:
    void Func895950();  // 0x140895950
    void Func895A40();  // 0x140895a40

private:
    void* m_unk00[19];
};
static_assert(sizeof(TtlHudTeamBoard) == 0x98, "element size");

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

// The time for the buttons of a pursuit.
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
    virtual void GetNodeScale(Eva::EmVector* scale, int node);
    virtual void vf72(); virtual void vf73(); virtual void vf74();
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
    virtual void vf105(); virtual void vf106(); virtual void vf107(); virtual void vf108();
    virtual void vf109(); virtual void vf110(); virtual void vf111(); virtual void vf112();
    virtual int vf113();
    virtual void vf114(); virtual void vf115(); virtual void vf116(); virtual void vf117();
    virtual void vf118(); virtual void vf119(); virtual void vf120(); virtual void vf121();
    virtual void vf122(); virtual void vf123(); virtual void vf124(); virtual void vf125();
    virtual void vf126(); virtual void vf127(); virtual void vf128(); virtual void vf129();
    virtual void vf130(); virtual void vf131(); virtual void vf132(); virtual void vf133();
    virtual void vf134(); virtual void vf135(); virtual void vf136(); virtual void vf137();
    virtual void vf138(); virtual void vf139(); virtual void vf140(); virtual void vf141();
    virtual void vf142(); virtual void vf143(); virtual void vf144(); virtual void vf145();
    virtual void vf146(); virtual void vf147(); virtual void vf148(); virtual void vf149();
    virtual void vf150();
    virtual void SetNodeScale(const char* node, const Eva::EmVector* scale);
    virtual void vf152(); virtual void vf153(); virtual void vf154(); virtual void vf155();
    virtual void vf156(); virtual void vf157(); virtual void vf158(); virtual void vf159();
    virtual void vf160(); virtual void vf161(); virtual void vf162(); virtual void vf163();
    virtual void vf164(); virtual void vf165(); virtual void vf166();
    virtual Eva::Skeleton* GetSkeleton();
};

int Func2900C0(int kind);                        // 0x1402900c0
// Private functions of Mob.
void MobSetFpfValue(Mob* mob, int value);        // 0x1400d8e30
void MobSetValue6560(Mob* mob, int value);       // 0x1400d8e80
void MobSetValue6570(Mob* mob, float value);     // 0x1400d8e70
void MobSetVec6580(Mob* mob, const Eva::EmVector* value);  // 0x1400d8e60
void MobFunc0D9280(Mob* mob, int value);         // 0x1400d9280

void PlayFigureAction(Mob* mob, int action);     // 0x1408a25e0
int IsFigureActionFinished(Mob* mob, int early);  // 0x1408a2600, some frames before its end

}  // namespace Battle

namespace Event {

// Places 0 and 12 belong to the figures of the two teams.
const Eva::EmVector& Func89DB10();               // 0x14089db10
Eva::EmVector GetPlacePosition(int place);       // 0x14089db20
void PlaceMob(int mob, int place, int unk2, const Eva::EmVector* position, int unk4);  // 0x14089eea0
int IsSkipRequested(int unk0);                   // 0x14089e900
void ShowActions(int show, int unk1);            // 0x14089fd30
int IsWaitOver(unsigned int updates, int unk1);  // 0x14089fd90
// Figures of a very large and of a large character are shown smaller.
int IsLargeCharacter(int character);             // 0x1408a2630
int IsHugeCharacter(int character);              // 0x1408a2750
void ResetFigureScales();                        // 0x1408a27a0
void SetFigureValue6570(int mob, float value);   // 0x1408a2810
void ScaleFigure(int mob, float scale, float huge, float large);  // 0x1408a2870
void ScaleLeaders(float scale, float huge, float large);          // 0x1408a2b10
void KeepFigureScale(int mob);                   // 0x1408a2b70
void ChangeBattleMusic(int part);                // 0x1408a4340
void Func89F110(Battle::Mob* mob, int unk1);     // 0x14089f110
void Func89F560(int mob);                        // 0x14089f560
void Func89D5C0(int unk0, int unk1);             // 0x14089d5c0
void Func89F2B0(int mob, int unk1);              // 0x14089f2b0
void Func89F810(int unk0);                       // 0x14089f810

// An action of a figure that takes place between the parts of a turn.
struct TtlEventAction {
    // What one of its skills does.
    struct Effect {
        unsigned int m_skill;     // +0x00 index in the list of skills
        int m_kind;               // +0x04 even ones raise a value, odd ones lower it (GUESS)
        __int64 m_unk08;
        std::vector<int> m_unk10;
    };

    TtlEventAction() : m_mob(-1), m_kind(0) {}

    int m_mob;                      // +0x00
    int m_kind;                     // +0x04
    std::vector<Effect> m_effects;  // +0x08
    std::vector<int> m_targets;     // +0x20 the figures that it changes
};
static_assert(sizeof(TtlEventAction::Effect) == 0x28, "element size");
static_assert(sizeof(TtlEventAction) == 0x38, "element allocation");

// Plays one TtlEventAction.
class TtlEventPlayer {
public:
    TtlEventPlayer();   // 0x1408a2fa0
    ~TtlEventPlayer();  // 0x1408a3030

    int IsFinished();   // 0x1408a3160
    void Func8A33D0();  // 0x1408a33d0
    void Start(const TtlEventAction& action, int timing, int unk2, int unk3, int last);  // 0x1408a3500
    void Update();      // 0x1408a3800

private:
    enum State { STATE_NONE, STATE_READY, STATE_RUN, STATE_DONE };
    enum { PART_COUNT = 6 };

    struct Part {
        Part() : m_state(STATE_NONE), m_frame(0) {}

        int m_state;  // State
        int m_frame;
    };

    void PlayEffects();                         // 0x1408a3190
    void SetState(unsigned int part, int state);  // 0x1408a33e0

    TtlEventAction m_action;  // +0x00
    int m_timing;             // +0x38
    int m_unk3c;
    int m_unk40;              // the third part runs also if m_unk3c is 0
    int m_unk44;
    int m_last;               // +0x48
    Part m_parts[PART_COUNT];  // +0x4c
};
static_assert(sizeof(TtlEventPlayer) == 0x80, "member size");

// A figure of a team that takes damage.
struct TtlDamage {
    int m_mob;
    int m_damage;
    int m_unk8;
};

// The skills of a figure.
struct TtlSkillKey {
    TtlSkillKey() : m_id(-1), m_unk04(-1) {}

    int m_id;     // the range in the table
    int m_unk04;  // the record in the range
};

// A skill in the list of a figure.
struct TtlSkillId : TtlSkillKey {
    TtlSkillId() : m_unk08(-1), m_unk0c(-1), m_unk10(0) {}

    int m_unk08;  // GUESS: how often it can still be used, -1 for always
    int m_unk0c;  // the figure
    int m_unk10;  // whether it was used
};
static_assert(sizeof(TtlSkillId) == 0x14, "element size");

struct TtlSkillList {
    // The skill at an index, or one that is no skill.
    const TtlSkillId& Get(unsigned int index) const {
        if (index < m_ids.size()) return m_ids[index];
        static const TtlSkillId s_none;  // 0x14158f9b0
        return s_none;
    }

    TtlSkillList(int unk00 = 0) : m_unk00(unk00), m_unk04(-1) {}

    int m_unk00;
    int m_unk04;                    // -1 for none
    std::vector<TtlSkillId> m_ids;  // +0x08
};
static_assert(sizeof(TtlSkillList) == 0x20, "element size");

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

    TtlSkillKey m_skill;
    int m_unk08[2];
    int m_enabled;               // +0x10
    int m_kind;                  // +0x14
    int m_unk18[5];
    int m_uses;                  // +0x2c
    int m_unk30;
    Condition m_conditions[2];   // +0x34
    int m_unk44[8];
    float m_rate64;
    float m_rate68;
    float m_rate6c;
    int m_unk70[2];
    int m_effect;                // +0x78 what HasSkill asks for
    int m_unk7c[3];
};
static_assert(sizeof(TtlSkillRecord) == 0x88, "element size");

// A group of skills and the places that it covers.
struct TtlSkillRange {
    enum { PLACE_ALL = 0x3f };  // one bit for each position

    int IsUsed();              // 0x140907520
    int Contains(int offset);  // 0x140907530

    int m_unk00;                            // GUESS: the figure, FindRange compares it
    int m_unk04;
    int m_unk08;
    int m_places;                           // +0x0c
    std::vector<TtlSkillRecord> m_records;  // +0x10
};
static_assert(sizeof(TtlSkillRange) == 0x28, "element size");

struct TtlSkillTable {
    static TtlSkillTable* Get();                      // 0x140907240
    static TtlSkillTable* GetForLoad();               // 0x1409072d0, the same object
    void Clear();                                     // 0x1409071d0
    const TtlSkillRange* FindRange(int unk00, int unk04);   // 0x140907340
    const TtlSkillRange* Func907370(int id);          // 0x140907370, the group of an id
    const TtlSkillRecord* Find(const TtlSkillKey& id);  // 0x1409073b0
    const TtlSkillRecord* GetRecord(int id, unsigned int index);  // 0x140907430

    std::vector<TtlSkillRange> m_ranges;
};

int Func9074B0(int unk0, int unk1);  // 0x1409074b0

struct TtlFigure;
struct TtlBoard;

// The state of one team in a running figure battle.
struct TtlTeam {
    TtlTeam();                             // 0x14090cdc0
    int GetPlace();                        // folded: 0x1400431a0
    void SetPlace(int place);              // folded: 0x140684770
    int Func1131A0();                      // folded: 0x1401131a0
    float GetTime();                       // folded: 0x14017c470
    float Func90CE20(float size);          // 0x14090ce20, adds to the ball and returns what fitted
    int Func90CE60(int percent, int hold); // 0x14090ce60, adds to the gauge and returns what fitted
    void CopyTo(TtlTeam* other);           // 0x14090cf00, without who starts and the cursor
    int GetTargetCount();                  // 0x14090cf70
    int GetFormation();                    // 0x14090cf80, the number of figures on the field
    const std::vector<int>& GetMobs();     // folded: 0x1403d0ed0
    const std::vector<int>& GetTargets();  // folded: 0x14034e670
    float GetStartSize();                  // folded: 0x1402a6b50
    float GetSize();                       // folded: 0x14017c470
    int IsFirst();                         // folded: 0x14007ce70
    void Init(int team);                   // 0x14090cf90
    int Func90CFE0();                      // 0x14090cfe0, whether the ball has its full size
    int Func90D000();                      // 0x14090d000, whether the gauge is full
    void Func90D020();                     // 0x14090d020, uses the ball up
    void SetFirst(int first, int unk08);   // 0x14090d040
    void SetSize(float size);              // 0x14090d050
    void ShowGauge();                      // 0x14090d060
    void UpdateTargets(TtlFigure (&figures)[14]);   // 0x14090d070
    void KeepTargetCount();                         // 0x14090d120
    void UpdateFigures(TtlFigure (&figures)[14]);   // 0x14090d130
    void UpdateMobs(TtlBoard* board);               // 0x14090d250

private:
    int m_team;                  // +0x00
    int m_first;                 // +0x04 GUESS: whether it starts
    int m_unk08;
    int m_place;                 // +0x0c the cursor
    int m_target_count;          // +0x10 kept by KeepTargetCount
    int m_shown_gauge;           // +0x14 in percent
    int m_gauge;                 // +0x18 in percent
    int m_ball_used;             // +0x1c
    float m_size;                // +0x20 of the energy ball, up to 0.99
    float m_start_size;          // +0x24 before the last change
    std::vector<int> m_figures;  // +0x28 GUESS: all that are still in the battle
    std::vector<int> m_targets;  // +0x40 those of them that can be attacked
    std::vector<int> m_mobs;     // +0x58 those on the field
};
static_assert(sizeof(TtlTeam) == 0x70, "last member");

// An entry of the table of all figures (TtlTdbData::GetTable1).
struct TtlFigureMaster {
    short m_id;
    short m_picture;  // +0x02 number of its pictures
};

struct TtlFigureRecord {
    TtlFigureRecord()
        : m_id(-1), m_unk02(-1), m_code(), m_character(-1), m_unk0c(-1), m_unk10(-1), m_unk14(-1), m_unk16(-1) {
        m_code[0] = '\0';
    }

    unsigned short m_id;
    unsigned short m_unk02;
    char m_code[4];   // +0x04 GUESS: code of the race, for a created character
    int m_character;  // +0x08
    int m_unk0c;
    int m_unk10;
    unsigned short m_unk14;
    unsigned short m_unk16;
};
static_assert(sizeof(TtlFigureRecord) == 0x18, "copied as a whole");

// GUESS: the numbers of a figure. The first one is what damage takes away.
struct TtlFigureStats {
    TtlFigureStats() : m_value(0), m_unk04(0), m_unk08(0), m_unk0c(0), m_unk10(0), m_unk11(0), m_unk12(0), m_unk13(0) {}

    int m_value;
    int m_unk04;
    int m_unk08;
    int m_unk0c;
    unsigned char m_unk10;
    unsigned char m_unk11;
    unsigned char m_unk12;
    unsigned char m_unk13;
};

struct TtlFigureCounts {
    TtlFigureCounts() : m_unk00(0), m_unk01(0), m_unk04(0), m_unk08(0), m_unk0c(0) {}

    unsigned char m_unk00;
    unsigned char m_unk01;
    int m_unk04;
    int m_unk08;
    int m_unk0c;
};

// What a figure is set up from; it keeps a copy to start again.
struct TtlFigureSetup {
    TtlFigureSetup() : m_mob(-1), m_unkc0(0), m_place(-1) {}

    int m_mob;                      // -1 for none
    TtlFigureRecord m_record;       // +0x04
    TtlFigureStats m_stats;         // +0x1c
    TtlSkillList m_skill_lists[4];  // +0x30
    TtlFigureCounts m_counts;       // +0xb0
    int m_unkc0;
    int m_place;                    // +0xc4
};
static_assert(sizeof(TtlFigureSetup) == 0xc8, "last member of TtlFigure");

// A skill that works on a figure at the moment.
struct TtlActiveSkill {
    int m_unk00;                 // the figure that it comes from
    TtlSkillKey m_skill;
    int m_turns;                 // +0x0c, -1 for no end
    int m_unk10;
    std::vector<int> m_figures;  // +0x18 GUESS
};
static_assert(sizeof(TtlActiveSkill) == 0x30, "element size");

struct TtlFigure {
    int GetMob();                  // folded: 0x1400ba720
    int GetCharacter();            // folded: 0x1400431e0
    int GetStartForm();                 // folded: 0x1401131a0, -1 for none
    TtlFigureRecord* GetRecord();  // folded: 0x1401074d0
    int Func90A3D0();              // 0x14090a3d0, whether it is the fighter of its team
    float Func909D00();        // 0x140909d00, percent
    int GetVfx();              // 0x140909ac0, the index of its effect less 1
    int GetPlace();            // folded: 0x140043140
    int Func90A1F0();          // 0x14090a1f0, whether it has value left
    int Func90A360();          // 0x14090a360, whether there is such a figure
    int Func90A410();          // 0x14090a410, whether it is one of the other five
    int HasSkill(int skill);  // 0x14090a220
    void SetPlace(int place);      // folded: 0x14007d760
    int GetValue();                // folded: 0x140046ee0
    int GetMaxValue();             // folded: 0x140047740
    int GetLevel();                // folded: 0x1402b53c0
    int Func9099F0(int skill);     // 0x1409099f0
    int Func90A380();              // 0x14090a380, whether it stands on the board
    int GetPosition();             // 0x140909ae0, where it stands on the board of its team, or -1
    int GetTeam();                 // 0x140909cf0
    void RemoveSkill(int skill);   // 0x14090a510
    TtlSkillList* GetSkillList(int index);    // 0x140909b00
    TtlSkillRange* GetSkillRange(int index);  // 0x140909b90
    const TtlSkillRecord* GetSkillRecord(int index, int unk1);  // 0x140909bc0

    TtlFigure();                              // 0x1409081f0
    void Func908700(int mob, const TtlSkillKey& skill);  // 0x140908700, not read
    void Clear();                             // 0x140908d20
    void ClearActiveSkills();                 // 0x140908e70
    void RemoveSkillsOfOtherTeam();           // 0x140908ea0
    void CopyTo(TtlFigure* other);            // 0x1409090b0
    void CopySkillsTo(TtlFigure* other);      // 0x1409091a0
    void CountUnkD8();                        // 0x1409092f0
    void CountUnkD9();                        // 0x140909300
    int TakeValue(int amount);                // 0x140909310, returns what was taken
    int GetTeamNumber();                      // 0x1409093d0, 1 or 2
    float GetRate64();                        // 0x1409093e0
    int GetChange2C();                        // 0x1409094a0
    float GetRate68();                        // 0x1409094b0
    int GetChange30();                        // 0x140909570
    std::vector<int>* GetSkillFigures(int skill);   // 0x140909580
    int GetChange34();                        // 0x140909620
    float GetChange(int kind);                // 0x140909630
    float GetRate6C();                        // 0x140909950
    void UpdateTurns();                       // 0x14090a670
    void UpdateStats();                       // 0x14090afb0, not read
    int Func909350(int amount);               // 0x140909350, returns what was taken
    void Func909370(int index, unsigned int skill);  // 0x140909370, takes one off the uses of a skill
    int GetUnk22();                           // 0x140909a90
    int GetUnk20();                           // 0x140909aa0
    int IsFirstTeam();                        // 0x140909ab0
    int GetUnkD8();                           // 0x140909c00
    int GetUnkD9();                           // 0x140909c10
    TtlSkillList* GetSkillListForUse(int index);     // 0x140909c20
    int GetUnk4D();                           // 0x140909cb0
    int GetUnk4E();                           // 0x140909cc0
    int GetUnk4C();                           // 0x140909cd0
    int GetUnk4F();                           // 0x140909ce0
    int AddValue(int amount);                 // 0x140909d40, returns what was added
    void SetUp(const TtlFigureSetup* setup);  // 0x140909d90
    void Func90A1B0();                        // 0x14090a1b0
    int Func90A200();                         // 0x14090a200
    int HasSkillOf(int skill, int unk00);     // 0x14090a2c0
    int HasSkillList(int index);              // 0x14090a3b0
    int CanUseSkill(int index);               // 0x14090a460
    void SetSkillUsed(int index, unsigned int skill);  // 0x14090a600
    void SetPosition(int position);           // 0x14090a650

private:
    // GUESS: what GetVfx and Func90A360 compare.
    enum State { STATE_NONE = 0, STATE_STANDING = 1, STATE_DOWN = 2 };

    int m_mob;                               // +0x000 0 to 5 and 6 to 11 for the two teams
    int m_state;                             // +0x004
    int m_place;                             // +0x008
    TtlFigureRecord m_record;                // +0x00c
    int m_unk024;
    TtlFigureStats m_stats;                  // +0x028 as they are now
    TtlFigureStats m_base_stats;             // +0x03c as set up
    int m_unk050;                            // GUESS: the value that is left after planned damage
    TtlSkillList m_skill_lists[4];           // +0x058
    TtlFigureCounts m_counts;                // +0x0d8
    std::deque<TtlActiveSkill> m_active_skills;  // +0x0e8
    TtlFigureSetup m_setup;                  // +0x110
};
static_assert(sizeof(TtlFigure) == 0x1d8, "element size");

// Figures are counted through: 0 and 6 are the fighters of the teams, 1 to 5
// and 7 to 11 their other figures.
int IsPosition(int position);          // 0x14090a1d0
int IsMobOfSecondTeam(int mob);        // 0x14090a1e0
int IsLeaderMob(int mob);              // 0x14090a3f0
int IsMemberMob(int mob);              // 0x14090a430
int GetOtherTeam(int team);            // 0x14090a450
int IsSameTeam(int mob1, int mob2);    // 0x14090a4a0
int IsFigure(int mob);                 // 0x14090a4f0

// The places of both teams. A position is 0 to 2 in the front row and 3 to 5 in
// the back row, -1 for none; the column is the position modulo 3.
struct TtlBoard {
    void CopyTo(TtlBoard* board) const;       // 0x14090b4d0
    int GetFigureBehind(int team, int position);   // 0x14090b590
    int GetFigure(int team, int position);    // 0x14090b5d0, -1 for none
    int CountPlaced(int team);                // 0x14090b600
    int GetFigureBefore(int team, int position);   // 0x14090b670
    int FindPosition(int team, int figure);   // 0x14090b6b0
    void GetRow(int team, int position, int* figures);     // 0x14090b6e0, three
    int GetFigureAfter(int team, int position);    // 0x14090b750, the next one in the row
    int GetFigureAhead(int team, int position);    // 0x14090b7a0, the one before it in the row
    void GetColumn(int team, int position, int* figures);  // 0x14090b810, two
    void Clear();                             // 0x14090b890
    int HasFigureBehind(int team, int position);   // 0x14090b950
    int Func90B990(int team, int position);   // 0x14090b990, whether a figure is there
    int HasFigureBefore(int team, int position);   // 0x14090b9c0
    int IsRowComplete(int team, int position);     // 0x14090ba00
    int HasFigureAfter(int team, int position);    // 0x14090ba70
    int HasFigureAhead(int team, int position);    // 0x14090bad0
    int IsColumnComplete(int team, int position);  // 0x14090bb20

    int m_figures[2][6];  // -1 for none
};
static_assert(sizeof(TtlBoard) == 0x30, "copied as a whole");

// A position beside another one, or -1.
int GetPositionBehind(int position);  // 0x14090b4f0
int GetPositionBefore(int position);  // 0x14090b510
int GetPositionAhead(int position);   // 0x14090b530
int GetPositionAfter(int position);   // 0x14090b560

// Places are the positions of both teams with the bench: 0 to 11 and 12 to 23.
int GetPlaceAt(int team, int position);  // 0x14090b650
int GetTeamOfPlace(int place);           // 0x14090b7f0
int Func90B8F0(int place);               // 0x14090b8f0, whether it belongs to team 0
int Func90B900(int position);            // 0x14090b900, back row
int Func90B920(int position);            // 0x14090b920, second column
int IsBench(int place);                  // 0x14090bba0
int Func90BBC0(int position);            // 0x14090bbc0, front row
int Func90BBE0(int position);            // 0x14090bbe0, first column
int IsLastColumn(int position);          // 0x14090bc10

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
    int Func9196E0(int team);        // 0x1409196e0
    int Func919790(int mob, const TtlSkillId& skill, int timing);  // 0x140919790
    int HasSpecialAttack(int mob);   // 0x1409198d0
    void SetSkipRequest(int unk0, int unk1);  // 0x140919d30
    void SetSkippable(int skippable);         // 0x140919d40
    void Func91A5C0();               // 0x14091a5c0
    void Func91A7C0();               // 0x14091a7c0
    void Func91BF70();               // 0x14091bf70
    std::deque<int>* GetFigures(int team);  // 0x1409181b0
    TtlFigure (&GetAllFigures())[14];  // 0x140918210
    TtlFigure* GetFigure(int mob);     // 0x1409181d0
    const TtlFigureMaster* Func918250(int mob);  // 0x140918250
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
    int Func919460();                // 0x140919460
    static int GetOffset(int position);  // 0x140918720
    int GetPicked();                 // 0x1409187c0, the figure that is moved, or -1
    int Func9187B0();                // 0x1409187b0
    TtlTdbData* Func918AB0();        // 0x140918ab0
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
    void Func1B7ED0();                    // 0x1401b7ed0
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
    Battle::TtlHudCommand m_guide;                  // +0x23af0
    Battle::TtlHudCommandSkip m_skip_guide;         // +0x23b10
    Battle::TtlHudCutIn m_cut_in;                   // +0x23c70
    Battle::TtlHudDamage m_damage;                  // +0x23cb0
    unsigned char m_unk23e28[8];
    Battle::TtlHudBlocker m_blocker;                // +0x23e30
    unsigned char m_unk23e38[0xb88];
    Battle::TtlHudTimer m_timer;                    // +0x249c0
    unsigned char m_unk249c1[0x9f];
    Battle::TtlHudTurn m_turn;                      // +0x24a60
    unsigned char m_unk24a68[0x38];
    Battle::TtlHudWindow m_window;                  // +0x24aa0
    unsigned char m_unk24ac0[0xa0];
    Battle::TtlHudDetailWindow m_detail_window;     // +0x24b60
    Battle::TtlHudFigureInfo m_figure_info;         // +0x24e40
    unsigned char m_unk24e48[0xde8];
    Battle::TtlBtlHudProjection m_projection;       // +0x25c30
    Battle::TtlHudFight m_fight;                    // +0x25cc0
    unsigned char m_unk25cc8[0x850];
    Battle::TtlHudCardDetail m_card;                // +0x26518
    unsigned char m_unk26520[0x20];
    Battle::TtlBtlHudMiniGame m_minigame;           // +0x26540
    Battle::TtlHudTeamBoard m_boards[2];            // +0x27100
    Battle::TtlBtlHudGenkiAtk m_genki;              // +0x27230
    Battle::TtlBtlHudLoadVs m_load;                 // +0x27760
    unsigned char m_unk27768[0x8];
    Battle::TtlBtlHudPursuit m_command;             // +0x27770
    Battle::TtlBtlHudSkill m_action_card;           // +0x279d0
    Battle::TtlHudCommandTimer m_command_timer;     // +0x27a28
    unsigned char m_unk27a30[0x80];
    Battle::TtlBtlHudImage m_image;                 // +0x27ab0
    Battle::TtlBtlHudTeamDecision m_team_decision;  // +0x27c70
    unsigned char m_unk27c78[0x30];
    Battle::TtlBtlHudHint m_hint;                   // +0x27ca8
    unsigned char m_unk27cc0[0x20];
    Battle::TtlBtlHudCmnDialog m_dialog;            // +0x27ce0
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
    void SetValueC8(int value);    // 0x1401580d0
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
    unsigned char m_unk4a60[0x24c0];
    int m_current_stage;             // +0x6f20
    int m_unk6f24;                   // +0x6f24
    int m_loading_stage;             // +0x6f28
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
