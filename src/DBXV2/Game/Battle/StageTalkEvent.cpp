#include "XG/Heap.h"
#include "Game/Battle/StageTalkEvent.h"
#include "XG/DateTime.h"
#include <string>

namespace XG {
namespace Game {
namespace Battle {

extern void* g_1415681f0;
void sub_140361d00(void* effect, int param);
void sub_140363bf0(void* effect);
void sub_140364350(void* mgr, int id);
void sub_1401915a0(StageTalkEvent* self);
int sub_140363200(void* sound, int id);
void sub_140363320(void* sound, int id, const char* name, int flags);
void sub_140855da0(std::string* name);
const char* sub_1402b9940();

// Battle-system view (dat_1415681c0): only the current-stage lookup is used.
struct StageTalkStageInfo {
    unsigned char unknown00[0x54];
    float talk_time54;
    unsigned char unknown58[0x340 - 0x58];
};
struct StageTalkStageData {
    unsigned char unknown00[0xb0];
    StageTalkStageInfo info;
};
struct StageTalkStageSelector {
    int GetStage();  // nt_training_qol_140092050
    int unknown00;
};
struct StageTalkBattle {
    unsigned char unknown00[0x7c];
    StageTalkStageSelector selector7c;
    unsigned char unknown80[0x3a58 - 0x80];
    StageTalkStageData* stages3a58[14];
};
extern StageTalkBattle* dat_1415681c0;
// dat_141488c90: "data/msg/stage_talk_text".
extern const char* g_stage_talk_text_file;

static inline void GetLocalDateTime(DateTime& date) {
    _FILETIME now;
    GetTickTimeLocal(now);
    ConvertDateTime(now, date);
}

StageTalkEvent::StageTalkEvent(int param)
    : m_char_files(nullptr),
      m_effect(nullptr),
      m_param_f8(-1),
      m_unkfc(0),
      m_talk_time100(0.0f),
      m_unk104(0),
      m_unk108(0),
      m_unk128(nullptr),
      m_unk130(0),
      m_unk134(0.5f),
      m_unk138(0),
      m_unk13c(-1),
      m_unk140(nullptr),
      m_monitor(0) {
    memset(m_unk20, 0, sizeof(m_unk20));
    m_vec110.clear();
    DateTime date;
    GetLocalDateTime(date);
    m_random.SetSeed((date.millisecond << 16) | date.second);
    for (int i = 0; i < 6; ++i) {
        m_flags50[i] = 1;
    }
    m_param_f8 = param;
    StageTalkBattle* battle = dat_1415681c0;
    if (battle != nullptr) {
        int stage = battle->selector7c.GetStage();
        if (static_cast<unsigned int>(stage) < 14) {
            StageTalkStageData* data = battle->stages3a58[stage];
            if (data != nullptr) {
                m_talk_time100 = StageTalkStageInfo(data->info).talk_time54;
            }
        }
    }
    m_char_files = new (nullptr, -1, nullptr) CharacterFileTable(1);
    if (m_char_files != nullptr) {
        std::string path(g_stage_talk_text_file);
        path += "_";
        path += sub_1402b9940();
        path += ".msg";
        SetCharacterFile(m_char_files, 0, path.c_str(), 0, 0x80);
    }
    RequestCharacterFiles(m_char_files);
    void* sound = g_1415681f0;
    if (sound != nullptr && sub_140363200(sound, 0x1aa) == 0) {
        std::string name("VOX/Battle/Field/CAR_STGC_VOX");
        sub_140855da0(&name);
        sub_140363320(sound, 0x1aa, name.c_str(), 1);
    }
    m_unk128 = new (nullptr, -1, nullptr) StageTalkOwned128();
    m_unk128->Start();
}

StageTalkEvent::~StageTalkEvent() {
    if (m_unk128) {
        delete m_unk128;
        m_unk128 = nullptr;
    }
    if (m_char_files) {
        ClearCharacterFiles(m_char_files);
        if (m_char_files) {
            delete m_char_files;
            m_char_files = nullptr;
        }
    }
    void* mgr = g_1415681f0;
    if (mgr) {
        if (m_effect) {
            sub_140361d00(m_effect, 500);
            sub_140363bf0(m_effect);
            m_effect = nullptr;
        }
        sub_140364350(mgr, 0x1aa);
    }
    m_vec110.clear();
    std::vector<Entry12>().swap(m_vec110);
    sub_1401915a0(this);
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
