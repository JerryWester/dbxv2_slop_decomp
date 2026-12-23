// XG::Game::Common::CharaCustomDefault
#include "XG/Heap.h"
#include "Game/Common/CharaCustomDefault.h"
#include "Game/Common/CharaParamFiles.h"
#include <cstring>

namespace XG {
namespace Game {
namespace Common {

int sub_1404c1840(int chara_id);
int sub_1402900c0(int chara_id);

CharaCustomDefault::CharaCustomDefault() {}

CharaCustomDefaultEx::CharaCustomDefaultEx() {}

inline CharaCustomDefault::~CharaCustomDefault() {}

inline CharaCustomDefaultEx::~CharaCustomDefaultEx() {}

const CharaCustomDefaultEntry* CharaCustomDefault::FindEntry(int chara_id) const {
    if (!sub_1404c1840(chara_id)) {
        return nullptr;
    }
    int count = static_cast<int>(GetTableEntryCount(0));
    for (int i = 0; i < count; ++i) {
        const CharaCustomDefaultEntry* entry =
            static_cast<const CharaCustomDefaultEntry*>(GetData2D(sizeof(CharaCustomDefaultEntry), i, 0));
        if (entry != nullptr && chara_id == entry->chara_id) {
            return entry;
        }
    }
    return nullptr;
}

const CharaCustomDefaultExEntry* CharaCustomDefaultEx::FindEntry(int chara_id) const {
    if (!sub_1404c1840(chara_id)) {
        return nullptr;
    }
    int count = static_cast<int>(GetTableEntryCount(0));
    for (int i = 0; i < count; ++i) {
        const CharaCustomDefaultExEntry* entry =
            static_cast<const CharaCustomDefaultExEntry*>(GetData2D(sizeof(CharaCustomDefaultExEntry), i, 0));
        if (entry != nullptr && chara_id == entry->chara_id) {
            return entry;
        }
    }
    return nullptr;
}

int CharaCustomDefaultEntry::GetSkillId(int slot) const {
    int id = -1;
    switch (slot) {
        case 0: id = skill_0; break;
        case 1: id = skill_1; break;
        case 2: id = skill_2; break;
        case 3: id = skill_3; break;
        case 4: id = ult_0; break;
        case 5: id = ult_1; break;
        case 6: id = evasive; break;
        case 8: id = awoken; break;
        default: id = -1; break;
    }
    if (id < 0) {
        return id;
    }
    switch (slot) {
        case 0:
        case 1:
        case 2:
        case 3:
            id += GetFirstSkillId(SKILL_SUPER);
            return id;
        case 4:
        case 5:
            id += GetFirstSkillId(SKILL_ULTIMATE);
            return id;
        case 6:
            id += GetFirstSkillId(SKILL_EVASIVE);
            return id;
        case 8:
            id += GetFirstSkillId(SKILL_AWAKEN);
            return id;
        default:
            return -1;
    }
}

int CharaCustomDefault::FindCharaBySuperSoul(int soul_id) const {
    int count = static_cast<int>(GetTableEntryCount(0));
    for (int i = 0; i < count; ++i) {
        const CharaCustomDefaultEntry* entry =
            static_cast<const CharaCustomDefaultEntry*>(GetData2D(sizeof(CharaCustomDefaultEntry), i, 0));
        if (entry != nullptr && entry->super_soul >= 0 && entry->super_soul == soul_id &&
            sub_1404c1840(entry->chara_id)) {
            return entry->chara_id;
        }
    }
    return -1;
}

int CharaCustomDefaultEx::FindCharaBySuperSoul(int soul_id) const {
    int count = static_cast<int>(GetTableEntryCount(0));
    for (int i = 0; i < count; ++i) {
        const CharaCustomDefaultExEntry* entry =
            static_cast<const CharaCustomDefaultExEntry*>(GetData2D(sizeof(CharaCustomDefaultExEntry), i, 0));
        if (entry != nullptr && entry->super_soul >= 0 && entry->super_soul == soul_id &&
            sub_1404c1840(entry->chara_id)) {
            return entry->chara_id;
        }
    }
    return -1;
}

int CharaCustomDefault::GetSuperSoul(int chara_id) const {
    if (!sub_1404c1840(chara_id)) {
        return -1;
    }
    int count = static_cast<int>(GetTableEntryCount(0));
    for (int i = 0; i < count; ++i) {
        const CharaCustomDefaultEntry* entry =
            static_cast<const CharaCustomDefaultEntry*>(GetData2D(sizeof(CharaCustomDefaultEntry), i, 0));
        if (entry != nullptr && entry->chara_id == chara_id) {
            if (entry->super_soul >= 0) {
                return entry->super_soul;
            }
            break;
        }
    }
    return -1;
}

int CharaCustomDefaultEx::GetSuperSoul(int chara_id) const {
    if (!sub_1404c1840(chara_id)) {
        return -1;
    }
    int count = static_cast<int>(GetTableEntryCount(0));
    for (int i = 0; i < count; ++i) {
        const CharaCustomDefaultExEntry* entry =
            static_cast<const CharaCustomDefaultExEntry*>(GetData2D(sizeof(CharaCustomDefaultExEntry), i, 0));
        if (entry != nullptr && entry->chara_id == chara_id) {
            if (entry->super_soul >= 0) {
                return entry->super_soul;
            }
            break;
        }
    }
    return -1;
}

void FixupPsaHeader(PsaHeader* hdr) {
    if (hdr->magic[0] == '!') {
        return;
    }
    if (std::strncmp(hdr->magic + 1, "PSA", 3) != 0) {
        return;
    }
    if (0xfffe != hdr->endian) {
        return;
    }
    unsigned short data_off = static_cast<unsigned short>(hdr->header_size + ((hdr->count + 1) << 3));
    for (unsigned int i = 0; i < hdr->count + 1; ++i) {
        PsaEntry* entry = reinterpret_cast<PsaEntry*>(
            reinterpret_cast<unsigned char*>(hdr) + hdr->header_size) + i;
        entry->id = i;
        entry->offset = static_cast<unsigned int>(
            data_off - static_cast<unsigned int>(
                reinterpret_cast<unsigned char*>(entry) - reinterpret_cast<unsigned char*>(hdr)));
        data_off += 0x18;
    }
    hdr->magic[0] = '!';
}

PsaEntry* GetPsaEntry(int index, PsaHeader* hdr) {
    return reinterpret_cast<PsaEntry*>(
        reinterpret_cast<unsigned char*>(hdr) + hdr->header_size) + index;
}

void FixupPscHeader(PscHeader* hdr) {
    if (hdr->magic[0] == '!') {
        return;
    }
    if (std::strncmp(hdr->magic + 1, "PSC", 3) != 0) {
        return;
    }
    if (0xfffe != hdr->endian) {
        return;
    }
    unsigned int total = hdr->group_count;
    total *= hdr->count;
    unsigned int data_off = hdr->header_size + total * sizeof(PscEntry);
    for (unsigned char g = 0; g < hdr->group_count; ++g) {
        for (unsigned int i = 0; i < hdr->count; ++i) {
            PscEntry* base = reinterpret_cast<PscEntry*>(
                reinterpret_cast<unsigned char*>(hdr) + hdr->header_size);
            PscEntry* entry = &base[static_cast<unsigned long long>(hdr->count * g) + i];
            entry->offset = data_off - static_cast<unsigned int>(
                reinterpret_cast<unsigned char*>(entry) - reinterpret_cast<unsigned char*>(hdr));
            data_off += entry->sub_count * sizeof(PscSpec);
        }
    }
    hdr->magic[0] = '!';
}

const PscSpec* FindPscSpec(int chara_id, int costume_id, int flag_id, const PscHeader* hdr,
                           unsigned char group) {
    const PscEntry* entries = reinterpret_cast<const PscEntry*>(
        reinterpret_cast<const unsigned char*>(hdr) + hdr->header_size);
    unsigned int count = hdr->count;
    unsigned int base_idx = group * count;
    for (unsigned int i = 0; i < count; ++i) {
        unsigned int idx = base_idx + i;
        if (entries[idx].chara_id == chara_id) {
            for (unsigned int j = 0; j < entries[idx].sub_count; ++j) {
                const PscSpec* spec = reinterpret_cast<const PscSpec*>(
                    reinterpret_cast<const unsigned char*>(&entries[idx]) + entries[idx].offset +
                    j * sizeof(PscSpec));
                if (sub_1402900c0(chara_id) == 0) {
                    if (spec->costume_id == costume_id) {
                        return spec;
                    }
                } else {
                    if (spec->flag_id == flag_id) {
                        return spec;
                    }
                }
            }
            return nullptr;
        }
    }
    return nullptr;
}

}  // namespace Common
}  // namespace Game
}  // namespace XG
