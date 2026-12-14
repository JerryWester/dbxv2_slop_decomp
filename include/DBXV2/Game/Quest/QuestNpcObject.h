#pragma once

#include <string>
#include "Game/Quest/QuestNpcModel.h"
#include "Game/Quest/QuestObject.h"

namespace XG {
namespace Game {
namespace Quest {

struct QuestNpcCast;

// RTTI QuestNpcObject (vtable dat_14110a028): a quest character on the field
// that players can talk to. It owns a QuestNpcModel (+0xc8), mirrors its flags
// into the quest cast m_castIda0 and runs the talk exchange with the player in
// m_talkPlayer90 (QuestNpcModelOwner reads that and m_axis70).
// GUESS: method and member names.
class QuestNpcObject : public QuestObject {
public:
    QuestNpcObject();                               // 0x1407c18c0
    ~QuestNpcObject() override;                     // 0x1407c19a0; deleting 0x1407c1a10
    void Create() override;                         // [1] 0x1407c1c90
    // [2] 0x1407c1be0; inlined into the destructors.
    void Release() override {
        QuestObject::Release();
        if (m_modelc8) {
            delete m_modelc8;
            m_modelc8 = nullptr;
        }
    }
    void vf03() override;                           // [3] 0x1407c2950: rebuild the chara
    void Update(float elapsed) override;            // [4] 0x1407c2a70
    void Draw(Eva::EmDrawContext* ctx) override;    // [5] 0x1407c1a90
    void DrawSubScene7(Eva::EmDrawContext* ctx) override;  // [6] 0x1407c1b70
    void DrawSubScene1(Eva::EmDrawContext* ctx) override;  // [7] 0x1407c1b00
    int vf08() override;                            // [8] 0x1407c1d40: model loaded
    void SetFlags(int flags, int enable) override;  // [9] 0x1407c2850
    int TestFlags(int flags) override;              // [10] 0x1407c1c20
    void SetState(int state) override;              // [13] 0x1407c28d0
    void OnPickUp(int player) override;             // [14] 0x1407c21a0: start talking
    void vf15(int arg) override;                    // [15] 0x1407c23b0: end talking
    virtual void PlayIdle(int sound);               // [16] 0x1407c2490
    virtual void PlaySound(int kind, int id);       // [17] 0x1407c24d0
    virtual void vf18();                            // [18] 0x1407c2410

    int GetCastType();                    // 0x1407c1c30
    int GetCastValue();                   // 0x1407c1c60
    int IsVisible();                      // 0x1407c1d60
    void PlayVoice();                     // 0x1407c1db0
    void UpdateTalk();                    // 0x1407c2540
    void Load(int chara, int costume, int mob);  // 0x1407c2820
    void SetCastValue(int value);         // 0x1407c2910

private:
    int IsActive();                              // inline
    int IsShown();                               // inline

public:
    int m_talkPlayer90;          // +0x90, -1 when nobody talks
    int m_talkState94;           // +0x94
    int m_sound98;               // +0x98
    int m_soundKind9c;           // +0x9c
    int m_castIda0;              // +0xa0
    int m_castIda4;              // +0xa4
    std::string m_namea8;        // +0xa8
    QuestNpcModel* m_modelc8;    // +0xc8
    int m_unkd0;                 // +0xd0
};
static_assert(sizeof(QuestNpcObject) == 0xe0, "observed layout end");

}  // namespace Quest
}  // namespace Game
}  // namespace XG
