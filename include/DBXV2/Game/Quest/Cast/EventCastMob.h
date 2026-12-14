#pragma once
#include <vector>
#include "XG/Monitor.h"
#include "Game/Quest/Cast/EventCast.h"

namespace XG {
namespace Game {
namespace Quest {
namespace Cast {

// Element records of the mob cast's lists; only their sizes are known.
// GUESS: all names.
struct MobCastRecord28 {
    unsigned char m_unknown00[0x28];
};
struct MobCastRecord2c {
    unsigned char m_unknown00[0x2c];
};
struct MobCastRecord30 {
    unsigned char m_unknown00[0x30];
};
struct MobCastRecord34 {
    unsigned char m_unknown00[0x34];
};
struct MobCastCounter {
    int m_count00;
    int m_value04;
};
// Position and direction (two 16-byte vectors), zeroed by the constructor.
struct MobCastBlock {
    __int64 m_value00;
    __int64 m_value08;
    __int64 m_value10;
    __int64 m_value18;
    const Eva::EmVector* GetPos() const { return reinterpret_cast<const Eva::EmVector*>(&m_value00); }
    const Eva::EmVector* GetDir() const { return reinterpret_cast<const Eva::EmVector*>(&m_value10); }
};

// RTTI EventCastMob (vtable dat_14110d2d8, 154 slots, 0x5d0 bytes): a cast
// backed by a battle mob (vf37). The base of the com, NPC, player and
// Shenron casts. GUESS: slot and field names.
class EventCastMob : public EventCast {
public:
    EventCastMob();            // 0x1407d06d0
    ~EventCastMob() override;  // 0x1407d0900; deleting 0x1407d09b0

