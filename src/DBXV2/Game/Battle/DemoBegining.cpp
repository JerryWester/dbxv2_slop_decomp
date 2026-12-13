#include "XG/Heap.h"
#include "XG/HeapManager.h"
#include <vector>
#include "Eva/EmMath.h"
#include "Game/Battle/DemoBegining.h"

namespace XG { namespace Game { namespace Battle {

using Eva::EmVector;
using Eva::EmMathConst;

// GUESS: all names below are views of objects only partly recovered.

class DbCharaPart {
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

struct DbMotionState {  // +0x11d0 of a character
    int Func0ef230();   // sub_1400ef230: the current motion has finished
};

// A battle character (Battle system slot).
struct DbChara {
    void Func0c4570(int value);                         // nt_awoken_skills_1400C4570
    void SetMotion(int motion);                         // nt_awoken_skills_1400C3BE0
    void SetPosition(const EmVector& pos, int mode);    // sub_1400d9290
    void SetDirection(const EmVector& dir, int mode);   // sub_1400d8e90

    unsigned char m_unknown0000[0xbc];
    int m_code0bc;  // character code id
    unsigned char m_unknown00c0[0x4d8 - 0xc0];
    DbCharaPart* m_part4d8;
    unsigned char m_unknown04e0[0x11d0 - 0x4e0];
    DbMotionState m_motion11d0;
    unsigned char m_unknown11d1[0x1288 - 0x11d1];
    int m_motion1288;
    unsigned char m_unknown128c[0x15c0 - 0x128c];
    int m_state15c0;
};

struct DbSelect {
    int m_unk00;
    int m_mode04;  // 1: online
    int GetIndex();    // nt_training_qol_140092050: the local player's slot
    int Func0928d0();  // sub_1400928d0
};

// One player of the battle settings, 0x1f0 bytes.
struct DbPlayer {
    unsigned char m_unknown00[0x10];
    int m_team10;
    unsigned char m_unknown14[0x1f0 - 0x14];
};

// Battle settings (dat_14157f2b8, and a copy at +0x6c of the battle system).
struct DbSettings {
    unsigned char m_unknown00[0x10];
    DbSelect m_select10;
    unsigned char m_unknown18[0x3c - 0x18];
    int m_unk3c;
    int m_unk40;
    unsigned char m_unknown44[0x7c - 0x44];
    DbPlayer m_players7c[14];
};

struct DbHudBattle {  // battle scene +0x1b4a8
    void Func1ad9c0(int kind);  // sub_1401ad9c0
    void Func1adb30();          // sub_1401adb30
};

struct DbScene {
    void Func1b4240(int id);          // sub_1401b4240
    void Func1b8dc0(int a, int b);    // sub_1401b8dc0

    unsigned char m_unknown00000[0x1b4a8];
    DbHudBattle m_battle1b4a8;
};

struct DbBattleSystem {
    int IsGbb();          // sub_140155f70
    int Func156190();     // XG::Game::Network::CLeaderboard::vf04 (ICF)
    int Func156500();     // shared_vfunc_140156500
    void Func1571d0();    // sub_1401571d0

    DbChara* GetSlot(int index) {
        if (static_cast<unsigned int>(index) < 14) {
            return m_slots3a58[index];
        }
        return nullptr;
    }

