#pragma once
#include "Game/Quest/QuestCateInterface.h"

namespace XG {
namespace Game {
namespace Quest {
namespace Cate {

// GUESS: name. A vector of ints (cast indices); retail calls its release
// (free and clear, 0x1400577f0) and reallocation out of line, so they are
// declared rather than std::vector's.
struct HighLevelBossList {
    HighLevelBossList() : m_begin(nullptr), m_end(nullptr), m_capacity(nullptr) {}
    ~HighLevelBossList() { Release(); }
    void Release();                                        // 0x1400577f0
    int* EmplaceReallocate(int* where, const int& value);  // 0x14004bce0

    int* begin() { return m_begin; }
    int* end() { return m_end; }
    bool empty() const { return m_begin == m_end; }
    void clear() { m_end = m_begin; }
    void push_back(const int& value) {
        if (m_capacity != m_end) {
            *m_end = value;
            ++m_end;
        } else {
            EmplaceReallocate(m_end, value);
        }
    }

    int* m_begin;
    int* m_end;
    int* m_capacity;
};

// RTTI QuestHighLevelCategory (vtable dat_14110a9e8; base
// QuestCateInterface; derived QuestRaidCategory and QuestRaidWCategory). The
// category of the high-level (raid boss) quests: it keeps the boss casts,
// tracks which boss the local team is fighting and scales the other casts
// by their level gap to each boss. GUESS: names past the RTTI.
class QuestHighLevelCategory : public QuestCateInterface {
public:
    explicit QuestHighLevelCategory(int type);  // 0x1407c4ea0
    ~QuestHighLevelCategory() override;         // 0x1407c4ed0

    void vf03(void* owner, QuestCast* cast) override;  // 0x1407c5320: add a boss
    void vf05() override;                              // 0x1407c53e0
    void vf06(float delta) override;                   // 0x1407c53f0
    void vf14() override;                              // 0x1407c4c00 (shared): set quest flag 8
    virtual int IsBoss(int id);                        // [18] 0x1407c5120
    virtual int GetFirstBoss();                        // [19] 0x1407c5100
    virtual int vf20() { return 0; }                   // [20] 0x140411670 (shared)
    virtual int IsFightingBoss();                      // [21] 0x1407c51d0
    virtual void FocusBoss();                          // [22] 0x1407c5270
    virtual void UpdateTarget();                       // [23] 0x1407c4f70

protected:
    void ScaleCastsToBosses();  // 0x1407c54a0

    // m_unknown08 holds the state bits: 1 the boss is down, 2 the boss
    // transformed, 4 the boss was down before, 8 the boss has health left.
    HighLevelBossList m_bosses18;  // +0x18: the bosses' cast indices
    int m_target30;               // +0x30: the targeted boss's id, or -1
};

}  // namespace Cate
}  // namespace Quest
}  // namespace Game
}  // namespace XG
