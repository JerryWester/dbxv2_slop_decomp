// XG::Game::Quest::QuestDBCollectObject
#include "Game/Quest/QuestDBCollectObject.h"
#include "Game/Quest/QuestDBObject.h"

#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Quest {

// Borrowed views of external services; only the accessed members are typed.
// GUESS: names.
struct DbCollectBall {
    int m_unk00;
    int m_item04;    // quest item granted when handed in
    int m_holder08;  // player slot carrying the ball
};
struct DbCollectBalls {
    DbCollectBall* Get(int index);  // sub_1401f3ba0
};
struct DbCollectStyleChara {
    unsigned char m_unknown000[0x3d8];
    float m_unk3d8;
};
struct DbCollectPlayer {
    void Func0c4570(int value);  // sub_1400c4570
};
DbCollectStyleChara* sub_1408147f0(DbCollectPlayer* player);
struct DbCollectBattle {
    unsigned char m_unknown000[0x3a58];
    DbCollectPlayer* m_players3a58[14];
    unsigned char m_unknown3ac8[0x4a58 - 0x3ac8];
    void* m_hud4a58;
    unsigned char m_unknown4a60[0x4a70 - 0x4a60];
    DbCollectBalls* m_balls4a70;
};
extern DbCollectBattle* g_1415681c0;

int sub_1408012a0(void* items, int item);  // GUESS: item already owned
int sub_140806580(void* table);
void* sub_140815b00(int kind);
void sub_1401b7340(void* hud, void* value);
void* sub_140815c00(const char* name, Eva::EmVector* position, int flags);  // GUESS: locator lookup

struct DbCollectLocatorList {
    void Add(const char* name);  // sub_14026b380
};
extern DbCollectLocatorList* g_1415827e8;

struct DbCollectAction {
    void Queue(int action, unsigned int player, int kind, float x, float y, float z, int extra);  // 0x14020f590
};
extern DbCollectAction* g_1415817a8;

QuestDBCollectObject::QuestDBCollectObject() {
    Create();
}

inline QuestDBCollectObject::~QuestDBCollectObject() {
    Release();
}

inline void QuestDBCollectObject::Create() {
    QuestObject::Create();
    m_unk80 = 3;
    if (m_child58) {
        m_child58->m_unk1e8 = 3;
    }
    SetFlags(0x10000000, 1);
    SetFlags(0x20000000, 1);
    SetFlags(static_cast<int>(0x80000000), 1);
    RegisterUpdateJob(0x14);
    RegisterDrawJob(0x17);
    {
        Eva::EmVector position = Eva::EmMathConst::vW;
        if (!sub_140815c00("QUEST_DB_COLLECT", &position, 0)) {
            position = Eva::EmVector(-33.0f, 1.35f, 60.0f, 1.0f);
        }
        SetPosition(position);
    }
    g_1415827e8->Add("QUEST_DB_COLLECT");
}

void QuestDBCollectObject::OnPickUp(int player) {
    DbCollectBattle* battle = g_1415681c0;
    DragonBallQuestView* quest = g_1415681b8;
    DbCollectBalls* balls = battle->m_balls4a70;
    if (!balls) {
        return;
    }
    int granted = 0;
    int count = 0;
    int items[2] = {-1, -1};
    int* out = items;
    for (int i = 0; i < 7; ++i) {
        DbCollectBall* ball = balls->Get(i);
        if (ball && ball->m_holder08 == player) {
            ++count;
            *out++ = ball->m_item04;
        }
    }
    if (count <= 0) {
        return;
    }
    int* item_ptr = items;
    for (int i = 0; i < 2; ++i, ++item_ptr) {
        int item = *item_ptr;
        if (item < 0) {
            continue;
        }
        if (quest->m_items918 && sub_1408012a0(quest->m_items918, item)) {
            continue;
        }
        granted = 1;
        GrantDragonBallItem(item);
        if (!sub_140806580(quest->m_unk930)) {
            g_1415817a8->Queue(item, player, 4, 0.0f, 0.0f, 0.0f, -1);
        }
    }
    if (static_cast<unsigned int>(player) >= 14) {
        return;
    }
    DbCollectPlayer* chara = battle->m_players3a58[player];
    if (!chara) {
        return;
    }
    chara->Func0c4570(1);
    if (DbCollectStyleChara* style = sub_1408147f0(chara)) {
        style->m_unk3d8 = 0.5f;
    }
    if (granted) {
        void* value = sub_140815b00(1);
        if (battle->m_hud4a58) {
            sub_1401b7340(battle->m_hud4a58, value);
        }
    }
}

void QuestDBCollectObject::Update(float elapsed) {
    if (m_child58) {
        m_child58->vf09(elapsed);
    }
}

}  // namespace Quest
}  // namespace Game
}  // namespace XG
