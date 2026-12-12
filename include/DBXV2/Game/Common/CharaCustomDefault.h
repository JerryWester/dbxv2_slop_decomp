#pragma once
#include <cstddef>
#include "Game/Common/EgcConverter.h"

namespace XG {
namespace Game {
namespace Common {

struct CharaCustomDefaultEntry {
    int chara_id;       // 0x00
    int unk04;          // 0x04
    int unk08;          // 0x08
    int unk0c;          // 0x0c
    int unk10;          // 0x10
    int skill_0;        // 0x14
    int skill_1;        // 0x18
    int skill_2;        // 0x1c
    int skill_3;        // 0x20
    int ult_0;          // 0x24
    int ult_1;          // 0x28
    int evasive;        // 0x2c
    int awoken;         // 0x30
    int super_soul;     // 0x34

    int GetSkillId(int slot) const;
};

static_assert(sizeof(CharaCustomDefaultEntry) == 0x38, "CharaCustomDefaultEntry size");

struct CharaCustomDefaultExEntry : public CharaCustomDefaultEntry {
    int unk38;          // 0x38
    int unk3c;          // 0x3c
};

static_assert(sizeof(CharaCustomDefaultExEntry) == 0x40, "CharaCustomDefaultExEntry size");

class CharaCustomDefault : public EgcConverter {
public:
    CharaCustomDefault();
    virtual ~CharaCustomDefault();

    const CharaCustomDefaultEntry* FindEntry(int chara_id) const;
    int FindCharaBySuperSoul(int soul_id) const;
    int GetSuperSoul(int chara_id) const;
};

class CharaCustomDefaultEx : public EgcConverter {
public:
    CharaCustomDefaultEx();
    virtual ~CharaCustomDefaultEx();

    const CharaCustomDefaultExEntry* FindEntry(int chara_id) const;
    int FindCharaBySuperSoul(int soul_id) const;
    int GetSuperSoul(int chara_id) const;
};

struct PsaHeader {
    char magic[4];              // 0x00
    unsigned short endian;      // 0x04
    unsigned short header_size; // 0x06
    unsigned int count;         // 0x08
};

struct PsaEntry {
    unsigned int id;            // 0x00
    unsigned int offset;        // 0x04
};

struct PscHeader {
    char magic[4];              // 0x00
    unsigned short endian;      // 0x04
    unsigned short header_size; // 0x06
    unsigned int count;         // 0x08
    unsigned int unk0c;         // 0x0c
    unsigned int group_count;   // 0x10
};

struct PscEntry {
    int chara_id;               // 0x00
    unsigned int sub_count;     // 0x04
    unsigned int offset;        // 0x08
};

struct PscSpec {
    int costume_id;             // 0x00
    int flag_id;                // 0x04
    unsigned char unk08[0x10];
    // CharaCustomSpec writes these payload fields. Numeric names describe
    // offsets; stat meanings and the types of copied raw words are unresolved.
    float value18;
    unsigned char unk1c[4];
    float value20;
    unsigned int bits24;
    unsigned char unk28[0x0c];
    float value34;
    unsigned int bits38, bits3c, bits40, bits44, bits48;
    unsigned char unk4c[4];
    float value50, value54, value58, value5c;
    unsigned int bits60, bits64, bits68, bits6c;
    unsigned int bits70, bits74, bits78, bits7c;
    unsigned char unk80[0x44];
    unsigned int bitsc4;
};

static_assert(sizeof(PscSpec) == 0xc8, "PscSpec size");
static_assert(offsetof(PscSpec, value18) == 0x18 && offsetof(PscSpec, value34) == 0x34, "PSC scaled fields");
static_assert(offsetof(PscSpec, value50) == 0x50 && offsetof(PscSpec, bitsc4) == 0xc4, "PSC payload bounds");

void FixupPsaHeader(PsaHeader* hdr);
PsaEntry* GetPsaEntry(int index, PsaHeader* hdr);
void FixupPscHeader(PscHeader* hdr);
const PscSpec* FindPscSpec(int chara_id, int costume_id, int flag_id, const PscHeader* hdr,
                           unsigned char group);

}  // namespace Common
}  // namespace Game
}  // namespace XG
