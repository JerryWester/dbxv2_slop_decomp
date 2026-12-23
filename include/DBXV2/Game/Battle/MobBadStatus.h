#pragma once

namespace XG {
namespace Game {
namespace Sound {
class Handle;
}
namespace Battle {

class Mob;
class MobRelation;
class MobStatusHook;
struct MobObj11A8;
struct MobObj11B0;
struct MobObj11B8;
class MobSkillSeal;

// A time in 16.16 fixed point.
struct MobStatusTime {
    MobStatusTime() {}
    MobStatusTime(int raw) : m_raw00(raw) {}
    explicit MobStatusTime(float value) : m_raw00(static_cast<int>(value * 65536.0f)) {}
    float ToFloat() const { return static_cast<float>(m_raw00 & 0xffff) / 65536.0f + static_cast<float>(m_raw00 >> 16); }
    bool operator==(const MobStatusTime& other) const { return m_raw00 == other.m_raw00; }
    int m_raw00;
};

// What one bad status does to its fighter. Times are in frames, except the one Start gets, which is in seconds
// (0 for a status without an end).
class IBadStatusImp {
public:
    virtual ~IBadStatusImp() {}
    virtual void Reset(Mob* mob) = 0;                                          // slot 1 (GUESS: names of the slots)
    virtual void Start(Mob* mob, float scale, const MobStatusTime* time) = 0;  // slot 2
    virtual int Update(Mob* mob, const MobStatusTime* step) = 0;               // slot 3, 1 when it is over
    virtual void End(Mob* mob) = 0;                                            // slot 4
};
// Turned into candy.
class BadStatusCandy : public IBadStatusImp {
public:
    BadStatusCandy() : m_time08(0) {}
    void Reset(Mob* mob) override;                                          // 0x140104790
    void Start(Mob* mob, float scale, const MobStatusTime* time) override;  // 0x1401049b0
    int Update(Mob* mob, const MobStatusTime* step) override;               // 0x140104d30
    void End(Mob* mob) override;                                            // 0x140104420

    MobStatusTime m_time08;
};
class BadStatusStun : public IBadStatusImp {
public:
    BadStatusStun() : m_time08(0) {}
    void Reset(Mob* mob) override { m_time08 = 0; }
    void Start(Mob* mob, float scale, const MobStatusTime* time) override;  // 0x140104cd0
    int Update(Mob* mob, const MobStatusTime* step) override { return 0; }
    void End(Mob* mob) override {}

    MobStatusTime m_time08;  // the state of the stun counts it down
};
class BadStatusPoison : public IBadStatusImp {
public:
    BadStatusPoison() : m_damage08(0.0f), m_time0c(0), m_endless10(0) {}
    void Reset(Mob* mob) override { m_damage08 = 0.0f; }
    void Start(Mob* mob, float scale, const MobStatusTime* time) override;  // 0x140104b20
    int Update(Mob* mob, const MobStatusTime* step) override;               // 0x140104ea0
    void End(Mob* mob) override;                                            // 0x1401046b0

    float m_damage08;  // in a frame
    MobStatusTime m_time0c;
    int m_endless10;
};
class BadStatusMoveDown : public IBadStatusImp {
public:
    BadStatusMoveDown() : m_rate08(0.0f), m_time0c(0), m_endless10(0) {}
    void Reset(Mob* mob) override {}
    void Start(Mob* mob, float scale, const MobStatusTime* time) override;  // 0x140104a50
    int Update(Mob* mob, const MobStatusTime* step) override;               // 0x140104df0
    void End(Mob* mob) override;                                            // 0x140104670

    float m_rate08;
    MobStatusTime m_time0c;
    int m_endless10;
};
// Has to fight the one who provoked it.
class BadStatusProvocation : public IBadStatusImp {
public:
    BadStatusProvocation() : m_by08(nullptr) {}
    void Reset(Mob* mob) override {}
    void Start(Mob* mob, float scale, const MobStatusTime* time) override;  // 0x140104c00
    int Update(Mob* mob, const MobStatusTime* step) override;               // 0x140104fc0
    void End(Mob* mob) override;                                            // 0x140104710

    Mob* m_by08;
};
class BadStatusMarking : public IBadStatusImp {
public:
    BadStatusMarking() : m_time08(0), m_endless0c(0) {}
    void Reset(Mob* mob) override {}
    void Start(Mob* mob, float scale, const MobStatusTime* time) override;  // 0x140104a00
    int Update(Mob* mob, const MobStatusTime* step) override;               // 0x140104d70
    void End(Mob* mob) override;                                            // 0x140104530

    MobStatusTime m_time08;
    int m_endless0c;
};

// Owns a sound.
struct MobStatusSound {
    ~MobStatusSound() { Stop(); }
    void Stop();
    Sound::Handle* m_handle00;
};

// The bad statuses of a fighter, Mob +0xfb0 (GUESS: names). Mob +0x68 says which ones it should have, a bit for each.
struct MobBadStatus {
    enum { kCandy, kStun, kPoison, kMoveDown, kProvocation, kMarking, kCount = 22 };

    MobBadStatus();                                      // 0x1401040f0
    ~MobBadStatus();                                     // 0x140104370
    void GetScale(int status, float* out) const;         // 0x140104750
    MobStatusTime GetStunTime() const;                   // 0x140104760
    void GetTime(int status, MobStatusTime* out) const;  // 0x140104780
    void Cancel(int status);                             // 0x1401047a0
    void OnStateChange(int state);                       // 0x140104800
    void Clear();                                        // 0x140104820
    void SetOwner(Mob* mob);                             // 0x140104980
    void SetScale(int status, float scale);              // 0x140104990
    void SetTime(int status, const int* time);           // 0x1401049a0
    void Update(const MobStatusTime* step);              // 0x140105080
    void UpdateSound(int status);                        // 0x140105540

private:
    void ClearInline();

public:
    Mob* m_owner000;
    unsigned int m_active008;       // the ones that were on in the last frame
    unsigned char m_pad00c[0x04];
    IBadStatusImp* m_imps010[kCount];  // null for the ones that other code deals with
    BadStatusCandy m_candy0c0;
    BadStatusStun m_stun0d0;
    BadStatusPoison m_poison0e0;
    BadStatusMoveDown m_moveDown0f8;
    BadStatusProvocation m_provocation110;
    BadStatusMarking m_marking120;
    float m_scales130[kCount];
    int m_times188[kCount];         // seconds, 16.16
    MobStatusSound m_sound1e0;      // of the candy
    MobRelation* m_relation1e8;  // +0x1e8 (Mob +0x1198)
    MobStatusHook* m_hook1f0;    // +0x1f0 (Mob +0x11a0)
    MobObj11A8* m_obj1f8;        // +0x1f8 (Mob +0x11a8)
    MobObj11B0* m_obj200;        // +0x200 (Mob +0x11b0)
    MobObj11B8* m_obj208;        // +0x208 (Mob +0x11b8)
    MobSkillSeal* m_seal210;     // +0x210 (Mob +0x11c0)
    unsigned char m_pad218[0x08];
};
static_assert(sizeof(MobBadStatus) == 0x220, "MobBadStatus size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG

// The effect 0x4d of a fighter (GUESS: names).
void MobStopStatusVfx(XG::Game::Battle::Mob* mob);           // 0x1401051b0
void MobRestartStatusVfx(XG::Game::Battle::Mob* mob);        // 0x140105290
void MobPlayStatusVfx(XG::Game::Battle::Mob* mob, int stop);  // 0x1401053a0
