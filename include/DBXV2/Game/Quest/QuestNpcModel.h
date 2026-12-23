#pragma once

#include "Eva/EmMath.h"
#include "Game/Common/Chara.h"

namespace XG {
namespace Game {
namespace Quest {

// The quest NPC object that owns the model (QuestNpcObject), seen through the
// two folded accessors the model uses. GUESS: names.
struct QuestNpcModelOwner {
    int GetTalkPlayer();                      // ICF 0x1402ecdc0 (+0x90)
    void SetAxis(const Eva::EmVector& axis);  // ICF 0x1403b55c0 (+0x70)
};

// RTTI (vtable dat_141109ec8): the polymorphic layout-fixer base of
// QuestNpcModel.
class QlocQuestNpcModelLayoutFixer {
public:
    virtual ~QlocQuestNpcModelLayoutFixer() {}  // deleting 0x1407c0160
};

// RTTI QuestNpcModel (vtable dat_141109ed8, 0x80 bytes): the character model
// of a quest NPC. It loads the NPC's files, builds its Chara, plays its idle
// and talk motions, turns it toward the player and keeps a physics body.
// GUESS: method and member names.
class QuestNpcModel : public QlocQuestNpcModelLayoutFixer {
public:
    QuestNpcModel();            // 0x1407c00d0
    ~QuestNpcModel() override;  // deleting 0x1407c01a0

    void EndTalk();                                // 0x1407c0250
    void PlayIdleMotion();                         // 0x1407c0260
    void PlayTalkMotion();                         // 0x1407c02b0
    void PlayReplyMotion();                        // 0x1407c0300
    void Draw(Eva::EmDrawContext* ctx);            // 0x1407c0370
    void DrawShadow(Eva::EmDrawContext* ctx);      // 0x1407c0390
    Eva::EmVector GetPosition();                   // 0x1407c03e0
    void CreateBody();                             // 0x1407c0410
    int IsLoaded();                                // 0x1407c0440
    int IsReplying();                              // 0x1407c0480
    int IsTalking();                               // 0x1407c04a0
    int Load(int chara, int costume, int mob);     // 0x1407c04c0
    void SetMotion(int kind, int id);              // 0x1407c08b0
    void SetBodyCollision(int enable);             // 0x1407c08e0
    void TurnTo(const Eva::EmVector& direction);   // 0x1407c0940
    void SetTalkMotion(int id, int reply);         // 0x1407c0a10
    void SetIdleMotion(int id, int reply);         // 0x1407c0a80
    void SetReplyMotion(int id, int reply);        // 0x1407c0af0
    void Update(float elapsed);                    // 0x1407c0b60
    void UpdateMotion(float elapsed);              // 0x1407c0ce0
    void UpdateLookAt();                           // 0x1407c0f00
    void DestroyBody();                            // 0x1407c1130
    void CreateBody(const Eva::EmVector& position);  // 0x1407c1200
    void CreateChara();                            // 0x1407c1460
    // Out-of-line in other units (identical-code folded).
    void DrawSubScene7(Eva::EmDrawContext* ctx);   // ICF 0x1403f13e0: m_chara10->vf11
    void SetSound(int sound);                      // ICF 0x1407727a0: m_sound4c

private:
    void ChangeMotion(int kind, int id);           // inline; out-of-line as SetMotion
    void LoadFile(int slot, const char* path);     // inline
    void ApplyPosition();                          // inline in CreateChara
    void ApplyRotation();                          // inline in CreateChara

public:

    Common::CharaResourceBase* m_resource08;  // +0x08
    Common::IChara* m_chara10;         // +0x10
    int m_chara18;                     // +0x18
    int m_costume1c;                   // +0x1c
    int m_motionKind20;                // +0x20
    int m_motion24;                    // +0x24
    int m_talkState28;                 // +0x28: 0 idle, 1 talking, 2 replying, 3 ended
    int m_idleMotion2c;                // +0x2c
    int m_replyMotion30;               // +0x30
    int m_talkMotion34;                // +0x34
    int m_lookTarget38;                // +0x38
    Common::CharaBodyId m_body3c;      // +0x3c
    float m_angle40;                   // +0x40
    float m_targetAngle44;             // +0x44
    float m_turnRate48;                // +0x48
    int m_sound4c;                     // +0x4c
    Eva::EmVector m_position50;        // +0x50
    Eva::EmVector m_rotation60;        // +0x60 (euler angles)
    QuestNpcModelOwner* m_owner70;     // +0x70
    int m_hasBody78;                   // +0x78
    int m_playMotion7c;                // +0x7c
};
static_assert(sizeof(QuestNpcModel) == 0x80, "observed layout end");

}  // namespace Quest
}  // namespace Game
}  // namespace XG