    unsigned char m_unknown0000[0x6c];
    DbSettings m_settings6c;
    unsigned char m_unknown1c08[0x3a58 - 0x6c - sizeof(DbSettings)];
    DbChara* m_slots3a58[14];
    unsigned char m_unknown3ac8[0x4a58 - 0x3ac8];
    DbScene* m_scene4a58;
};

struct DbCamera {
    int Func0b9260(int index);                  // sub_1400b9260
    int Func0b94f0(int kind);                   // sub_1400b94f0
    void Func0b8b30(int kind, float a, float b);  // sub_1400b8b30
};

struct DbEffectWork;
void sub_14020ef00(DbEffectWork* work, float time);
struct DbEffect {
    unsigned char m_unknown00[0x70];
    DbEffectWork* m_work70;
};

struct DbSound {
    void Func278590(int value);  // sub_140278590
};

int sub_140290000(const char* code);  // character code to id
void sub_140032a20(char* output, const char* format, ...);
void* sub_140279a10(const char* name, int flags, EmVector* pos, EmVector* dir);

extern DbBattleSystem* g_1415681c0;
extern DbSettings* g_14157f2b8;
extern DbCamera* g_14157f168;
extern DbSound* g_141568188;
extern void* g_1415827e8;
extern std::vector<DbEffect*> g_141587a58;

namespace {

const IDemo::Step s_steps[DemoBegining::kStepCount] = {
    {-1.0f, -1, "Wait"}, {2.2f, 2, "Main"}, {1.6f, 3, "Ready"}, {0.7f, 4, "Go"}, {-1.0f, -1, "End"},
};

}  // namespace

inline DemoBegining::DemoBegining() : m_started28(0), m_delay2c(0.0f), m_reset30(0), m_camera34(0) {
    m_steps08 = s_steps;
    m_count10 = kStepCount;
}

DemoBegining* DemoBegining::Create() {
    return new (nullptr, -1, nullptr) DemoBegining();
}

void DemoBegining::Start() {
    m_next18 = kMain;
}

void DemoBegining::Leave(int step) {
    switch (step) {
    case kWait: LeaveWait(); break;
    case kMain: LeaveMain(); break;
    case kReady: LeaveReady(); break;
    case kGo: LeaveGo(); break;
    case kEnd: LeaveEnd(); break;
    }
}

void DemoBegining::LeaveReady() {
    DbScene* scene = g_1415681c0->m_scene4a58;
    if (scene) {
        scene->m_battle1b4a8.Func1adb30();
    }
}

void DemoBegining::LeaveGo() {
    DbScene* scene = g_1415681c0->m_scene4a58;
    if (scene) {
        scene->m_battle1b4a8.Func1adb30();
    }
}

void DemoBegining::Enter(int step) {
    switch (step) {
    case kWait: EnterWait(); break;
    case kMain: EnterMain(); break;
    case kReady: EnterReady(); break;
    case kGo: EnterGo(); break;
    case kEnd: EnterEnd(); break;
    }
}

void DemoBegining::EnterEnd() {
    DbBattleSystem* system = g_1415681c0;
    for (int i = 0; i < 14; ++i) {
        if (DbChara* chara = system->GetSlot(i)) {
            int state = chara->m_state15c0;
            if (state != 1 && state != 13) {
                chara->Func0c4570(1);
            }
        }
    }
    m_flags1c |= 1;
    DbSelect* select = &system->m_settings6c.m_select10;
    if (select->m_mode04 == 1 && select->Func0928d0()) {
        return;
    }
    system->Func1571d0();
    DbScene* scene = system->m_scene4a58;
    scene->Func1b4240(0x5f);
    if (system->Func156500()) {
        scene->Func1b8dc0(1, 1);
    } else if (!system->Func156190()) {
        return;
    }
    if (DbSound* sound = g_141568188) {
        sound->Func278590(1);
    }
}

void DemoBegining::EnterGo() {
    DbScene* scene = g_1415681c0->m_scene4a58;
    if (!scene) {
        return;
    }
    DbSelect* select = &g_14157f2b8->m_select10;
    int kind = 1;
    if (select->m_mode04 == 1 && !select->Func0928d0()) {
        kind = 3;
    }
    scene->m_battle1b4a8.Func1ad9c0(kind);
}

void DemoBegining::EnterMain() {
    InitPositions();
}

void DemoBegining::EnterReady() {
    DbScene* scene = g_1415681c0->m_scene4a58;
    if (!scene) {
        return;
    }
    DbSelect* select = &g_14157f2b8->m_select10;
    int kind = 0;
    if (select->m_mode04 == 1 && !select->Func0928d0()) {
        kind = 2;
    }
    scene->m_battle1b4a8.Func1ad9c0(kind);
}

void DemoBegining::Execute(int step, float time) {
    switch (step) {
    case kWait: ExecuteWait(time); break;
    case kMain: ExecuteMain(time); break;
    case kReady: ExecuteReady(time); break;
    case kGo: ExecuteGo(time); break;
    case kEnd: ExecuteEnd(time); break;
    }
}

void DemoBegining::ExecuteMain(float time) {
    UpdateMain();
    if (!m_camera34) {
        return;
    }
    DbBattleSystem* system = g_1415681c0;
    DbChara* chara = system->GetSlot(system->m_settings6c.m_select10.GetIndex());
    if (!chara) {
        return;
    }
    static const int s_xab = sub_140290000("XAB");
    static const int s_xan = sub_140290000("XAN");
    static const int s_xam = sub_140290000("XAM");
    int code = chara->m_code0bc;
    if (code == s_xab || code == s_xan || code == s_xam) {
        DbCamera* camera = g_14157f168;
        if (camera->Func0b9260(0) == 2 && !camera->Func0b94f0(0x100)) {
            camera->Func0b8b30(0x100, 0.4f, 1.4f);
            m_camera34 = 0;
        }
    }
}

void DemoBegining::ExecuteReady(float time) {
    DbBattleSystem* system = g_1415681c0;
    for (int i = 0; i < 14; ++i) {
        if (DbChara* chara = system->GetSlot(i)) {
            if (chara->m_motion1288 == 0xd2 && chara->m_motion11d0.Func0ef230()) {
                chara->Func0c4570(1);
            }
        }
    }
}

// Places every character at its team's start marker ("VS_INIT_POS_A_<n>",
// "VS_INIT_POS_B_<n>", or the local 1P/2P marker), or in a row 20 units out
// from the centre when the stage has none.
void DemoBegining::InitPositions() {
    DbBattleSystem* system = g_1415681c0;
    int count[3] = {};
    int order[14] = {};
    for (int i = 0; i < 14; ++i) {
        if (system->GetSlot(i)) {
            int team = system->m_settings6c.m_players7c[i].m_team10;
            if (static_cast<unsigned int>(team) > 2) {
                team = 0;
            }
            order[i] = count[team]++;
        } else {
            order[i] = -1;
        }
    }
    for (int i = 0; i < 14; ++i) {
        DbChara* chara = system->GetSlot(i);
        if (!chara) {
            continue;
        }
        EmVector pos = EmMathConst::vW;
        EmVector target = EmMathConst::vZ;
        int team = system->m_settings6c.m_players7c[i].m_team10;
        switch (team) {
        case 1: {
            char name[32] = {};
            if (system->m_settings6c.m_unk40 == 0 && system->m_settings6c.m_unk3c == 0) {
                sub_140032a20(name, "VS_INIT_POS_A_%d", order[i]);
            } else {
                sub_140032a20(name, "LOCAL_VS_INIT_POS_1P");
            }
            if (!sub_140279a10(name, 0, &pos, &target)) {
                pos.z = 20.0f;
                target.z = -20.0f;
                pos.x = order[i] * 2.0f - count[1];
            }
            break;
        }
        case 2: {
            char name[32] = {};
            if (system->m_settings6c.m_unk40 == 0 && system->m_settings6c.m_unk3c == 0) {
                sub_140032a20(name, "VS_INIT_POS_B_%d", order[i]);
            } else {
                sub_140032a20(name, "LOCAL_VS_INIT_POS_2P");
            }
            if (!sub_140279a10(name, 0, &pos, &target)) {
                pos.z = -20.0f;
                target.z = 20.0f;
                pos.x = order[i] * 2.0f - count[2];
            }
            break;
        }
        default:
            pos.x = 20.0f;
            target.x = -20.0f;
            pos.z = order[i] * 2.0f - count[team];
            break;
        }
        int replay = system->Func156190();
        if (!(replay | system->IsGbb())) {
            chara->SetPosition(pos, 0);
            chara->SetDirection(target, 1);
        }
        chara->m_part4d8->vf51(0, 0.0f);
    }
    m_delay2c = 0.5f;
    m_started28 = 0;
}

void DemoBegining::UpdateMain() {
    DbBattleSystem* system = g_1415681c0;
    if (m_started28) {
        if (!m_reset30) {
            return;
        }
        if (g_1415827e8 && static_cast<int>(g_141587a58.size()) > 0) {
            if (DbEffect* effect = g_141587a58[0]) {
                for (int i = 0; i < 30; ++i) {
                    sub_14020ef00(effect->m_work70, 1.0f / 30.0f);
                }
            }
        }
        for (int i = 0; i < 14; ++i) {
            if (DbChara* chara = system->GetSlot(i)) {
                chara->m_part4d8->vf51(0, 0.0f);
            }
        }
        m_reset30 = 0;
        return;
    }
    if (m_delay2c <= m_time20) {
        for (int i = 0; i < 14; ++i) {
            if (DbChara* chara = system->GetSlot(i)) {
                chara->Func0c4570(0);
                chara->SetMotion(0xd2);
                m_reset30 = 1;
            }
        }
        DbSettings* settings = g_14157f2b8;
        m_started28 = 1;
        if (settings->m_unk40 == 0 && settings->m_unk3c == 0) {
            if (DbChara* chara = system->GetSlot(system->m_settings6c.m_select10.GetIndex())) {
                static const int s_xab = sub_140290000("XAB");
                static const int s_xan = sub_140290000("XAN");
                static const int s_xam = sub_140290000("XAM");
                int code = chara->m_code0bc;
                if (code == s_xab || code == s_xan || code == s_xam) {
                    m_camera34 = 1;
                }
            }
            g_14157f168->Func0b8b30(0x100, 0.6f, 2.8f);
        }
    }
}

}}}  // namespace XG::Game::Battle
