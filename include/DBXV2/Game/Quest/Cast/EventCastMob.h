#pragma once
#include <vector>
#include "XG/Monitor.h"
#include "Game/Battle/NeQuestCast.h"
#include "Game/Quest/Cast/EventCast.h"

namespace XG {
namespace Game {
namespace Quest {
namespace Cast {

// Quest cast network packet header: the mob cast keeps the requests it sent,
// and an answer removes the request with the same sequence number (+0x0c).
// GUESS: all names.
struct CastPacket {
    Battle::NePacketHead m_head00;
    short m_player08;         // the sender's player index
    unsigned short m_flags0a;  // bit 0: set by the sender
    int m_seq0c;
};
// AreaChange request and answer (vf124, vf136).
struct CastAreaPacket : CastPacket {
    int m_unknown10;
    short m_master14;
    short m_old16;
    unsigned short m_count18;
    unsigned short m_pad1a;
};
// Paramater request and answer (vf125, vf137).
struct CastParamPacket : CastPacket {
    int m_unknown10;
    int m_value14;
    short m_value18;
    unsigned short m_half1a;
};
// Dead / Rebirth request and answer (vf122/vf134, vf123/vf135).
struct CastSimplePacket : CastPacket {
    int m_unknown10;
};
// Replace request and answer (vf127, vf139).
struct CastReplacePacket : CastPacket {
    int m_unknown10;
    int m_value14;
};
// Damage request and answer (vf126, vf138).
struct CastDamagePacket : CastPacket {
    int m_unknown10;
    unsigned short m_kind14;  // low 12 bits: kind; bit 12: keep
    unsigned short m_half16;  // half float damage
    short m_id18;
    short m_player1a;
};
struct CastIntPacket : CastPacket {
    int m_unknown10;
    int m_value14;
    int m_value18;
    int m_value1c;
};
// RisanParentChange request and answer (vf129, vf141).
struct CastBytePacket : CastPacket {
    int m_unknown10;
    signed char m_value14;
    unsigned char m_pad15[3];
};
// Spawn request (vf121 / SendSpawn / vf133).
struct CastSpawnPacket : CastPacket {
    int m_unknown10;               // +0x10
    unsigned int m_flagWord14;     // +0x14
    float m_life18;                // +0x18
    float m_scale1c;               // +0x1c
    unsigned short m_kiHalf20;     // +0x20
    unsigned short m_staminaHalf22;// +0x22
    signed char m_vals24[7];       // +0x24..+0x2a (team, state, val24, val2c, val30, val34, side)
    unsigned char m_dmg00_2b;      // +0x2b
    unsigned char m_dmg1c_2c;      // +0x2c
    unsigned char m_extra2d;       // +0x2d
    short m_action2e;              // +0x2e
    short m_val28_30;              // +0x30
    unsigned short m_dmg08Half32;  // +0x32
    unsigned short m_dmg30Half34;  // +0x34
    unsigned short m_posXHalf36;   // +0x36
    unsigned short m_posYHalf38;   // +0x38
    unsigned short m_posZHalf3a;   // +0x3a
    float m_dmg20_3c;              // +0x3c
    float m_dmg24_40;              // +0x40
    int m_dmg28_44;                // +0x44
    int m_dmg2c_48;                // +0x48
    unsigned short m_dmg3c_4c;     // +0x4c
    unsigned char m_val38c_4e;     // +0x4e
    unsigned char m_flag2fc6_4f;   // +0x4f
    int m_values330_50[7];         // +0x50..+0x6c
};
static_assert(sizeof(CastSimplePacket) == 0x14, "Simple payload");
static_assert(sizeof(CastReplacePacket) == 0x18, "Replace payload");
static_assert(sizeof(CastAreaPacket) == 0x1c, "Area payload");
static_assert(sizeof(CastParamPacket) == 0x1c, "Param payload");
static_assert(sizeof(CastDamagePacket) == 0x1c, "Damage payload");
static_assert(sizeof(CastIntPacket) == 0x20, "Int payload");
static_assert(sizeof(CastBytePacket) == 0x18, "RisanParentChange payload");
static_assert(sizeof(CastSpawnPacket) == 0x6c, "Spawn payload");
// Element records of the mob cast's request lists: packet + resend timing.
struct MobCastRecord28 {
    union {
        struct {
            unsigned char m_unknown00[0x0c];
            int m_seq0c;
            unsigned char m_unknown10[0x04];
        };
        CastSimplePacket m_packet;
    };
    float m_timer;
    float m_interval;
    int m_count;
    int m_limit;
    int m_unknown;
};
struct MobCastRecord2c {
    union {
        struct {
            unsigned char m_unknown00[0x0c];
            int m_seq0c;
            unsigned char m_unknown10[0x08];
        };
        CastReplacePacket m_packet;
        CastBytePacket m_byte;
    };
    float m_timer;
    float m_interval;
    int m_count;
    int m_limit;
    int m_unknown;
};
struct MobCastRecord30 {
    union {
        struct {
            unsigned char m_unknown00[0x0c];
            int m_seq0c;
            unsigned char m_unknown10[0x0c];
        };
        CastAreaPacket m_area;
        CastParamPacket m_param;
        CastDamagePacket m_damage;
    };
    float m_timer;
    float m_interval;
    int m_count;
    int m_limit;
    int m_unknown;
};
struct MobCastRecord34 {
    union {
        struct {
            unsigned char m_unknown00[0x0c];
            int m_seq0c;
            unsigned char m_unknown10[0x10];
        };
        CastIntPacket m_packet;
    };
    float m_timer;
    float m_interval;
    int m_count;
    int m_limit;
    int m_unknown;
};
static_assert(sizeof(MobCastRecord28) == 0x28, "MobCastRecord28 size");
static_assert(sizeof(MobCastRecord2c) == 0x2c, "MobCastRecord2c size");
static_assert(sizeof(MobCastRecord30) == 0x30, "MobCastRecord30 size");
static_assert(sizeof(MobCastRecord34) == 0x34, "MobCastRecord34 size");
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