    void vf04() override;                                   // 0x1407d1a00
    void vf05() override;                                   // 0x1407d1950
    void vf10(float delta) override;                        // 0x1407d3100
    void vf12(float delta) override;
    int vf14(int player) override;                          // 0x1407d5270                        // 0x1407d30d0
    void vf15(int unused, int code, int master, int state) override;  // 0x1407d52f0
    void vf16() override;                                   // 0x1407d0e40
    void SetAction(int action, int arg) override;           // [17] 0x1407d2cf0
    void vf18() override;                                   // 0x1407d1a90
    void JoinAlly() override;                               // [21] 0x1407d0a80
    void vf22() override;                                   // 0x1407d2390
    void vf23() override;                                   // 0x1407d30c0
    void vf24(float ratio, int value) override;             // 0x1407d32c0
    void SetState(int state, int value) override;           // [25] 0x1407d3280
    void vf26() override;                                   // 0x1407d1420
    void vf28() override;                                   // 0x1407d2250
    void vf31(int id, int kind, float damage, int keep, int player) override;  // 0x1407d10f0
    void SetPosition(const Eva::EmVector* pos, const Eva::EmVector* dir) override;  // [32] 0x1407d2ee0
    void vf34() override;                                   // 0x1407d2fe0
    void SetTeamSide(int side) override;                    // [35] 0x1407d4bc0
    Battle::Mob* vf37() override;                           // 0x1407d1bd0
    void vf39(int value) override;                          // 0x1407d10b0
    void vf41() override;                                   // 0x1407d3940
    void vf42() override;                                   // 0x1407d0af0
    void vf43() override;                                   // 0x1407d0c60
    void vf44(int value, float time, int extra) override;   // 0x1407d1370
    void vf47() override;                                   // 0x1407d1470
    void vf07() override;                                   // 0x1407d4c50
    void vf29(int on) override;                             // 0x1407d4bd0
    void vf30(int on, float value) override;                // 0x1407d51f0
    void vf45() override;                                   // 0x1407d3320
    void vf48() override;                                   // 0x1407d23e0
    void vf49() override;                                   // 0x1407d0ad0
    void vf50(int player) override;                         // 0x1407d17c0
    void vf51(int a, int b) override;                       // 0x1407d22c0
    void vf52() override;
    void vf61(int arg) override;                            // 0x1407d3960                                   // 0x1407d2290
    void vf56(int kind) override;                           // 0x1407d3d10
    void vf58(int owner, float life, float lifeMax, float value310, float ki, float value30c,
              float life318) override;                      // 0x1407d3c70
    void SetGoal(int code) override;                        // [62] 0x1407d3b00
    void vf64() override;
    void vf65(int on, int a, int b, float x, float y, float z) override;  // 0x1407d3bb0                                   // 0x1407d3c30
    int vf66() override;                                    // 0x1407d2710
    int vf67() override;                                    // 0x1407d2720
    int vf68() override;                                    // 0x1407d27c0
    int vf72() override;                                    // 0x1407d2440
    int vf73(int player) override;                          // 0x1407d23f0
    int vf75() override;                                    // 0x1407d2730
    int vf79(EventCast* other) override;                    // 0x1407d26d0
    int vf80(int player) override;                          // 0x1407d26c0
    int vf81() override;                                    // 0x1407d26b0
    int vf83() override;                                    // 0x1407d1ca0
    int GetTeam() override;                                 // [85] 0x1407d1b70
    __int64 vf86() override;                                // 0x1407d1c70
    void SetMode(int mode) override;                        // [88] 0x1407d5180
    void vf90(__int64 value) override;                      // 0x1407d4bb0
    void SetSkin(int skin) override;                        // [100] 0x1407d4770
    void vf101(float value) override;                       // 0x1407d4b70
    void vf109(int value) override;                         // 0x1407d4b60
    int vf108(int id, int code, int master) override;       // 0x1407d2600
    int vf111() override;                                   // 0x1407d2800
    int vf117() override;                                   // 0x1407d2570
    int vf118() override;                                   // 0x1407d25c0
    void vf130(int id, int value) override;                 // 0x1407d3820
    void vf131() override;                                  // 0x1407d3800
    void vf145(int id) override;                            // 0x1407d37e0
    void vf146(int team) override;                          // 0x1407d3880
    void vf149(int code) override;                          // 0x1407d38b0
    virtual void vf151() {}
    virtual void vf152(float delta);                        // 0x1407d57f0
    virtual void vf153(float delta);                        // 0x1407d1830

    void Clear();                                           // 0x1407d9950
    void UpdateControl();                                   // 0x1407d0dd0
    void SetQuestCharaIndex(int index, int full);           // 0x1407d0e70
    void Attach(EventCast* other);                          // 0x1407d1640
    __int64 Get4a0();
    inline int Has4(int id);                                       // 0x1407d1b60
    void Revive(int value);                                 // 0x1407d2d80
    void SetQuestCharaId(int id, int full);                 // 0x1407d3000

    int m_value470;
    int m_value474;
    int m_value478;
    float m_value47c;
    float m_value480;
    float m_value484;
    int m_value488;
    int m_value48c;
    int m_value490;
    int m_value494;
    float m_value498;
    int m_value49c;
    __int64 m_value4a0;
    int m_value4a8;
    float m_value4ac;
    MobCastCounter m_counter4b0;
    int m_value4b8;
    std::vector<MobCastRecord28> m_list4c0;
    std::vector<MobCastRecord28> m_list4d8;
    std::vector<MobCastRecord30> m_list4f0;
    std::vector<MobCastRecord30> m_list508;
    std::vector<MobCastRecord30> m_list520;
    std::vector<MobCastRecord2c> m_list538;
    std::vector<MobCastRecord34> m_list550;
    std::vector<MobCastRecord2c> m_list568;
    int m_value580;
    XG::Monitor m_monitor588;
    MobCastBlock m_block5b0;
};
static_assert(sizeof(EventCastMob) == 0x5d0, "EventCastMob size");

}  // namespace Cast
}  // namespace Quest
}  // namespace Game
}  // namespace XG
