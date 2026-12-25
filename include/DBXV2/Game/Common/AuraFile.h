#pragma once

namespace XG {
namespace Game {
namespace Common {

// The file of the auras, data/system/aura_setting.aur
// (SystemResourceManager::GetFile1). Offsets are from the start of the file.
// GUESS: all names.
struct AuraFile;

struct AuraEffect {
    int m_type00;  // which of the names of the file
    int m_id04;    // the effect
};

// An aura: one effect for each type.
struct AuraEntry {
    const AuraEffect* GetEffects(const AuraFile* file) const {
        if (m_num08 <= 0 || m_offset0c == 0) return nullptr;
        return reinterpret_cast<const AuraEffect*>(reinterpret_cast<const char*>(file) + m_offset0c);
    }

    int m_unknown00[2];
    int m_num08;
    unsigned int m_offset0c;
};
static_assert(sizeof(AuraEntry) == 0x10, "row of the file");

// The aura of a character in one costume.
struct AuraChara {
    int m_chara00;
    int m_costume04;
    short m_aura08;
    short m_unknown0a;
    unsigned char m_flags0c;  // 1: GUESS, has an aura while it is transformed
};
static_assert(sizeof(AuraChara) == 0x10, "row of the file");

struct AuraFile {
    enum { HEADER_SIZE = 0x20 };

    const AuraEntry* GetEntries() const {
        if (m_num08 <= 0) return nullptr;
        if (m_offset0c < HEADER_SIZE) return nullptr;
        return reinterpret_cast<const AuraEntry*>(reinterpret_cast<const char*>(this) + m_offset0c);
    }
    const AuraEntry* GetEntry(int index) const {  // the first one for -1
        if (index < 0) index = 0;
        return &GetEntries()[index];
    }
    const unsigned int* GetTypeNames() const {
        if (m_num_types10 <= 0) return nullptr;
        if (m_type_offset14 < HEADER_SIZE) return nullptr;
        return reinterpret_cast<const unsigned int*>(reinterpret_cast<const char*>(this) + m_type_offset14);
    }

    void Prepare();                      // 0x14085c510
    const AuraChara* GetCharas() const;  // 0x14085c5c0

    char m_sign00;                       // "!" once the file is prepared
    char m_magic01[3];                   // "AUR"
    unsigned short m_endian04;           // 0xfffe
    unsigned short m_header_size06;
    int m_num08;
    unsigned int m_offset0c;
    int m_num_types10;
    unsigned int m_type_offset14;        // offsets of the names, BoostStart and so on
    int m_num_charas18;
    unsigned int m_chara_offset1c;
};
static_assert(sizeof(AuraFile) == AuraFile::HEADER_SIZE, "start of the file");

// Null when the file has no row for the character and the costume.
const AuraChara* FindAura(const AuraFile* file, int chara, int costume);  // 0x14085c550
// The same function by its address, for Lobby/LobbyCharaUnk5f8.
const AuraChara* sub_14085c550(const AuraFile* file, int chara, int costume);

}  // namespace Common
}  // namespace Game
}  // namespace XG
