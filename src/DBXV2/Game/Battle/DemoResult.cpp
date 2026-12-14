#include "XG/Heap.h"
#include "XG/HeapManager.h"
#include <cstring>
#include <vector>
#include <algorithm>
#include "Eva/EmMath.h"
#include "Game/Battle/DemoResult.h"
#include "Game/Common/FrameTiming.h"
#include "Game/Common/ScrFade.h"

namespace XG { namespace Game { namespace Battle {

using Eva::EmVector;
using Eva::EmMathConst;

// GUESS: all names below are views of objects only partly recovered.

// Random source at +0x90 of a character; slot 4 returns [0, 1).
class DrRandom {
public:
    virtual void vf00(); virtual void vf01(); virtual void vf02(); virtual void vf03();
    virtual float Random();
};

// A character's status block at +0xb0 (bit 0 of its first byte: in play).
struct DrCharaStatus {
    unsigned char flags;
    int Func118440();   // sub_140118440
    float Func0c90d0(); // sub_1400c90d0 (distance used to pick the camera target)
};

class DrCharaPart {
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
    virtual void vf48(); virtual void vf49(); virtual void vf50();
    virtual void vf51(int mode, float value);
};

struct DrCharaPart2;
void sub_1402a08e0(DrCharaPart2* part, int value);

// A battle character (Battle system slot).
class DrChara {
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
    virtual void vf60(); virtual void vf61(); virtual void vf62();
    virtual void Hide();          // slot 63
    virtual void Show(int show);  // slot 64
    virtual int IsHidden();       // slot 65

    void Func0c4570(int value);         // sub_1400c4570
    void SetMotion(int motion);         // sub_1400c3be0
    void SetPosition(const EmVector& pos, int mode);    // sub_1400d9290
    void SetDirection(const EmVector& dir, int mode);   // sub_1400d8e90
    void Func0e7950(float value, int mode);             // sub_1400e7950
    int Func0cf790();                   // sub_1400cf790

    unsigned char m_unknown008[0x68 - 0x08];
    int m_unk68;
    unsigned char m_unknown06c[0x90 - 0x6c];
    DrRandom m_random90;
    unsigned char m_unknown098[0xb0 - 0x98];
    DrCharaStatus m_statusb0;
    unsigned char m_unknown0b4[0x3b0 - 0xb4];
    int m_variant3b0;
    unsigned char m_unknown3b4[0x4d8 - 0x3b4];
    DrCharaPart* m_part4d8;
    unsigned char m_unknown4e0[0x11b8 - 0x4e0];
    DrCharaPart2* m_part11b8;
    unsigned char m_unknown11c0[0x27c4 - 0x11c0];
    int m_unk27c4;
};

struct DrSelect {
    int GetIndex();  // nt_training_qol_140092050: the local player's slot
};

// One player of the battle settings, 0x1f0 bytes.
struct DrPlayer {
    int m_chara00;
    unsigned char m_unknown04[0x0c];
    int m_team10;
    unsigned char m_unknown14[0x1e0 - 0x14];
    int m_partner1e0;
    unsigned char m_unknown1e4[0x1f0 - 0x1e4];
};

// Battle settings (dat_14157f2b8, and a copy at +0x6c of the battle system).
struct DrSettings {
    unsigned char m_unknown00[0x10];
    DrSelect m_select10;
    int m_mode14;
    unsigned char m_unknown18[0x3c - 0x18];
    int m_unk3c;
    int m_unk40;
    unsigned char m_unknown44[0x7c - 0x44];
    DrPlayer m_players7c[14];
};

struct DrTimer {
    int GetValue18();  // shared_vfunc_14017AAE0 (ICF +0x18 getter)
};

struct DrHudResult {  // battle scene +0x1ac38
    int Func1cae00();          // sub_1401cae00
    void Func1caf90();         // sub_1401caf90
    void Func1caef0();         // sub_1401caef0
    void Begin();              // sub_1401cae30
    void End();                // sub_1401cae40
    void Set(int index, void* data);  // sub_1401cafa0
};

struct DrHudBattle {  // battle scene +0x1b4a8
    void Func1adaa0();          // sub_1401adaa0
    void Func1adaf0();          // sub_1401adaf0
    int Func1ad5f0();           // sub_1401ad5f0
    void Func1ad970(int kind);  // sub_1401ad970
    void SetCamera(int kind);   // sub_1401ad7e0
};

struct DrScene {
    unsigned char m_unknown00000[0x1ac38];
    DrHudResult m_result1ac38;
    unsigned char m_unknown1ac39[0x1b4a8 - 0x1ac39];
    DrHudBattle m_battle1b4a8;
};

struct DrResultTable;
struct DrRanking {
    int Func1a2920(int team, int value);  // sub_1401a2920
    int Func1a2830();                     // sub_1401a2830
};
struct DrStorage {
    int GetUnkEC();  // ?GetUnkEC@CStorage@ao@XG@@UEBAHXZ (ICF)
};
struct DrScoreInfo {
    unsigned char m_unknown000[0x204];
    int m_ids204[14];
};
struct DrScoreManager;
DrScoreInfo* sub_1402314b0(DrScoreManager* manager);
DrResultTable* sub_14018b820(DrScoreManager* manager);

struct DrBattleSystem {
    int GetTeam(int index);           // sub_140155020
    int IsGbb();                      // sub_140155f70
    int Func155f80();                 // sub_140155f80
    int Func155dd0();                 // sub_140155dd0
    int GetKoIndex();                 // sub_140154cd0
    DrChara* Func154cf0(int index);   // sub_140154cf0
    void Func154f10(int* first, int* second);  // sub_140154f10
    int Func156480(int id, int index);         // sub_140156480
    void Func1565a0(int a, int b, int c);      // sub_1401565a0
    void Func157770();                         // sub_140157770

