#pragma once
// Local views of the stage markers that the DM2 skill states look up.
// GUESS: all names.
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>
#include <xmmintrin.h>
#include "Eva/EmMath.h"
#include "XG/DateTime.h"

namespace XG {
namespace Game {
namespace Battle {

class Mob;

struct Dm2StageMarker {
    std::string GetName() const { return m_name28.c_str(); }

    unsigned char m_unknown00[0x28];
    std::string m_name28;
    unsigned char m_unknown48[0xd0 - 0x48];
    Eva::EmVector m_positionD0;
};
struct Dm2StageMap {
    Dm2StageMarker* GetMarker(int index);  // sub_140345d00
    int GetMarkerCount() const { return static_cast<int>(m_markers270.size()); }

    unsigned char m_unknown000[0x270];
    std::vector<Dm2StageMarker*> m_markers270;
};
struct Dm2LocalView {
    int GetLocal();  // nt_training_qol_140092050
};
struct Dm2BattleMgr {
    void ResetArea();                          // sub_140153ae0
    void SetAreaShot(int index, void* shot);   // sub_140157fc0
    int IsSameSide(int a, int b);              // sub_140156480, 1 for the same side or the same fighter
    int CheckPair(int a, int b);               // sub_140156210
    Mob* GetMob(int index) { return static_cast<unsigned int>(index) < 14 ? m_mobs3a58[index] : nullptr; }

    unsigned char m_unknown0000[0x7c];
    Dm2LocalView m_view7c;
    unsigned char m_unknown007d[0x3960 - 0x7d];
    Dm2StageMap* m_map3960;
    unsigned char m_unknown3968[0x3a58 - 0x3968];
    Mob* m_mobs3a58[14];
};

extern "C" {
extern Dm2BattleMgr* g_battleMgr1415681c0;    // 0x1415681c0
extern const char* g_dm2UltMarker141487d50;   // "DM2_ULT"
extern const char* g_dm2BblMarker141487d58;   // "SPA_BBL"
extern const char* g_dm2WarpMarker141487d60;  // "DM2_WARP_POS_OUTSIDE"

Eva::EmVector* MobGetCenterPos(Mob* mob, Eva::EmVector* outPos);    // 0x1400c8550
int IsMobRemote(Mob* mob);                                          // 0x1400d02d0
void MobSetPosition(Mob* mob, const Eva::EmVector* pos, int flag);  // 0x1400d9290
void MobSetPitch(Mob* mob, float pitch, int flag);                  // 0x1400e7950
}

template <class T>
inline T& MobField(Mob* mob, int offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<std::uint8_t*>(mob) + offset);
}
inline int IsRemoteControlled(Mob* mob) {
    return IsMobRemote(mob) != 0 && MobField<int>(mob, 0x273c) == 1;
}
inline Dm2StageMap* GetStageMap() {
    Dm2BattleMgr* mgr = g_battleMgr1415681c0;
    return mgr != nullptr ? mgr->m_map3960 : nullptr;
}
inline float LengthSq3(const Eva::EmVector& v) {
    return v.y * v.y + v.x * v.x + v.z * v.z;
}
inline float Distance3(const Eva::EmVector& a, const Eva::EmVector& b) {
    Eva::EmVector d = a - b;
    return std::sqrt(LengthSq3(d));
}
inline void GetLocalDateTime(DateTime& date) {
    _FILETIME now;
    GetTickTimeLocal(now);
    ConvertDateTime(now, date);
}
inline unsigned int GetTimeSeed() {
    DateTime date;
    GetLocalDateTime(date);
    return (date.millisecond << 16) | date.second;
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
