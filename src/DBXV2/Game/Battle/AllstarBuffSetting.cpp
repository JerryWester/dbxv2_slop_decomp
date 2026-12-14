#include "Game/Battle/AllstarBuffSetting.h"
#include "Game/Battle/AllstarBuff.h"
#include "Game/Quest/Event/ChangeView.h"
#include "XG/Heap.h"
#include <cstddef>

namespace XG { namespace Game { namespace Battle {

// Borrowed game service ABIs identified by this provider's calls.
void sub_140090f70(AllstarBuff*, int attribute, float value);
float sub_140090ff0(AllstarBuff*, int attribute);
void sub_140091100(AllstarBuff*, int attribute, float value);
void sub_1407e0da0(Quest::ChangeQuestCast*);
void sub_1400c0e00(Quest::ChangeChara*, float value);

namespace {
// Only the ABF fields used here are known. Offsets are relative to the file.
struct BuffFileHeader {
    unsigned char unknown00[8];
    int recordCount08;
    int recordOffset0c;
    int groupCount10;
    int groupOffset14;
    unsigned char unknown18[8];
};
struct BuffFileRecord {
    unsigned short attribute00;
    unsigned short target02;
    float value04;
    unsigned int unknown08;
};
struct BuffFileGroup {
    short ids00[16];
    unsigned char unknown20[8];
};
static_assert(sizeof(BuffFileHeader) == 0x20, "ABF header");
static_assert(sizeof(BuffFileRecord) == 12, "ABF record");
static_assert(sizeof(BuffFileGroup) == 40, "ABF group");
}

// Construction needs the separately owned Add/MulBuff layout contracts.

AllstarBuffSetting::~AllstarBuffSetting() {
    if (m_add00) {
        delete m_add00;
        m_add00 = nullptr;
    }
    if (m_mul08) {
        delete m_mul08;
        m_mul08 = nullptr;
    }
}

void AllstarBuffSetting::Func091580(int id) {
    unsigned short saved = static_cast<unsigned short>(id);
    const BuffFileHeader* file = static_cast<const BuffFileHeader*>(
        GetLoadedCharacterFile(&m_files10, 0));
    if (!file) return;
    std::size_t offset = static_cast<std::size_t>(file->recordOffset0c);
    int index = static_cast<short>(saved);
    if (offset < 0x20 || index < 0 || index >= file->recordCount08) return;
    const BuffFileRecord* record = reinterpret_cast<const BuffFileRecord*>(
        reinterpret_cast<const unsigned char*>(file) + offset) + index;
    if (!record) return;
    AllstarBuff* buff;
    if (record->target02 == 0) buff = m_add00;
    else if (record->target02 == 1) buff = m_mul08;
    else return;
    sub_140090f70(buff, record->attribute00, record->value04);
}

void AllstarBuffSetting::Func091600() {
    Quest::ChangeQuestMap* map = Quest::g_1415681b8->m_map960;
    if (!map) return;
    Quest::ChangeQuestCast* cast = map->GetPlayerCast();
    if (!cast) return;
    sub_1407e0da0(cast);
    Quest::ChangeChara* chara = cast->GetChara();
    if (chara) {
        sub_1400c0e00(chara, sub_140090ff0(m_add00, 1));
        float rate = sub_140090ff0(m_mul08, 1);
        sub_1400c0e00(chara, rate * *reinterpret_cast<const float*>(
            reinterpret_cast<const unsigned char*>(chara) + 0x104));
    }
    sub_140091100(m_add00, 1, 0.0f);
    sub_140091100(m_mul08, 1, 0.0f);
}

float AllstarBuffSetting::Func091950(int index) {
    if (m_add00) return sub_140090ff0(m_add00, index);
    return 0.0f;
}

float AllstarBuffSetting::Func0919C0(int index) {
    if (m_mul08) return sub_140090ff0(m_mul08, index);
    return 0.0f;
}

int AllstarBuffSetting::IsLoaded() {
    return AreCharacterFilesReady(&m_files10);
}

void AllstarBuffSetting::Load() {
    SetCharacterFile(&m_files10, 0, "data/system/allstar_buff_setting.abf", 1, 0x80);
    RequestCharacterFiles(&m_files10);
}

int AllstarBuffSetting::Func091A40(int id, std::vector<unsigned short>* values) {
    values->clear();
    const BuffFileHeader* file = static_cast<const BuffFileHeader*>(
        GetLoadedCharacterFile(&m_files10, 0));
    if (!file) return 0;
    std::size_t offset = static_cast<std::size_t>(file->groupOffset14);
    if (offset < 0x20 || id < 0 || id >= file->groupCount10) return 0;
    const BuffFileGroup* group = reinterpret_cast<const BuffFileGroup*>(
        reinterpret_cast<const unsigned char*>(file) + offset) + id;
    if (!group) return 0;
    values->reserve(16);
    for (std::ptrdiff_t i = 0; i < 16; ++i) {
        unsigned short value = static_cast<unsigned short>(group->ids00[i]);
        if (static_cast<short>(value) <= -1) break;
        values->push_back(value);
    }
    return !values->empty();
}

static_assert(sizeof(AllstarBuffSetting) == 0x40, "Allstar setting size");

} } }
