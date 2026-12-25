#include "Game/Lobby/LobbyCharaUtil.h"

#include <cmath>
#include <vector>

#include "Game/Lobby/CharaStateUtil.h"

namespace XG {
namespace Game {
int CharCodeToId(const char* code);  // 0x140290000

namespace Battle {
void MatrixFromQuat(Eva::EmMatrix* out, const Eva::EmQuat* quat);  // 0x140096e50
}

namespace Lobby {

extern const char* g_lobby_chara_codes[9];   // dat_1414b92e0 "TK3" to "XAC"
extern const char* g_lobby_avatar_codes[8];  // dat_1414b9330 "HUM" to "MAF"
extern float g_lobby_front_cos;              // dat_1414b9370, 45 degrees
extern float g_lobby_back_cos;               // dat_1414b9374, 135 degrees
extern std::vector<int> g_lobby_chara_ids;   // dat_14158b6c8
extern std::vector<int> g_lobby_avatar_ids;  // dat_14158b6e0

namespace {

// Angles are kept as multiples of 2 pi / 65536.
__forceinline float FromSteps(float steps) {
    float rounded = steps >= 0.0f ? steps + 0.5f : steps - 0.49999994f;
    return static_cast<float>(static_cast<unsigned short>(static_cast<int>(static_cast<float>(static_cast<int>(rounded))))) *
           9.58738019e-05f;
}
__forceinline float LengthOf(const Eva::EmVector& v) { return std::sqrt(v.y * v.y + v.x * v.x + v.z * v.z); }
__forceinline void MakeUnit(Eva::EmVector* v) {
    float length = LengthOf(*v);
    if (length != 0.0f) {
        v->v = _mm_mul_ps(v->v, _mm_set1_ps(1.0f / length));
    }
}
__forceinline Eva::EmVector UnitOf(Eva::EmVector v) {
    MakeUnit(&v);
    return v;
}
__forceinline void MakeLevelUnit(Eva::EmVector* v) {
    float length = std::sqrt(v->z * v->z + v->x * v->x);
    if (length != 0.0f) {
        v->v = _mm_mul_ps(v->v, _mm_set1_ps(1.0f / length));
    }
}
__forceinline float DotOf(const Eva::EmVector& a, const Eva::EmVector& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
__forceinline Eva::EmVector Cross(const Eva::EmVector& a, const Eva::EmVector& b) {
    return Eva::EmVector(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x, a.w);
}
__forceinline float ClampUnit(float value) {
    float clamped = -1.0f;
    if (value >= -1.0f) {
        clamped = value < 1.0f ? value : 1.0f;
    }
    return clamped;
}
// The z axis of a matrix.
__forceinline __m128 Forward(Eva::EmMatrix m) {
    return _mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(0.0f), m.r[1]), _mm_mul_ps(_mm_set1_ps(0.0f), m.r[0])),
                      _mm_mul_ps(_mm_set1_ps(1.0f), m.r[2]));
}

}  // namespace

int sub_1404a4bc0(const Eva::EmVector* dir, const Eva::EmVector* front) {
    Eva::EmVector flat = *dir;
    Eva::EmVector flatFront = *front;
    flat.y = 0.0f;
    flatFront.y = 0.0f;
    MakeLevelUnit(&flat);
    MakeLevelUnit(&flatFront);
    float cosine = DotOf(flatFront, flat);
    if (cosine > g_lobby_front_cos) {
        return LOBBY_SIDE_FRONT;
    }
    if (cosine < g_lobby_back_cos) {
        return LOBBY_SIDE_BACK;
    }
    return Cross(flat, flatFront).y >= 0.0f ? LOBBY_SIDE_LEFT : LOBBY_SIDE_RIGHT;
}

Eva::EmVector sub_1404a50a0(ILobbyChara* chara, float maxTurn) {
    if (chara == nullptr) {
        return Eva::EmMathConst::vUp;
    }
    Eva::EmVector direction;
    direction = UnitOf(sub_1404a4d70(chara));
    return direction;
}

void sub_1404a5130(const Eva::EmVector* rotation, float* pitch, float* yaw) {
    if (pitch == nullptr && yaw == nullptr) {
        return;
    }
    Eva::EmMatrix matrix;
    Battle::MatrixFromQuat(&matrix, reinterpret_cast<const Eva::EmQuat*>(rotation));
    Eva::EmVector dir;
    dir.v = Forward(matrix);
    DirToAngles(&dir, nullptr, pitch, yaw);
}

void DirToTurnedAngles(const Eva::EmVector* dir, float* pitch, float* yaw) {
    DirToAngles(dir, nullptr, pitch, yaw);
    if (pitch != nullptr) {
        *pitch = FromSteps(*pitch * -10430.378f);
    }
    if (yaw != nullptr) {
        *yaw = FromSteps(*yaw * 10430.378f + 32768.0f);
    }
}

void DirToAngles(const Eva::EmVector* dir, const float* offset, float* pitch, float* yaw) {
    Eva::EmVector unit = *dir;
    MakeUnit(&unit);
    if (yaw != nullptr) {
        float angle = std::atan2(unit.x, unit.z);
        if (offset != nullptr) {
            angle += offset[1];
        }
        *yaw = FromSteps(angle * 10430.378f);
    }
    if (pitch != nullptr) {
        float angle = std::asin(ClampUnit(unit.y));
        if (offset != nullptr) {
            angle += offset[0];
        }
        *pitch = angle;
    }
}

int GetBuildOfChara(int id) {
    int build = LOBBY_BUILD_NMC;
    for (unsigned int i = 0; i < g_lobby_avatar_ids.size(); ++i) {
        if (id == g_lobby_avatar_ids[i]) {
            switch (i) {
            case 0:
            case 2:
                build = LOBBY_BUILD_MALE;
                break;
            case 1:
            case 3:
            case 7:
                build = LOBBY_BUILD_FEMALE;
                break;
            case 4:
                build = LOBBY_BUILD_NMC;
                break;
            case 5:
                build = LOBBY_BUILD_FRI;
                break;
            case 6:
                build = LOBBY_BUILD_MAM;
                break;
            }
            break;
        }
    }
    return build;
}

void InitCharaIds() {
    g_lobby_chara_ids.clear();
    g_lobby_avatar_ids.clear();
    for (int i = 0; i < sizeof(g_lobby_chara_codes) / sizeof(g_lobby_chara_codes[0]); ++i) {
        g_lobby_chara_ids.push_back(CharCodeToId(g_lobby_chara_codes[i]));
    }
    for (int i = 0; i < sizeof(g_lobby_avatar_codes) / sizeof(g_lobby_avatar_codes[0]); ++i) {
        g_lobby_avatar_ids.push_back(CharCodeToId(g_lobby_avatar_codes[i]));
    }
}

int sub_1404a58e0(int id) {
    int result = 1;
    for (unsigned int i = 0; i < g_lobby_chara_ids.size(); ++i) {
        if (id == g_lobby_chara_ids[i]) {
            result = 0;
            break;
        }
    }
    return result;
}

int sub_1404a5920(const Eva::EmVector* forward, const Eva::EmVector* offset, float range) {
    Eva::EmVector flatForward = *forward;
    Eva::EmVector flatOffset = *offset;
    flatForward.y = 0.0f;
    flatOffset.y = 0.0f;
    MakeLevelUnit(&flatForward);
    MakeLevelUnit(&flatOffset);
    return DotOf(flatOffset, flatForward) > std::cos(range * 0.0174532924f);
}

// Many actions are pairs of an even and the odd number after it.
int sub_1404a5a80(int action) {
    if (action < 60) return 0;
    for (int i = 60; i < 72; i += 2) {
        if (action == i) return 1;
    }
    for (int i = 72; i < 80; i += 2) {
        if (action == i) return 1;
    }
    for (int i = 100; i < 232; i += 2) {
        if (action == i) return 1;
    }
    switch (action) {
    case 260: case 262: case 264:
    case 280: case 282: case 284:
    case 290: case 292: case 294:
    case 300:
    case 400: case 404:
        return 1;
    }
    return 0;
}

int sub_1404a5ba0(int action) {
    if (action < 60) return 0;
    for (int i = 61; i < 73; i += 2) {
        if (action == i) return 1;
    }
    for (int i = 73; i < 81; i += 2) {
        if (action == i) return 1;
    }
    for (int i = 101; i < 233; i += 2) {
        if (action == i) return 1;
    }
    switch (action) {
    case 261: case 263: case 265:
    case 281: case 283: case 285:
    case 291: case 293: case 295:
    case 301:
    case 401: case 405:
        return 1;
    }
    return 0;
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