    void vf03() override;                                   // 0x1407d2840
    void vf04() override;                                   // 0x1407d1a00
    void vf05() override;                                   // 0x1407d1950
    void vf06(void* target, void* source) override;         // 0x1407d4ce0
    void vf08(int a, int b) override;                       // 0x1407d3400
    void vf10(float delta) override;                        // 0x1407d3100
    void vf11(float delta) override;                        // 0x1407d55d0
    void vf12(float delta) override;
    void vf13(float delta) override;                        // 0x1407d6b60
    int vf14(int player) override;                          // 0x1407d5270                        // 0x1407d30d0
    void vf15(int unused, int code, int master, int state) override;  // 0x1407d52f0
    void vf16() override;                                   // 0x1407d0e40
    void SetAction(int action, int arg) override;           // [17] 0x1407d2cf0
    void vf18() override;                                   // 0x1407d1a90
    void vf19(int a, int b, int c) override;                // 0x1407d42f0
    void vf20() override;                                   // 0x1407d5350
    void JoinAlly() override;                               // [21] 0x1407d0a80
    void vf22() override;                                   // 0x1407d2390
    void vf23() override;                                   // 0x1407d30c0
    void vf24(float ratio, int value) override;             // 0x1407d32c0
    void SetState(int state, int value) override;           // [25] 0x1407d3280
    void vf26() override;                                   // 0x1407d1420
    void vf27(int value) override;                          // 0x1407d1cb0
    void vf28() override;                                   // 0x1407d2250
    void vf31(int id, int kind, float damage, int keep, int player) override;  // 0x1407d10f0
    void SetPosition(const Eva::EmVector* pos, const Eva::EmVector* dir) override;  // [32] 0x1407d2ee0
    void vf33() override;                                   // 0x1407d5130
    void vf34() override;                                   // 0x1407d2fe0
    void SetTeamSide(int side) override;                    // [35] 0x1407d4bc0
    Battle::Mob* vf37() override;                           // 0x1407d1bd0
    void vf39(int value) override;                          // 0x1407d10b0
    void vf40(EventMobBattleParam* param, int reset, int copy330, int unused, int useParam) override;  // 0x1407d47e0
    void vf41() override;
    void vf60(int a, int b, const Eva::EmVector& pos, const Eva::EmVector& dir) override;  // 0x1407d4270                                   // 0x1407d3940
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
    void vf55(int a, int slot) override;                    // 0x1407d3d80
    void vf56(int kind) override;                           // 0x1407d3d10
    void vf57(int a, int b, int c, int usePos, int useDir) override;  // 0x1407d4000
    void vf58(int owner, float life, float lifeMax, float value310, float ki, float value30c,
              float life318) override;                      // 0x1407d3c70
    void vf59(int a, int b) override;                       // 0x1407d41a0
    void SetGoal(int code) override;                        // [62] 0x1407d3b00
    void vf64() override;
    void vf65(int on, int a, int b, float x, float y, float z) override;  // 0x1407d3bb0                                   // 0x1407d3c30
    int vf66() override;                                    // 0x1407d2710
    int vf67() override;                                    // 0x1407d2720
    int vf68() override;                                    // 0x1407d27c0
    int vf72() override;                                    // 0x1407d2440
    int vf73(int player) override;                          // 0x1407d23f0
    int vf75() override;                                    // 0x1407d2730
    int vf78() override;                                    // 0x1407d2450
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
    void vf120(float delta) override;                       // 0x1407d4450
    void vf121(int on) override;                            // 0x1407d86a0
    void vf122() override;                                  // 0x1407d8ff0
    void vf123(float value) override;                       // 0x1407d9500
    void vf124(int old, int master) override;               // 0x1407d8500
    void vf125(int a, int b, float value) override;         // 0x1407d9300
    void vf126(int id, int kind, float damage, int keep, int player) override;  // 0x1407d8d90
    void vf127(int value) override;                         // 0x1407d9690
    void PlayEffect(int kind, int value, int extra) override;  // [128] 0x1407d9180
    void vf129(int value) override;                         // 0x1407d9840
    int vf133(const CastPacket* packet) override;           // 0x1407d74d0
    int vf134(const CastPacket* packet) override;           // 0x1407d7dd0
    int vf135(const CastPacket* packet) override;           // 0x1407d8320
    int vf136(const CastPacket* packet) override;           // 0x1407d72f0
    int vf137(const CastPacket* packet) override;           // 0x1407d7f50
    int vf138(const CastPacket* packet) override;           // 0x1407d7ca0
    int vf139(const CastPacket* packet) override;           // 0x1407d83e0
    int vf140(const CastPacket* packet) override;           // 0x1407d7e90
    int vf141(const CastPacket* packet) override;           // 0x1407d8490
    void vf143(int kind, int a, int b) override;            // 0x1407d6600
    virtual void vf151(EventMobBattleParam* param) {}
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
    void SyncFlags2f8(unsigned int mask);                   // 0x1407d6880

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
    float m_value49c;
    __int64 m_value4a0;
    float m_value4a8;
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
