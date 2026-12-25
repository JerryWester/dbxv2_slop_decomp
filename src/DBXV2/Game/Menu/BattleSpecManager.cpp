#include "Game/Menu/BattleSpecManager.h"

namespace XG { namespace Game { namespace Menu {

// GUESS: names. A character with its costume.
struct BattleSpecChara {
    int m_chara;
    int m_costume;
};

BattleSpecManager::BattleSpecManager() : m_flags08(0) {
    m_flags08 = 0;
    SetCharas(-1);
    SetSides(kSplitAlternate);
    m_session0c.m_kind0c = 3;
    m_session0c.m_time08 = 180.0f;
    m_session0c.m_value40 = 0;
    m_session0c.m_value44 = 0;
    m_session0c.m_value48 = 0;
}

int BattleSpecManager::IsFlagSet(unsigned int flag) {
    return (m_flags08 & flag) != 0;
}

void BattleSpecManager::SetFlag(unsigned int flag, int on) {
    if (on) {
        m_flags08 |= flag;
    } else {
        m_flags08 &= ~flag;
    }
}

void BattleSpecManager::SetPlayer(int player, int chara, int costume, int value08, int value0c,
                                  int control, int side) {
    if (player >= 0 && player < kPlayerCount) {
        Battle::Core::MainSystemPlayer& data = m_session0c.m_players64[player];
        data.m_chara00 = chara;
        data.m_costume04 = costume;
        data.m_value08 = value08;
        data.m_value0c = value0c;
        data.m_control14 = control;
        data.m_side18 = side;
    }
}

void BattleSpecManager::SetCharas(int kind) {
    BattleSpecChara charas[kPlayerCount];
    for (unsigned char i = 0; i < kPlayerCount; ++i) {
        charas[i].m_chara = 0;
        charas[i].m_costume = 0;
    }
    for (unsigned char i = 0; i < kPlayerCount; ++i) {
        int chara;
        int costume;
        if (kind < 0) {
            chara = -1;
            costume = -1;
        } else {
            chara = charas[i].m_chara;
            costume = charas[i].m_costume;
        }
        m_session0c.m_players64[i].m_chara00 = chara;
        m_session0c.m_players64[i].m_costume04 = costume;
    }
}

void BattleSpecManager::SetSides(int split) {
    for (int i = 0; i < kPlayerCount; ++i) {
        int side = 0;
        switch (split) {
        case kSplitAlternate: side = (i & 1) + 1; break;
        case kSplitAfter3: side = i < 3 ? 1 : 2; break;
        case kSplitAfter1: side = i < 1 ? 1 : 2; break;
        case kSplitAfter2: side = i < 2 ? 1 : 2; break;
        case kSplitAfter3B: side = i < 3 ? 1 : 2; break;
        case kSplitAfter4: side = i < 4 ? 1 : 2; break;
        case kSplitAfter5: side = i < 5 ? 1 : 2; break;
        case kSplitAfter6: side = i < 6 ? 1 : 2; break;
        }
        m_session0c.m_players64[i].m_side18 = side;
    }
}

}}}  // namespace XG::Game::Menu