    DrChara* GetSlot(int index) {
        if (static_cast<unsigned int>(index) < 14) {
            return m_slots3a58[index];
        }
        return nullptr;
    }
    DrTimer* GetTimer() { return &m_timer58; }

    unsigned char m_unknown0000[0x58];
    DrTimer m_timer58;
    unsigned char m_unknown0059[0x6c - 0x59];
    DrSettings m_settings6c;
    unsigned char m_unknown1c08[0x3a58 - 0x6c - sizeof(DrSettings)];
    DrChara* m_slots3a58[14];
    DrChara* m_chara3ac8;
    unsigned char m_unknown3ad0[0x4a58 - 0x3ad0];
    DrScene* m_scene4a58;
    unsigned char m_unknown4a60[0x4a88 - 0x4a60];
    DrScoreManager* m_score4a88;
    unsigned char m_unknown4a90[0x4c80 - 0x4a90];
    DrStorage m_storage4c80;
    unsigned char m_unknown4c81[0xd5e0 - 0x4c81];
    DrRanking m_rankingd5e0;
};

struct DrCamera {
    void Func0b9960(int kind, float value, int flag);  // sub_1400b9960
    void SetTarget(DrChara* chara);                    // sub_1400b8ca0
    void Func0b8b30(int kind, float a, float b);       // sub_1400b8b30
    void Func0b8d30(int kind);                         // sub_1400b8d30
};

struct DrMatchManager {
    void* Func813f80(int index);  // sub_140813f80
    int Func80ef10();             // sub_14080ef10

    bool IsLobbyTop() const {
        int state = m_state0a0;
        bool top = false;
        if (state < 0x13) {
            top = state == 0;
        }
        return top;
    }
    bool IsFlag5() const { return (static_cast<unsigned int>(m_flagsc8) >> 5) & 1; }

    unsigned char m_unknown000[0xa0];
    int m_state0a0;
    unsigned int m_member0a4;
    unsigned char m_unknown0a8[0xc8 - 0xa8];
    unsigned __int64 m_flagsc8;
    unsigned char m_unknown0d0[0x908 - 0xd0];
    void* m_party908;
    unsigned char m_unknown910[0x930 - 0x910];
    void* m_room930;
};
int sub_1400c9340(void* member);
int sub_1408063d0(void* room, int index);
int sub_1407ca470(void* party);

// File tables (count at +0x08, data offset at +0x0c).
struct DrFileTable {
    unsigned char m_unknown00[8];
    int m_count08;
    unsigned int m_offset0c;

