#pragma once

#include <vector>

namespace XG {
namespace Game {
namespace Common {

// Empties a vector and frees its memory. GUESS: name and place; a template by its place in the game.
template <class T>
void ReleaseVector(std::vector<T>& values) {
    std::vector<T>().swap(values);
}

// What Event::AreaChampion shows. The lobby fills it. The class name is from RTTI with its spelling;
// GUESS: all other names.
class AreaChampionInfomation {
public:
    struct Entry {
        enum Kind { KIND_FULL = 0, KIND_SHORT = 1 };
        struct Full {
            int unk00;
            int unk04;
            int unk08;
            int unk0c;
            int unk10;
            int unk14;
        };
        struct Short {
            int unk00;
            int unk04;
            int unk08;
        };

        int kind;
        union {
            Full full;
            Short brief;
        };
    };

    AreaChampionInfomation();
    AreaChampionInfomation(const AreaChampionInfomation& other);
    virtual ~AreaChampionInfomation();

    void SetInfomation(const AreaChampionInfomation& other);  // 0x1402a6d30

    static void Create();                         // 0x1402a6a20
    static void Destroy();                        // 0x1402a6b00
    static AreaChampionInfomation* GetInstance();  // 0x1402a6ba0

    void AddShort(int unk00, int unk04, int unk08);                                         // 0x1402a6880
    void AddFull(int unk00, int unk04, int unk08, int unk0c, int unk10, int unk14);         // 0x1402a6940
    Entry* GetEntry(unsigned int index);                                                    // 0x1402a6b60
    int GetEntryNum() const;                                                                // 0x1402a6b70
    float GetUnk24() const;                                                                 // 0x1402a6b50
    void SetUnk24(float value);                                                             // 0x1402a6bc0

private:
    void SetEntryNum(unsigned int num);  // 0x1402a6bd0, keeps the entries

    // Create clears the memory before the constructor runs and Destroy does not use the virtual
    // destructor, so what is allocated is a plain struct around the object. GUESS: name.
    struct Instance;
    static Instance* s_instance;  // 0x141582ac0

    std::vector<Entry> m_entries;  // +0x08
    int m_unk20;
    float m_unk24;
    int m_unk28;
    int m_unk2c;
};
static_assert(sizeof(AreaChampionInfomation::Entry) == 0x1c, "Entry size");
static_assert(sizeof(AreaChampionInfomation) == 0x30, "AreaChampionInfomation size");

}  // namespace Common
}  // namespace Game
}  // namespace XG
