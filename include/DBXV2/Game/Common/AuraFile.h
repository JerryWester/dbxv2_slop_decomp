#pragma once

namespace XG {
namespace Game {
namespace Common {

// The file of the auras (SystemResourceManager::GetFile1). Offsets are from the
// start of the file. GUESS: all names. Demo/Command.cpp describes the parts
// that it uses in the same way.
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

    int m_unknown00[2];
    int m_num08;
    unsigned int m_offset0c;
    int m_num_types10;
    unsigned int m_type_offset14;  // offsets of the names, BoostStart and so on
};

// The aura of a character in one costume.
struct AuraChara {
    int m_unknown00[2];
    short m_aura08;
    short m_unknown0a;
    unsigned char m_flags0c;  // 1: GUESS, has an aura while it is transformed
};

const AuraChara* sub_14085c550(const AuraFile* file, int chara, int costume);  // 0x14085c550

}  // namespace Common
}  // namespace Game
}  // namespace XG