    unsigned char* GetData(unsigned int min_offset) {
        if (m_count08 <= 0) {
            return nullptr;
        }
        if (m_offset0c < min_offset) {
            return nullptr;
        }
        return reinterpret_cast<unsigned char*>(this) + m_offset0c;
    }
};
struct DrResultTable : DrFileTable {};
struct DrResultEntry {  // 0x6c bytes
    int m_id00;
    unsigned char m_unknown04[0x40];
    unsigned char m_data44[0x6c - 0x44];
};
struct DrMotionEntry {  // 0x310 bytes
    unsigned char m_unknown000[0x30];
    int m_motion30;
    unsigned char m_unknown034[0x310 - 0x34];
};
struct DrFileManager {
    DrFileTable* GetTable(int kind);  // nt_ki_blast_type_14086AA60
};
struct DrCharaInfo {
    DrCharaInfo* Get();          // ret_this_140020B50
    short Func8291a0(int kind);  // sub_1408291a0
};
struct DrCharaInfoManager {
    DrCharaInfo* Find(int chara);  // nt_multi_accessory_phase0_140828B40
};

int sub_140817920();
int sub_140818d10();
void sub_1403641e0(int first, int last, int value);
void sub_140032a20(char* output, const char* format, ...);
void* sub_140279a10(const char* name, int flags, EmVector* pos, EmVector* dir);
int sub_1401441c0(const EmVector* from, const EmVector* to, int mask, EmVector* hit, void* out);

extern DrBattleSystem* g_1415681c0;
extern DrSettings* g_14157f2b8;
extern DrMatchManager* g_1415681b8;
extern DrCamera* g_14157f168;
extern Common::ScrFade* g_141568230;
extern DrFileManager* g_141568308;
extern DrCharaInfoManager* g_141568310;
extern int g_14157f9c0;  // base motion id

// GUESS: the ICF cos(90 degrees) constant used to turn a direction sideways.
static const float kCos90 = 1.2167964e-08f;

namespace {

// Step tables (.rdata): the default, the TTL variant, the variant for result
// kinds 3..5 and the online variant.
const IDemo::Step s_steps[DemoResult::kStepCount] = {
    {-1.0f, -1, "Wait"},       {0.1f, 2, "Ko"},          {1.0f, 3, "KoStop"},
    {0.7f, 4, "KoSlow"},       {0.7f, 5, "FadeOut"},     {0.2f, 6, "HenshinWait"},
    {0.5f, 7, "FadeWait"},     {1.0f, 8, "FadeIn"},      {3.05f, 10, "Main"},
    {-1.0f, -1, "Evaluate"},   {-1.0f, -1, "End"},
};
const IDemo::Step s_steps_short[DemoResult::kStepCount] = {
    {-1.0f, -1, "Wait"},       {2.0f, 4, "Ko"},          {-1.0f, -1, "KoStop"},
    {-1.0f, -1, "KoSlow"},     {2.0f, 5, "HenshinWait"}, {0.2f, 6, "FadeOut"},
    {0.5f, 7, "FadeWait"},     {1.0f, 8, "FadeIn"},      {3.05f, 10, "Main"},
    {-1.0f, -1, "Evaluate"},   {-1.0f, -1, "End"},
};
const IDemo::Step s_steps_online[DemoResult::kStepCount] = {
    {-1.0f, -1, "Wait"},       {2.0f, 8, "Ko"},          {-1.0f, -1, "KoStop"},
    {-1.0f, -1, "KoSlow"},     {-1.0f, -1, "HenshinWait"}, {-1.0f, 6, "FadeOut"},
    {-1.0f, 7, "FadeWait"},    {-1.0f, 8, "FadeIn"},     {3.05f, 10, "Main"},
    {-1.0f, -1, "Evaluate"},   {-1.0f, -1, "End"},
};
const IDemo::Step s_steps_ttl[DemoResult::kStepCount] = {
    {-1.0f, -1, "Wait"},       {2.0f, 4, "Ko"},          {-1.0f, -1, "KoStop"},
    {-1.0f, -1, "KoSlow"},     {0.7f, 6, "FadeOut"},     {-1.0f, -1, "HenshinWait"},
    {0.5f, 7, "FadeWait"},     {1.2f, 8, "FadeIn"},      {3.05f, 9, "Main"},
    {-1.0f, 10, "Evaluate"},   {-1.0f, -1, "End"},
};

inline Common::ScrFade::Color MakeColor(unsigned int rgba) {
    Common::ScrFade::Color color;
    color.rgba = rgba;
    return color;
}

// Result kinds 3..5 skip the KO slow motion.
inline bool IsShortType(int type) {
    switch (type) {
    case 3: case 4: case 5:
        return true;
    }
    return false;
}

inline DrScene* GetScene() {
    return g_1415681c0->m_scene4a58;
}

}  // namespace

// Puts one character at its result position, standing on the ground.
struct DrPlaceChara {
    void operator()(DrChara* chara, EmVector& pos, const EmVector& dir, int motion) const;  // 0x14017d2b0
};


void DrPlaceChara::operator()(DrChara* chara, EmVector& pos, const EmVector& dir, int motion) const {
    DrTimer* timer = g_1415681c0->GetTimer();
    chara->m_unk68 = 0;
    if (timer) {
        chara->Func0c4570(0);
        EmVector hit = EmMathConst::vZero;
        EmVector from = pos;
        EmVector to = pos;
        to.y += -1.0f;
        from.y += 1.0f;
        if (sub_1401441c0(&from, &to, 0x1f, &hit, nullptr)) {
            pos.y = hit.y;
        }
        chara->SetMotion(g_14157f9c0 + motion);
    }
    chara->SetPosition(pos, 0);
    chara->SetDirection(dir, 1);
    chara->Func0e7950(0.0f, 0);
    if (chara->m_part4d8) {
        chara->m_part4d8->vf51(0, 0.0f);
    }
    if (chara->m_part11b8) {
        sub_1402a08e0(chara->m_part11b8, 1);
    }
}

inline DemoResult::DemoResult() : m_type28(5) {
    memset(m_work30, 0, sizeof(m_work30));
    m_steps08 = s_steps;
    m_count10 = kStepCount;
}

DemoResult* DemoResult::Create() {
    return new (nullptr, -1, nullptr) DemoResult();
}

void DemoResult::SetType(int type) {
    m_type28 = type;
}

void DemoResult::Start() {
    m_next18 = kKo;
    if (sub_140817920()) {
        m_steps08 = s_steps_ttl;
        return;
    }
    switch (m_type28) {
    case 3: case 4: case 5:
        m_steps08 = s_steps_short;
        return;
    }
    if (g_14157f2b8->m_mode14 == 1) {
        m_steps08 = s_steps_online;
        if (sub_140818d10() && m_type28 != 1) {
            m_next18 = kMain;
        }
    }
}

void DemoResult::Leave(int step) {
    switch (step) {
    case kWait: LeaveWait(); break;
    case kKo: LeaveKo(); break;
    case kKoStop: LeaveKoStop(); break;
    case kKoSlow: LeaveKoSlow(); break;
    case kFadeOut: LeaveFadeOut(); break;
    case kHenshinWait: LeaveHenshinWait(); break;
    case kFadeWait: LeaveFadeWait(); break;
    case kFadeIn: LeaveFadeIn(); break;
    case kMain: LeaveMain(); break;
    case kEvaluate: LeaveEvaluate(); break;
    case kEnd: LeaveEnd(); break;
    }
}

void DemoResult::LeaveEvaluate() {
    if (DrScene* scene = GetScene()) {
        scene->m_result1ac38.Func1caef0();
    }
}

void DemoResult::LeaveFadeOut() {
    g_1415681c0->Func157770();
    g_14157f168->Func0b9960(0x1c, -1.0f, 0);
}

void DemoResult::LeaveFadeWait() {
    if (sub_140817920()) {
        PlaceForResult();
    }
}

void DemoResult::LeaveKoSlow() {
    Common::SetFrameDeltaScale(1.0f);
}

void DemoResult::LeaveKoStop() {
    if (DrScene* scene = GetScene()) {
        scene->m_battle1b4a8.Func1adaa0();
    }
    if (g_1415681c0) {
        g_1415681c0->Func1565a0(0, 0, 0);
    }
}

void DemoResult::LeaveMain() {
    DrScene* scene = GetScene();
    if (g_14157f2b8->m_mode14 == 1) {
        sub_1403641e0(0x24, 0xaf, 10);
    }
    if (scene) {
        scene->m_battle1b4a8.Func1adaf0();
    }
}

void DemoResult::Enter(int step) {
    switch (step) {
    case kWait: EnterWait(); break;
    case kKo: EnterKo(); break;
    case kKoStop: EnterKoStop(); break;
    case kKoSlow: EnterKoSlow(); break;
    case kFadeOut: EnterFadeOut(); break;
    case kHenshinWait: EnterHenshinWait(); break;
    case kFadeWait: EnterFadeWait(); break;
    case kFadeIn: EnterFadeIn(); break;
    case kMain: EnterMain(); break;
    case kEvaluate: EnterEvaluate(); break;
    case kEnd: EnterEnd(); break;
    }
}

void DemoResult::EnterEnd() {
    DrBattleSystem* system = g_1415681c0;
    if (system->IsGbb()) {
        g_14157f168->Func0b8d30(0x10);
    }
    if (system->m_storage4c80.GetUnkEC()) {
        Common::ScrFade* fade = g_141568230;
        if (fade->IsDrawable() && fade->IsFadeOutFinished()) {
            fade->SetDuration(30.0f);
            fade->StartFadeIn();
        }
    }
    m_flags1c |= 1;
}

void DemoResult::EnterEvaluate() {
    DrBattleSystem* system = g_1415681c0;
    DrScene* scene = system->m_scene4a58;
    if (!scene) {
        SetNext(kEnd);
        return;
    }
    if (!sub_140817920()) {
        SetNext(kEnd);
        return;
    }
    DrScoreManager* manager = system->m_score4a88;
    DrScoreInfo* info = sub_1402314b0(manager);
    std::vector<int> players{system->m_settings6c.m_select10.GetIndex()};
    int team = system->GetTeam(system->m_settings6c.m_select10.GetIndex());
    for (int i = 0; i < 6; ++i) {
        if (i != system->m_settings6c.m_select10.GetIndex() && team == system->GetTeam(i)) {
            players.push_back(i);
        }
    }
    DrHudResult* hud = &scene->m_result1ac38;
    hud->Begin();
    DrResultTable* table = sub_14018b820(manager);
    if (table) {
        unsigned char* data = table->GetData(0x20);
        for (int i = 0; i < table->m_count08; ++i) {
            DrResultEntry* entry = reinterpret_cast<DrResultEntry*>(data + 8) + i;
            for (int j = 0; j < players.size(); ++j) {
                if (entry->m_id00 == info->m_ids204[players[j]]) {
                    hud->Set(j, entry->m_data44);
                }
            }
        }
        hud->End();
    }
}

void DemoResult::EnterFadeIn() {
    Common::ScrFade* fade = g_141568230;
    fade->SetSubScene(0x2a);
    fade->SetColor(MakeColor(0xffffffff));
    fade->SetDuration(60.0f);
    fade->StartFadeIn();
}

void DemoResult::EnterFadeOut() {
    Common::ScrFade* fade = g_141568230;
    fade->SetSubScene(0x2a);
    fade->SetColor(MakeColor(0xffffffff));
    fade->SetDuration(30.0f);
    fade->StartFadeOut();
}

void DemoResult::EnterFadeWait() {
    DrBattleSystem* system = g_1415681c0;
    if (!system->IsGbb()) {
        PlaceTeams();
    }
    DrCamera* camera = g_14157f168;
    int show = 1;
    camera->Func0b9960(0x1c, -1.0f, 0);
    DrChara* leader = system->m_chara3ac8;
    int win = 1;
    if (!system->Func155dd0() && !system->Func155f80()) {
        if (leader) {
            int index = system->m_settings6c.m_select10.GetIndex();
            if (system->GetSlot(index)->m_statusb0.Func118440()) {
                int variant = system->GetSlot(index)->m_variant3b0;
                if (variant <= 13) {
                    index = variant;
                }
            }
            if (system->Func156480(*reinterpret_cast<int*>(reinterpret_cast<unsigned char*>(leader) + 0x44), index)) {
                win = 0;
            }
        }
        camera->SetTarget(system->GetSlot(system->m_settings6c.m_select10.GetIndex()));
    } else {
        int first = -1;
        int second = -1;
        system->Func154f10(&first, &second);
        if (system->Func155f80()) {
            DrChara* a = system->Func154cf0(0);
            DrChara* b = system->Func154cf0(win);
            if (a) {
                first = *reinterpret_cast<int*>(reinterpret_cast<unsigned char*>(a) + 0x44);
            }
            if (b) {
                second = *reinterpret_cast<int*>(reinterpret_cast<unsigned char*>(b) + 0x44);
            }
        }
        DrChara* target = system->GetSlot(first);
        DrChara* other = system->GetSlot(second);
        if (target) {
            if (other) {
                float a = target->m_statusb0.Func0c90d0();
                float b = other->m_statusb0.Func0c90d0();
                if (!(a > b) && b > a) {
                    target = other;
                }
            }
        } else {
            target = other ? other : leader;
        }
        if (target) {
            camera->SetTarget(target);
        } else {
            show = 0;
        }
    }
    int online = 0;
    if (g_14157f2b8->m_mode14 != 1) {
        if (show) {
            camera->Func0b9960(win ? 0x1d : 0x1e, 1.0f, 0);
        }
        online = 1;
    }
    if (system->IsGbb()) {
        camera->Func0b9960(0x1f, 1.0f, 0);
        camera->Func0b8b30(0x10, 0.0f, 0.0f);
    } else if (!online) {
        return;
    }
    for (int i = 0; i < 14; ++i) {
        if (DrChara* chara = system->m_slots3a58[i]) {
            chara->m_unk27c4 = 0;
        }
    }
}

void DemoResult::EnterKo() {
    if (IsShortType(m_type28) || g_14157f2b8->m_mode14 == 1) {
        SetResultCamera();
    }
}

void DemoResult::EnterKoSlow() {
    Common::SetFrameDeltaScale(0.3f);
    DrBattleSystem* system = g_1415681c0;
    if (!system) {
        return;
    }
    int index = system->GetKoIndex();
    DrChara* chara = index > -1 ? system->GetSlot(index) : nullptr;
    DrCamera* camera = g_14157f168;
    if (chara) {
        camera->SetTarget(chara);
    }
    camera->Func0b8b30(8, 0.0f, 0.0f);
    camera->Func0b9960(0x1c, 1.0f, 0);
}

void DemoResult::EnterKoStop() {
    SetResultCamera();
    if (g_1415681c0) {
        g_1415681c0->Func1565a0(1, 1, 0);
    }
}

void DemoResult::Execute(int step, float time) {
    switch (step) {
    case kWait: ExecuteWait(time); break;
    case kKo: ExecuteKo(time); break;
    case kKoStop: ExecuteKoStop(time); break;
    case kKoSlow: ExecuteKoSlow(time); break;
    case kFadeOut: ExecuteFadeOut(time); break;
    case kHenshinWait: ExecuteHenshinWait(time); break;
    case kFadeWait: ExecuteFadeWait(time); break;
    case kFadeIn: ExecuteFadeIn(time); break;
    case kMain: ExecuteMain(time); break;
    case kEvaluate: ExecuteEvaluate(time); break;
    case kEnd: ExecuteEnd(time); break;
    }
}

void DemoResult::ExecuteEvaluate(float time) {
    if (m_time20 > 5.0f) {
        DrScene* scene = GetScene();
        if (!scene->m_result1ac38.Func1cae00()) {
            scene->m_result1ac38.Func1caf90();
        } else {
            SetNext(kEnd);
        }
    }
}

void DemoResult::ExecuteKo(float time) {
    if (!sub_140817920()) {
        return;
    }
    for (int i = 0; i < 6; ++i) {
        DrMatchManager* manager = g_1415681b8;
        void* member = manager->Func813f80(i);
        if (!member) {
            continue;
        }
        int ready;
        if ((sub_1400c9340(member) & ~2) == 0) {
            ready = sub_1408063d0(manager->m_room930, i);
        } else {
            ready = sub_1407ca470(manager->m_party908);
        }
        if (ready) {
            m_time20 = 0.0f;
            return;
        }
    }
}

void DemoResult::ExecuteMain(float time) {
    if (m_time20 <= 1.0f) {
        return;
    }
    DrBattleSystem* system = g_1415681c0;
    DrScene* scene = system->m_scene4a58;
    if (!scene) {
        return;
    }
    DrHudBattle* hud = &scene->m_battle1b4a8;
    if (hud->Func1ad5f0()) {
        return;
    }
    DrSettings* settings = g_14157f2b8;
    int kind;
    if (settings->m_mode14 == 1) {
        DrMatchManager* manager = g_1415681b8;
        if (manager->IsLobbyTop()) {
            if (manager->m_member0a4 <= 2) {
                return;
            }
        } else if (manager->m_state0a0 == 12 || manager->m_state0a0 == 13) {
            // Players of the local team still in play.
            kind = 0;
            int count = 0;
            int team = settings->m_players7c[system->m_settings6c.m_select10.GetIndex()].m_team10;
            for (int i = 0; i < 14; ++i) {
                if (DrChara* chara = system->GetSlot(i)) {
                    if ((settings->m_unk40 == kind || !chara->Func0cf790()) && team == settings->m_players7c[i].m_team10) {
                        ++count;
                    }
                }
            }
            switch (m_type28) {
            case 0: case 3:
                if (count == 1) kind = 7;
                break;
            case 1: case 4:
                kind = 1;
                if (count == kind) kind = 8;
                break;
            case 2: case 5:
                kind = 2;
                break;
            default:
                return;
            }
            hud->Func1ad970(kind);
            return;
        }
        if (sub_140817920()) {
            int team = system->GetTeam(system->m_settings6c.m_select10.GetIndex());
            if (system->m_rankingd5e0.Func1a2920(team, 1)) {
                kind = 9;
            } else {
                kind = system->m_rankingd5e0.Func1a2830() ? 2 : 10;
            }
        } else {
            kind = (manager->m_flagsc8 & 0x30) ? 3 : 4;
        }
    } else {
        kind = 0;
        int count = 0;
        int team = settings->m_players7c[system->m_settings6c.m_select10.GetIndex()].m_team10;
        for (int i = 0; i < 14; ++i) {
            if (DrChara* chara = system->GetSlot(i)) {
                if ((settings->m_unk40 == kind || !chara->Func0cf790()) && team == settings->m_players7c[i].m_team10) {
                    ++count;
                }
            }
        }
        switch (m_type28) {
        case 0: case 3:
            if (settings->m_unk3c == kind && (settings->m_unk40 == kind || system->Func155dd0() != 1)) {
                if (count == 1) kind = 7;
            } else {
                kind = 5;
            }
            break;
        case 1: case 4:
            if (settings->m_unk3c == kind && (settings->m_unk40 == kind || system->Func155dd0() != 1)) {
                kind = 1;
                if (count == kind) kind = 8;
            } else {
                kind = 6;
            }
            break;
        case 2: case 5:
            kind = 2;
            break;
        default:
            return;
        }
    }
    hud->Func1ad970(kind);
}

// Lines both teams up facing each other (start positions from the stage,
// or a fallback row).
void DemoResult::PlaceTeams() {
    DrBattleSystem* system = g_1415681c0;
    int counts[3] = {};
    int order[14] = {};
    for (int i = 0; i < 14; ++i) {
        if (system->GetSlot(i)) {
            int team = system->m_settings6c.m_players7c[i].m_team10;
            if (static_cast<unsigned int>(team) > 2) {
                team = 0;
            }
            order[i] = counts[team]++;
        } else {
            order[i] = -1;
        }
    }
    for (int i = 0; i < 14; ++i) {
        DrChara* chara = system->GetSlot(i);
        if (!chara) {
            continue;
        }
        int team = system->m_settings6c.m_players7c[i].m_team10;
        int n = order[i];
        EmVector pos = EmMathConst::vW;
        EmVector dir = EmMathConst::vZ;
        if (team == 1) {
            char name[32] = {};
            sub_140032a20(name, "VS_INIT_POS_A_%d", n);
            if (!sub_140279a10(name, 0, &pos, &dir)) {
                pos.z = 20.0f;
                dir.z = -20.0f;
                pos.x = n * 2.0f - counts[1];
            }
        } else if (team == 2) {
            char name[32] = {};
            sub_140032a20(name, "VS_INIT_POS_B_%d", n);
            if (!sub_140279a10(name, 0, &pos, &dir)) {
                pos.z = -20.0f;
                dir.z = 20.0f;
                pos.x = n * 2.0f - counts[2];
            }
        } else {
            pos.x = 20.0f;
            dir.x = -20.0f;
            pos.z = n * 2.0f - counts[team];
        }
        chara->m_unk68 = 0;
        if (DrTimer* timer = system->GetTimer()) {
            chara->Func0c4570(0);
            int motion = 1;
            int own = timer->GetValue18() == system->m_settings6c.m_players7c[i].m_team10;
            EmVector hit = EmMathConst::vZero;
            EmVector from = pos;
            EmVector to = pos;
            from.y = pos.y + 1.0f;
            to.y = pos.y - 1.0f;
            if (sub_1401441c0(&from, &to, 0x1f, &hit, nullptr)) {
                pos.y = hit.y;
                motion = 0;
            }
            int type = m_type28;
            if (type == 2 || (type != 5 && !own)) {
                motion = motion ? 200 : 0x51;
            }
            chara->SetMotion(motion);
        }
        chara->SetPosition(pos, 0);
        chara->SetDirection(dir, 1);
        chara->Func0e7950(0.0f, 0);
        if (chara->m_part4d8) {
            chara->m_part4d8->vf51(0, 0.0f);
        }
        if (chara->m_part11b8) {
            sub_1402a08e0(chara->m_part11b8, 1);
        }
    }
}

static inline int GetMotion(int index) {
    if (DrFileTable* table = g_141568308->GetTable(13)) {
        if (DrMotionEntry* entry = reinterpret_cast<DrMotionEntry*>(table->GetData(0x10)) + index) {
            return entry->m_motion30;
        }
    }
    return 0;
}

// The TTL result: the local player in front, the team mates beside them, the
// rest out of view.
void DemoResult::PlaceForResult() {
    DrBattleSystem* system = g_1415681c0;
    DrSelect* select = &system->m_settings6c.m_select10;
    DrChara* self = system->GetSlot(select->GetIndex());
    int team = system->GetTeam(select->GetIndex());
    EmVector pos = EmMathConst::vW;
    EmVector dir = EmMathConst::vZ;
    std::vector<int> motions{3, 0x18, 0x34};
    DrRandom& random = self->m_random90;
    std::random_shuffle(motions.begin(), motions.end(), [&random](ptrdiff_t n) {
        return static_cast<unsigned int>(random.Random() * n);
    });
    if (self) {
        char name[32] = {};
        sub_140032a20(name, team == 1 ? "VS_INIT_POS_A_%d" : "VS_INIT_POS_B_%d", 0);
        if (!sub_140279a10(name, 0, &pos, &dir)) {
            pos.x = 0.0f;
            pos.z = 0.0f;
            dir.z = 0.0f;
        }
        DrPlayer& player = system->m_settings6c.m_players7c[select->GetIndex()];
        int own = system->GetTimer()->GetValue18() == player.m_team10;
        int type = m_type28;
        if (type == 2) {
            own = 0;
        } else if (type == 5) {
            own = 1;
        }
        DrCharaInfo* info = g_141568310->Find(player.m_chara00)->Get();
        int motion = 0;
        if (own) {
            if (info->Func8291a0(1) > -1) {
                motion = GetMotion(info->Func8291a0(1));
            }
        } else if (!motions.empty()) {
            int index = motions.back();
            motions.pop_back();
            motion = GetMotion(index);
        }
        DrPlaceChara()(self, pos, dir, motion);
    }
    float side = -1.0f;
    for (int i = 0; i < 14; ++i) {
        DrChara* chara = system->GetSlot(i);
        if (!chara || chara == self) {
            continue;
        }
        EmVector place = EmMathConst::vW;
        EmVector face = EmMathConst::vZ;
        DrPlayer& player = system->m_settings6c.m_players7c[i];
        if (player.m_team10 == team && (chara->m_statusb0.flags & 1)) {
            if (chara->IsHidden()) {
                chara->Show(1);
            }
            face = dir;
            place = pos;
            EmVector offset = EmMathConst::vZero;
            offset.x = dir.x * kCos90 - dir.z * 1.0f;
            offset.z = dir.x * 1.0f + dir.z * kCos90;
            float length = sqrtf(offset.x * offset.x + offset.y * offset.y + offset.z * offset.z);
            if (length != 0.0f) {
                offset.v = _mm_mul_ps(offset.v, _mm_set1_ps(1.0f / length));
            }
            place.v = _mm_add_ps(place.v, _mm_mul_ps(offset.v, _mm_set1_ps(side * 1.5f)));
            side = -side;
        } else {
            if (!chara->IsHidden()) {
                chara->Hide();
            }
            place.x = 20.0f;
            place.y = 40.0f;
            float z = i * 1.5f;
            place.z = z - z * 0.5f;
            face.x = -20.0f;
        }
        int own = system->GetTimer()->GetValue18() == player.m_team10;
        int type = m_type28;
        if (type == 2) {
            own = 0;
        } else if (type == 5) {
            own = 1;
        }
        int motion = 0;
        if (own) {
            int partner = player.m_partner1e0;
            if (partner > -1) {
                motion = GetMotion(partner);
            }
        } else if (!motions.empty()) {
            int index = motions.back();
            motions.pop_back();
            motion = GetMotion(index);
        }
        DrPlaceChara()(chara, place, face, motion);
    }
}

void DemoResult::SetResultCamera() {
    DrScene* scene = GetScene();
    if (!scene) {
        return;
    }
    DrSettings* settings = g_14157f2b8;
    int kind;
    if (settings->m_mode14 == 1) {
        DrMatchManager* manager = g_1415681b8;
        if (manager->IsLobbyTop() && manager->m_member0a4 <= 2) {
            return;
        }
        switch (m_type28) {
        case 0: case 2: case 3:
            kind = 2;
            break;
        case 1:
            if (manager->Func80ef10()) {
                return;
            }
            // fall through
        case 4: case 5:
            if (manager->IsFlag5()) {
                return;
            }
            kind = 4;
            break;
        default:
            return;
        }
    } else {
        int type = m_type28;
        if (settings->m_unk3c != 0) {
            if (type < 0) {
                return;
            }
            if (type <= 2) {
                kind = 2;
            } else if (type <= 5) {
                kind = 0;
            } else {
                return;
            }
        } else {
            switch (type) {
            case 0: case 2: kind = 2; break;
            case 1: kind = 4; break;
            case 3: case 4: case 5: kind = 0; break;
            default: return;
            }
        }
    }
    scene->m_battle1b4a8.SetCamera(kind);
}

}}}  // namespace XG::Game::Battle
