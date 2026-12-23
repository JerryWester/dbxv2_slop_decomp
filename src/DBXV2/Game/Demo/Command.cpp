#include "XG/Heap.h"

#include <algorithm>
#include <ctype.h>
#include <math.h>
#include <string.h>
#include <string>

#include "Game/Demo/Actor.h"

#include "Eva/EmMath.h"
#include "Eva/Skeleton.h"
#include "Game/Battle/MobCharacterFiles.h"
#include "Game/Battle/MobVfxParam.h"
#include "Game/Common/AvatarDataManager.h"
#include "Game/Common/Chara.h"
#include "Game/Common/CharaParamFiles.h"
#include "Game/Common/Fixed16.h"
#include "Game/Common/Message/TextDrawManager.h"
#include "Game/Common/SceneShaderParam.h"
#include "Game/Common/ScrFade.h"
#include "Game/Demo/Camera.h"
#include "Game/Demo/Caption.h"
#include "Game/Demo/CutTexture.h"
#include "Game/Demo/Effects.h"
#include "Game/Demo/FileName.h"
#include "Game/Demo/Movie.h"
#include "Game/Demo/MainSystem.h"
#include "Game/Demo/Player.h"
#include "Game/Demo/PostEffect.h"
#include "Game/Demo/SceneParam.h"
#include "Game/Demo/SoundPlayer.h"
#include "Game/Demo/Stage.h"
#include "Game/Lobby/LobbyCharaEntry.h"
#include "Game/Pe/Manager.h"
#include "Game/SystemResourceManager.h"
#include "Game/Vfx/Manager.h"
#include "render_pass_x64/Game/Common/Scene.h"

namespace std {
extern template string& string::assign(const char*);  // 0x1400bcc50
}  // namespace std

void sub_140032a20(char* output, const char* format, ...);
int sub_14028ffa0(int value);

namespace XG {

extern template class RENDERPASS_API Singleton<Game::Common::Scene>;

namespace Game {
namespace Battle {
void SetRotationXYZ(Eva::EmMatrix* matrix, float x, float y, float z);  // 0x1400a85b0
void SetRotationFromBasis(Eva::EmVector* rotation, const Eva::EmMatrix* basis);  // 0x1400d99d0
void GetEulerAngles(const Eva::EmQuat* q, float* x, float* y, float* z);          // 0x1400afb10
}
namespace Sound {
int CreateAndPlayCue(int bank, int cue, int tag, void* source, void* velocity, void* listener, void* forward,
                     float volume, int arg8, int arg9, int arg10);  // 0x1403638f0
void StopBankType(int bank_type, int release_ms);                   // 0x140364060
}
int CharCodeToId(const char* code);  // 0x140290000
namespace Demo {

// The file of the auras: types, each with a list of effects.
// GUESS: all names; offsets are from the start of the file.
struct AuraFile;
struct AuraEffect {
    int m_unknown00;
    int m_id04;
};
struct AuraType {
    const AuraEffect* GetEffects(const AuraFile* file) const {
        if (m_num08 <= 0 || m_offset0c == 0) return nullptr;
        return reinterpret_cast<const AuraEffect*>(reinterpret_cast<const char*>(file) + m_offset0c);
    }
    int m_unknown00[2];
    int m_num08;
    unsigned int m_offset0c;
};
struct AuraFile {
    enum { kHeaderSize = 0x20 };
    const AuraType* GetTypes() const {
        if (m_num08 <= 0 || m_offset0c < kHeaderSize) return nullptr;
        return reinterpret_cast<const AuraType*>(reinterpret_cast<const char*>(this) + m_offset0c);
    }
    int m_unknown00[2];
    int m_num08;
    unsigned int m_offset0c;
};
struct AuraRecord {
    int m_unknown00[2];
    short m_type08;
};
// The two members used of a character that is there already.
struct GivenMob {
    unsigned char m_unknown00[0xb0];
    unsigned char m_flagsb0;
    unsigned char m_unknownb1[0x4d8 - 0xb1];
    Common::IChara* m_chara4d8;
};
const AuraRecord* sub_14085c550(const AuraFile* file, int code, int costume);
int sub_1402900d0(int chara);

// The commands of a cutscene file. The arguments are offsets into the text
// block, 8 bytes each; a missing argument is 0.
// GUESS: names; the table with the addresses is at 0x140fd5bd0 and on.
typedef unsigned __int64 CommandArg;

void CommandMorph(const char* texts, const CommandArg* args, int count);  // 0x1403673a0
void CommandFade(const char* texts, const CommandArg* args, int count);  // 0x140367540
void CommandLight(const char* texts, const CommandArg* args, int count);  // 0x140367740
void CommandPlayMovie(const char* texts, const CommandArg* args, int count);  // 0x1403679a0
void CommandJump(const char* texts, const CommandArg* args, int count);  // 0x140367a30
void CommandPauseMovie(const char* texts, const CommandArg* args, int count);  // 0x140367a80
void CommandLoadMoviePlayer(const char* texts, const CommandArg* args, int count);  // 0x140367af0
void CommandPlayMoviePlayer(const char* texts, const CommandArg* args, int count);  // 0x140367b90
void CommandAnimation(const char* texts, const CommandArg* args, int count);  // 0x140367c30
void CommandPosition(const char* texts, const CommandArg* args, int count);  // 0x1403682d0
void CommandRotation(const char* texts, const CommandArg* args, int count);  // 0x140368550
void CommandVisible(const char* texts, const CommandArg* args, int count);  // 0x140368810
void CommandCluster(const char* texts, const CommandArg* args, int count);  // 0x1403688f0
void CommandBlink(const char* texts, const CommandArg* args, int count);  // 0x1403689b0
void CommandStartSubBuffer(const char* texts, const CommandArg* args, int count);  // 0x140368a70
void CommandStopSubBuffer(const char* texts, const CommandArg* args, int count);  // 0x140368b80
void CommandGaze(const char* texts, const CommandArg* args, int count);  // 0x140368be0
void CommandActorFade(const char* texts, const CommandArg* args, int count);  // 0x140368d40
void CommandParent(const char* texts, const CommandArg* args, int count);  // 0x140368e80
void CommandActor30(const char* texts, const CommandArg* args, int count);  // 0x140369070
void CommandStopAnimation(const char* texts, const CommandArg* args, int count);  // 0x140369120
void CommandEyeColor(const char* texts, const CommandArg* args, int count);  // 0x140369270
void CommandStopEyeColor(const char* texts, const CommandArg* args, int count);  // 0x140369510
void CommandChara51(const char* texts, const CommandArg* args, int count);  // 0x140369580
void CommandChara50(const char* texts, const CommandArg* args, int count);  // 0x140369650
void CommandChara48(const char* texts, const CommandArg* args, int count);  // 0x140369860
void CommandChara52(const char* texts, const CommandArg* args, int count);  // 0x140369a60
void CommandShake(const char* texts, const CommandArg* args, int count);  // 0x140369b60
void CommandLook(const char* texts, const CommandArg* args, int count);  // 0x140369e80
void CommandEyes(const char* texts, const CommandArg* args, int count);  // 0x14036a150
void CommandBaseHeight(const char* texts, const CommandArg* args, int count);  // 0x14036a630
void CommandSubBuffer(const char* texts, const CommandArg* args, int count);  // 0x14036a800
void CommandCameraName(const char* texts, const CommandArg* args, int count);  // 0x14036aa60
void CommandCameraC0(const char* texts, const CommandArg* args, int count);  // 0x14036aaf0
void CommandCameraE0(const char* texts, const CommandArg* args, int count);  // 0x14036aca0
void CommandCamera376f40(const char* texts, const CommandArg* args, int count);  // 0x14036b780
void CommandCamera377320(const char* texts, const CommandArg* args, int count);  // 0x14036b860
void CommandCamera377070(const char* texts, const CommandArg* args, int count);  // 0x14036ba80
void CommandCamera377380(const char* texts, const CommandArg* args, int count);  // 0x14036bb20
void CommandCamera377040(const char* texts, const CommandArg* args, int count);  // 0x14036bbc0
void CommandCameraAngle(const char* texts, const CommandArg* args, int count);  // 0x14036bc60
void CommandStage385160(const char* texts, const CommandArg* args, int count);  // 0x14036bcc0
void CommandSelectArea(const char* texts, const CommandArg* args, int count);  // 0x14036bd30
void CommandStage365150(const char* texts, const CommandArg* args, int count);  // 0x14036bd90
void CommandEnableShip(const char* texts, const CommandArg* args, int count);  // 0x14036be00
void CommandEnableObject(const char* texts, const CommandArg* args, int count);  // 0x14036be70
void CommandStage17d4c0(const char* texts, const CommandArg* args, int count);  // 0x14036bf50
void CommandEffect(const char* texts, const CommandArg* args, int count);  // 0x14036bfc0
void CommandScreenEffect(const char* texts, const CommandArg* args, int count);  // 0x14036c710
void CommandAura(const char* texts, const CommandArg* args, int count);  // 0x14036c940
void CommandDof(const char* texts, const CommandArg* args, int count);  // 0x14036cc50
void CommandVfxMask(const char* texts, const CommandArg* args, int count);  // 0x14036cdc0
void CommandSound(const char* texts, const CommandArg* args, int count);  // 0x14036ce00
void CommandStopSound(const char* texts, const CommandArg* args, int count);  // 0x14036cf20
void CommandMusic(const char* texts, const CommandArg* args, int count);  // 0x14036cfc0
void CommandStopMusic(const char* texts, const CommandArg* args, int count);  // 0x14036d0b0
void CommandShaderParam(const char* texts, const CommandArg* args, int count);  // 0x14036d380
void CommandDofFade(const char* texts, const CommandArg* args, int count);  // 0x14036d3c0
void CommandColor(const char* texts, const CommandArg* args, int count);  // 0x14036d550
void CommandShadow(const char* texts, const CommandArg* args, int count);  // 0x14036da00
void CommandLightShaft(const char* texts, const CommandArg* args, int count);  // 0x14036dbe0
void CommandShimmerDof(const char* texts, const CommandArg* args, int count);       // 0x14036e000
void CommandAddPicture(const char* texts, const CommandArg* args, int count);       // 0x14036e100
void CommandMovePicture(const char* texts, const CommandArg* args, int count);      // 0x14036e2b0
void CommandPictureUV(const char* texts, const CommandArg* args, int count);        // 0x14036e490
void CommandPictureColor(const char* texts, const CommandArg* args, int count);     // 0x14036e750
void CommandPictureScale(const char* texts, const CommandArg* args, int count);     // 0x14036ea40
void CommandCaptionOption(const char* texts, const CommandArg* args, int count);    // 0x14036ebf0
void CommandCaption(const char* texts, const CommandArg* args, int count);          // 0x14036eca0

namespace {

int s_subBuffer = 15;  // 0x141496d24

inline int GetInt(const char* texts, const CommandArg* args, int count, int index) {
    if (index >= count) return 0;
    const int* value = reinterpret_cast<const int*>(GetName00(reinterpret_cast<const FileRecord*>(&args[index]), texts));
    return value != nullptr ? *value : 0;
}

inline float GetFloat(const char* texts, const CommandArg* args, int count, int index) {
    if (index < count) {
        const char* value = GetName00(reinterpret_cast<const FileRecord*>(&args[index]), texts);
        if (value != nullptr) return *reinterpret_cast<const float*>(value);
    }
    return 0.0f;
}

// "DMY" stands for no text.
inline const char* GetText(const char* texts, const CommandArg* args, int count, int index) {
    if (index >= count) return nullptr;
    const char* text = GetName00(reinterpret_cast<const FileRecord*>(&args[index]), texts);
    if (text == nullptr) return nullptr;
    return strcmp(text, "DMY") == 0 ? nullptr : text;
}

inline SceneParam* GetSceneParam() {
    Player* player = Player::GetCurrent();
    return player != nullptr ? player->GetSceneParam() : nullptr;
}

inline CutTexture* GetCutTexture() {
    Player* player = Player::GetCurrent();
    return player != nullptr ? player->GetCutTexture() : nullptr;
}

inline Caption* GetCaption() {
    Player* player = Player::GetCurrent();
    return player != nullptr ? player->GetCaption() : nullptr;
}

inline Camera* GetCamera() {
    Player* player = Player::GetCurrent();
    return player != nullptr ? player->GetCamera() : nullptr;
}

inline Stage* GetStage() {
    Player* player = Player::GetCurrent();
    return player != nullptr ? player->GetStage() : nullptr;
}

inline Actor* GetActors() {
    Player* player = Player::GetCurrent();
    return player != nullptr ? player->GetActor() : nullptr;
}

inline Effects* GetEffects() {
    Player* player = Player::GetCurrent();
    return player != nullptr ? player->GetEffects() : nullptr;
}

inline PostEffect* GetPostEffect() {
    Player* player = Player::GetCurrent();
    return player != nullptr ? player->GetPostEffect() : nullptr;
}

inline SoundPlayer* GetSoundPlayer() {
    Player* player = Player::GetCurrent();
    return player != nullptr ? player->GetSound() : nullptr;
}

inline CutMovie* GetMovie() {
    Player* player = Player::GetCurrent();
    return player != nullptr ? player->GetMovie() : nullptr;
}

// GUESS: names of the records.
struct CharacterRecord {
    std::uint64_t m_name00;
    int m_unknown08;
    unsigned char m_unknown0c[0x34];
};

inline const CharacterRecord* GetCharacterRecord(const FileHeader* file, int index) {
    if (file == nullptr) return nullptr;
    const FileRecord* scene = static_cast<const FileRecord*>(file->GetSection30());
    if (scene == nullptr) return nullptr;
    const CharacterRecord* records =
        reinterpret_cast<const CharacterRecord*>(GetName78(scene, reinterpret_cast<const char*>(file)));
    if (records == nullptr) return nullptr;
    return index < reinterpret_cast<const int*>(scene)[0x1d] ? &records[index] : nullptr;
}

inline bool IsZero(float x, float y, float z) {
    Eva::EmVector value;
    value.x = x;
    value.y = y;
    value.z = z;
    value.w = 0.0f;
    const Eva::EmVector& zero = Eva::EmMathConst::vZero;
    return value.x == zero.x && value.y == zero.y && value.z == zero.z && value.w == zero.w;
}

// Slots 23 and 24 move the whole body.
inline bool IsBody(int slot) { return slot == 23 || slot == 24; }

inline bool IsFace(int slot) { return slot == 10 || slot == 11; }

// The bit of a cluster group.
inline int GetGroupMask(int group) {
    int mask;
    switch (group) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
    case 9:
        mask = 1 << group;
        break;
    default:
        mask = 0;
        break;
    }
    return mask;
}

// The same for a command that stops the group too. A number above 9 stands for all of them.
inline int GetGroupMaskOrAll(int& group) {
    int mask = 0;
    if (group >= 10) {
        group = -1;
    } else if (group >= 0) {
        mask = 1 << group;
    }
    return mask;
}

// GUESS: names, from the order of the arguments.
struct ClusterPlay {
    ClusterPlay() {}
    int id;
    float start;
    float loop_start;
    float loop_end;
    int loop;
};

inline void SetRotationY(Eva::EmMatrix* matrix, float angle) {
    const float c = cosf(angle);
    const float s = sinf(angle);
    const Eva::EmMatrix& identity = Eva::EmMathConst::mIdentity;
    matrix->Row(0) = identity.Row(0);
    matrix->Row(1) = identity.Row(1);
    matrix->Row(2) = identity.Row(2);
    matrix->Row(3) = identity.Row(3);
    matrix->m[0][0] = c;
    matrix->m[0][2] = -s;
    matrix->m[2][0] = s;
    matrix->m[2][2] = c;
}

inline void SetRotation(ActorChara* actor, const Eva::EmMatrix& matrix) {
    Eva::EmQuat turn;
    Battle::SetRotationFromBasis(reinterpret_cast<Eva::EmVector*>(&turn), &matrix);
    Eva::EmVector angles;
    Battle::GetEulerAngles(&turn, &angles.x, &angles.y, &angles.z);
    actor->m_rotation_x40 = angles.x;
    actor->m_rotation_y44 = angles.y;
    actor->m_rotation_z48 = angles.z;
}

inline CutsceneFile* GetFile() {
    Player* player = Player::GetCurrent();
    return player != nullptr ? player->GetFile() : nullptr;
}

inline unsigned int Clamp255(unsigned int value) { return value < 255 ? value : 255; }

inline unsigned int PackColor(unsigned int red, unsigned int green, unsigned int blue, unsigned int alpha) {
    const unsigned int r = Clamp255(red);
    const unsigned int g = Clamp255(green);
    const unsigned int b = Clamp255(blue);
    const unsigned int a = Clamp255(alpha);
    return (((a << 8) | (r & 0xff)) << 16) | (((g << 8) | b) & 0xffffff);
}

inline Eva::EmVector MakePosition(float x, float y) {
    Eva::EmVector position;
    position.x = x;
    position.y = y;
    position.z = 0.0f;
    position.w = 0.0f;
    return position;
}

inline Eva::EmVector MakePoint(float x, float y, float z) {
    Eva::EmVector point;
    point.x = x;
    point.y = y;
    point.z = z;
    point.w = 1.0f;
    return point;
}

// All four elements set to one element of the value.
template <int I>
inline __m128 Splat(__m128 value) {
    return _mm_set1_ps(_mm_cvtss_f32(_mm_shuffle_ps(value, value, _MM_SHUFFLE(I, I, I, I))));
}

inline Eva::EmVector TransformPoint(const Eva::EmVector& point, const Eva::EmMatrix& matrix) {
    const __m128 z = _mm_mul_ps(Splat<2>(point.v), matrix.r[2]);
    const __m128 y = _mm_mul_ps(Splat<1>(point.v), matrix.r[1]);
    const __m128 x = _mm_mul_ps(Splat<0>(point.v), matrix.r[0]);
    Eva::EmVector result;
    result.v = _mm_add_ps(matrix.r[3], _mm_add_ps(_mm_add_ps(x, y), z));
    return result;
}

inline Eva::EmVector TransformDirection(const Eva::EmVector& direction, const Eva::EmMatrix& matrix) {
    const __m128 z = _mm_mul_ps(_mm_set1_ps(direction.z), matrix.r[2]);
    const __m128 y = _mm_mul_ps(_mm_set1_ps(direction.y), matrix.r[1]);
    const __m128 x = _mm_mul_ps(_mm_set1_ps(direction.x), matrix.r[0]);
    Eva::EmVector result;
    result.v = _mm_add_ps(_mm_add_ps(x, y), z);
    return result;
}

inline Eva::EmMatrix MultiplyMatrix(Eva::EmMatrix a, const Eva::EmMatrix& b) {
    Eva::EmMatrix result;
    for (int i = 0; i < 4; ++i) {
        const __m128 row = a.r[i];
        const __m128 w = _mm_mul_ps(Splat<3>(row), b.r[3]);
        const __m128 z = _mm_mul_ps(Splat<2>(row), b.r[2]);
        const __m128 y = _mm_mul_ps(Splat<1>(row), b.r[1]);
        const __m128 x = _mm_mul_ps(Splat<0>(row), b.r[0]);
        result.r[i] = _mm_add_ps(_mm_add_ps(x, y), _mm_add_ps(z, w));
    }
    return result;
}

inline unsigned int CheckVoice(unsigned int voice) { return voice > 14 ? 0 : voice; }

inline void SetSubBufferDrawType(Common::CharaSubBufferDrawParam& param) {
    Common::Scene::GetInstancePtr()->SetCharaSubBufferDrawType(
        param, static_cast<Common::Scene::CharaSubBufferDrawType>(3));
}

}  // namespace

void CutsceneFile::SkipEmptyScenes() {
    if (m_scene20 < 0 || m_scene20 >= m_header->m_count0c) return;
    const CutsceneScene* scenes = static_cast<const CutsceneScene*>(m_header->GetSection28());
    if (scenes == nullptr) return;
    int scene = m_scene20;
    if (scenes[scene].m_unknown04 >= 0) return;
    do {
        const int jump = m_jump3c;
        if (jump < 0) {
            Finish(static_cast<float>(m_header->m_unknown08));
            return;
        }
        if (jump > 0) {
            m_jump3c = 0;
            scene = jump - 1;
        } else {
            ++scene;
        }
        m_scene20 = scene;
        m_unknown24 = 0;
        m_next30 = scene + 1 < m_header->m_count0c ? &scenes[scene + 1] : nullptr;
        if (scene >= m_header->m_count0c) {
            Finish(static_cast<float>(m_header->m_unknown08));
            return;
        }
        m_time14 = static_cast<float>(scenes[scene].m_frame00);
    } while (scenes[scene].m_unknown04 < 0);
    sub_140366fb0();
}

void CutsceneFile::StartNextScene() {
    if (static_cast<unsigned int>(m_scene20) >= static_cast<unsigned int>(m_header->m_count0c)) return;
    const CutsceneScene* scenes = static_cast<const CutsceneScene*>(m_header->GetSection28());
    if (scenes == nullptr) return;
    int scene = m_scene20;
    if (scenes[scene].m_unknown04 < 0) {
        const int jump = m_jump3c;
        if (jump < 0) {
            Finish(static_cast<float>(m_header->m_unknown08));
            return;
        }
        if (jump > 0) {
            m_jump3c = 0;
            m_scene20 = jump - 1;
        } else {
            ++m_scene20;
        }
        scene = m_scene20;
        m_unknown24 = 0;
        m_unknown28 = 0;
        m_time14 = static_cast<float>(scenes[scene].m_frame00);
    }
    m_next30 = scene + 1 < m_header->m_count0c ? &scenes[scene + 1] : nullptr;
    sub_140366fb0();
}

void CommandMorph(const char* texts, const CommandArg* args, int count) {
    const int index = GetInt(texts, args, count, 0);
    const int from = GetInt(texts, args, count, 1);
    const int to = GetInt(texts, args, count, 2);
    const float start = GetFloat(texts, args, count, 3);
    const float end = GetFloat(texts, args, count, 4);
    const int frames = GetInt(texts, args, count, 5);
    Actor* actors = GetActors();
    if (actors == nullptr) return;
    Actor::Morph morph;
    morph.m_from00 = from;
    morph.m_to04 = to;
    morph.m_start08 = start;
    morph.m_end0c = end;
    morph.m_frames10 = static_cast<float>(frames);
    morph.m_time14 = 0.0f;
    actors->StartMorph(index, morph);
    actors->UpdateMorph(index, 0.0f);
}

// Of the whole screen.
void CommandFade(const char* texts, const CommandArg* args, int count) {
    const int mode = GetInt(texts, args, count, 0);
    const int red = GetInt(texts, args, count, 1);
    const int green = GetInt(texts, args, count, 2);
    const int blue = GetInt(texts, args, count, 3);
    const int alpha = GetInt(texts, args, count, 4);
    const int keep_color = GetInt(texts, args, count, 5);
    const int frames = GetInt(texts, args, count, 6);
    Player* player = Player::GetCurrent();
    if (player != nullptr && player->sub_1402b3150()) return;
    Common::ScrFade* fade = Common::ScrFade::GetInstancePtr();
    if (keep_color == 0) {
        Common::ScrFade::Color color;
        color.rgba = PackColor(red, green, blue, alpha);
        fade->SetColor(color);
    }
    fade->SetDuration(static_cast<float>(frames));
    fade->SetEnable(1);
    switch (mode) {
    case 0:
        fade->StartFadeIn();
        Common::Message::GetSharedTextDrawManager()->UpdateSettings(1, 1);
        break;
    case 1:
        fade->StartFadeOut();
        break;
    case 2:
        fade->Stop();
        break;
    }
}

void CommandLight(const char* texts, const CommandArg* args, int count) {
    const int index = GetInt(texts, args, count, 0);
    const float x = GetFloat(texts, args, count, 1);
    const float y = GetFloat(texts, args, count, 2);
    const float z = GetFloat(texts, args, count, 3);
    const float end_x = GetFloat(texts, args, count, 4);
    const float end_y = GetFloat(texts, args, count, 5);
    const float end_z = GetFloat(texts, args, count, 6);
    const int frames = GetInt(texts, args, count, 7);
    const Eva::EmVector from = MakePoint(x, y, z);
    const Eva::EmVector to = MakePoint(end_x, end_y, end_z);
    LightMove move;
    move.m_light00 = index;
    move.m_from10 = from;
    move.m_to20 = to;
    move.m_frames30 = static_cast<float>(frames);
    if (IsZero(x, y, z) || IsZero(end_x, end_y, end_z)) return;
    Player* player = Player::GetCurrent();
    if (player != nullptr) player->MoveLight(index, move);
}

void CommandPlayMovie(const char* texts, const CommandArg* args, int count) {
    const int mode = GetInt(texts, args, count, 0);
    if (CutMovie* movie = GetMovie()) movie->Play(mode);
}

void CommandJump(const char* texts, const CommandArg* args, int count) {
    const int scene = GetInt(texts, args, count, 0);
    if (CutsceneFile* file = GetFile()) file->m_jump3c = scene;
}

void CommandPauseMovie(const char* texts, const CommandArg* args, int count) {
    const int play = GetInt(texts, args, count, 0);
    if (CutMovie* movie = GetMovie()) movie->Pause(play == 0);
}

void CommandLoadMoviePlayer(const char* texts, const CommandArg* args, int count) {
    const int player = GetInt(texts, args, count, 0);
    const int file = GetInt(texts, args, count, 1);
    if (CutMovie* movie = GetMovie()) movie->LoadPlayer(player, file);
}

void CommandPlayMoviePlayer(const char* texts, const CommandArg* args, int count) {
    const int player = GetInt(texts, args, count, 0);
    const int mode = GetInt(texts, args, count, 1);
    if (CutMovie* movie = GetMovie()) movie->PlayPlayer(player, mode);
}

// Starts an animation of a character by name.
void CommandAnimation(const char* texts, const CommandArg* args, int count) {
    const int index = GetInt(texts, args, count, 0);
    const int part = GetInt(texts, args, count, 1);
    const char* name = GetText(texts, args, count, 2);
    const int start = GetInt(texts, args, count, 3);
    const float speed = GetFloat(texts, args, count, 4);
    const int loop = GetInt(texts, args, count, 5);
    const int keep_place = GetInt(texts, args, count, 6);
    const float blend = GetFloat(texts, args, count, 7);
    const float blend_rate = GetFloat(texts, args, count, 8);
    const int unknown9 = GetInt(texts, args, count, 9);
    const FileHeader* file = reinterpret_cast<const FileHeader*>(texts);
    Actor* actors = GetActors();
    ActorChara* actor;
    Common::IChara* chara;
    int created;
    if (actors != nullptr) {
        actor = actors->GetActor(index);
        chara = actors->sub_140370680(index);
        created = actors->IsCreated(index);
    } else {
        actor = nullptr;
        chara = nullptr;
        created = 0;
    }
    // Only the created character of the player has the second animation.
    int is_player = created;
    if (created) {
        if (index == 0) {
            const CharacterRecord* record = GetCharacterRecord(file, index);
            if (record != nullptr) {
                const char* code = GetName00(reinterpret_cast<const FileRecord*>(record), texts);
                if (code == nullptr || CharCodeToId(code) != 100) is_player = 0;
            }
        } else if (actor->m_second38 == 0 && actor->m_third3c == 0 && index >= 2) {
            is_player = 0;
        }
    }
    if (chara == nullptr || name == nullptr) return;
    if (keep_place != 0 && actor != nullptr) {
        Eva::EmVector position;
        chara->vf66(position, 0);
        position.y -= actor->m_height520;
        actor->m_position50 = position;
        Eva::EmMatrix matrix;
        chara->vf72(matrix, 0);
        SetRotation(actor, matrix);
    }
    std::string animation(name);
    int slot = 23;
    switch (part) {
    case 0:
        slot = 23;
        break;
    case 1:
        slot = 24;
        break;
    case 2:
        slot = 10;
        break;
    case 3:
        slot = 11;
        break;
    case 4:
        slot = 9;
        break;
    case 5:
        slot = 5;
        break;
    }
    if (IsBody(slot) && actor != nullptr) actor->AddCodeSuffix(slot, animation);
    const int id = FindAnimation(animation.c_str(), chara, slot, created);
    if (slot == 10) actors->StopBlink(index);
    if (actor != nullptr) actor->m_unknown528 = unknown9 == 1;
    {
        Common::CharaAnimation::PlayParameter play;
        play.id = id;
        const Common::Fixed16 frame(static_cast<short>(start) << 16);
        play.start = static_cast<float>(frame.m_raw >> 16);
        play.speed = speed;
        play.blend = blend;
        play.blend_rate = blend_rate;
        if (loop == 1 || slot == 9) play.loop_start = play.start;
        if (!(blend > 0.0f)) play.blend = 0.00001f;
        chara->vf20(slot, play, 0);
        if (IsBody(slot)) {
            chara->vf01(0.0f, 0);
            chara->vf20(slot, play, 0);
        }
    }
    if (is_player) {
        if (IsBody(slot)) {
            Common::CharaAnimation::PlayParameter hold;
            hold.id = 0;
            hold.start = 0.0f;
            hold.speed = 1.0f;
            hold.blend = 1.0f;
            hold.blend_rate = 1.0f;
            hold.loop_start = 0.0f;
            chara->vf20(9, hold, 0);
        }
        if (actor != nullptr) {
            if (!IsBody(slot)) {
                if (slot == 5) actor->m_unknown524 = 0;
            } else {
                actor->m_unknown524 = 1;
            }
        }
    }
    if (IsBody(slot)) {
        chara->vf01(0.0f, 0);
        chara->vf51(0, 0.0f);
        chara->vf04(0.0f, 0);
    }
    if (IsFace(slot)) {
        chara->vf02(0.0f);
        chara->vf03(0.0f);
    }
    if (slot == 5 && keep_place != 0) {
        chara->vf02(0.0f);
        chara->vf03(0.0f);
    }
    if (speed == 0.0f) chara->vf22(slot);
}

void CommandPosition(const char* texts, const CommandArg* args, int count) {
    const int index = GetInt(texts, args, count, 0);
    const float x = GetFloat(texts, args, count, 1);
    const float y = GetFloat(texts, args, count, 2);
    const float z = GetFloat(texts, args, count, 3);
    const int mode = GetInt(texts, args, count, 4);
    const float end_x = GetFloat(texts, args, count, 5);
    const float end_y = GetFloat(texts, args, count, 6);
    const float end_z = GetFloat(texts, args, count, 7);
    const int frames = GetInt(texts, args, count, 8);
    Actor* actors = GetActors();
    ActorChara* actor;
    Common::IChara* chara;
    if (actors != nullptr) {
        actor = actors->GetActor(index);
        chara = actors->sub_140370680(index);
    } else {
        actor = nullptr;
        chara = nullptr;
    }
    const Eva::EmVector place = MakePoint(x, y, z);
    const Eva::EmVector end = MakePoint(end_x, end_y, end_z);
    if (actor != nullptr) {
        switch (mode) {
        case 0:
            actor->m_position50 = place;
            break;
        case 1:
            actor->m_position50.v = _mm_add_ps(actor->m_position50.v, place.v);
            break;
        case 2:
            actor->MoveTo(place, end, frames);
            break;
        }
    }
    if (chara != nullptr) chara->vf59(actor->m_position50);
}

void CommandRotation(const char* texts, const CommandArg* args, int count) {
    const int index = GetInt(texts, args, count, 0);
    const float angle = GetFloat(texts, args, count, 1);
    const int mode = GetInt(texts, args, count, 2);
    const float end = GetFloat(texts, args, count, 3);
    const int frames = GetInt(texts, args, count, 4);
    Actor* actors = GetActors();
    ActorChara* actor;
    Common::IChara* chara;
    if (actors != nullptr) {
        actor = actors->GetActor(index);
        chara = actors->sub_140370680(index);
    } else {
        actor = nullptr;
        chara = nullptr;
    }
    const float radians = angle * 0.0174532924f;
    if (chara == nullptr) return;
    Eva::EmMatrix matrix;
    Eva::EmQuat turn;
    Eva::EmVector angles;
    float y;
    switch (mode) {
    case 0:
        chara->vf62(matrix);
        SetRotationY(&matrix, radians);
        Battle::SetRotationFromBasis(reinterpret_cast<Eva::EmVector*>(&turn), &matrix);
        Battle::GetEulerAngles(&turn, &angles.x, &angles.y, &angles.z);
        y = angles.y;
        actor->m_rotation_x40 = angles.x;
        actor->m_rotation_z48 = angles.z;
        actor->m_rotation_y44 = y;
        break;
    case 1:
        chara->vf62(matrix);
        Battle::SetRotationFromBasis(reinterpret_cast<Eva::EmVector*>(&turn), &matrix);
        Battle::GetEulerAngles(&turn, &angles.x, &angles.y, &angles.z);
        y = angles.y;
        y += radians;
        actor->m_rotation_x40 = angles.x;
        actor->m_rotation_y44 = y;
        actor->m_rotation_z48 = angles.z;
        break;
    case 2:
        actor->TurnTo(angle, end, frames);
        break;
    }
    Battle::SetRotationXYZ(&matrix, actor->m_rotation_x40, actor->m_rotation_y44, actor->m_rotation_z48);
    chara->vf60(matrix);
}

void CommandVisible(const char* texts, const CommandArg* args, int count) {
    const int index = GetInt(texts, args, count, 0);
    const int visible = GetInt(texts, args, count, 1);
    Actor* actors = GetActors();
    if (actors == nullptr) return;
    actors->SetDraws(index, visible != 0);
    Common::IChara* chara = actors->sub_140370680(index);
    if (chara == nullptr) return;
    if (visible) {
        chara->vf55(0);
    } else {
        chara->vf54(25, 0);
    }
}

void CommandCluster(const char* texts, const CommandArg* args, int count) {
    const int index = GetInt(texts, args, count, 0);
    const int cluster = GetInt(texts, args, count, 1);
    Actor* actors = GetActors();
    if (actors == nullptr) return;
    if (Common::IChara* chara = actors->sub_140370680(index)) chara->vf26(cluster);
    actors->UpdateMorph(index, 0.0f);
}

void CommandBlink(const char* texts, const CommandArg* args, int count) {
    const int index = GetInt(texts, args, count, 0);
    const int num = GetInt(texts, args, count, 1);
    const float speed = GetFloat(texts, args, count, 2);
    Actor* actors = GetActors();
    if (actors == nullptr) return;
    actors->StartBlink(index, num, speed);
}

void CommandStartSubBuffer(const char* texts, const CommandArg* args, int count) {
    const int index = GetInt(texts, args, count, 0);
    const int mode = GetInt(texts, args, count, 1);
    const float blend = GetFloat(texts, args, count, 2);
    const float step = GetFloat(texts, args, count, 3);
    Actor* actors = GetActors();
    if (actors == nullptr) return;
    actors->StartSubBuffer(index, mode, blend, step);
}

void CommandStopSubBuffer(const char* texts, const CommandArg* args, int count) {
    const int index = GetInt(texts, args, count, 0);
    Actor* actors = GetActors();
    if (actors == nullptr) return;
    actors->StopSubBuffer(index);
}

void CommandGaze(const char* texts, const CommandArg* args, int count) {
    const int index = GetInt(texts, args, count, 0);
    const int a = GetInt(texts, args, count, 1);
    const int from = GetInt(texts, args, count, 2);
    const int to = GetInt(texts, args, count, 3);
    const int frames = GetInt(texts, args, count, 4);
    const int fade = GetInt(texts, args, count, 5);
    Actor* actors = GetActors();
    if (actors == nullptr) return;
    ActorChara* actor = actors->GetActor(index);
    if (actor == nullptr) return;
    actor->StartGaze(a, from, to, frames, fade);
}

void CommandActorFade(const char* texts, const CommandArg* args, int count) {
    const int index = GetInt(texts, args, count, 0);
    const int part = GetInt(texts, args, count, 1);
    const float from = GetFloat(texts, args, count, 2);
    const float to = GetFloat(texts, args, count, 3);
    const int frames = GetInt(texts, args, count, 4);
    Actor* actors = GetActors();
    if (actors == nullptr) return;
    ActorChara* actor = actors->GetActor(index);
    if (actor == nullptr) return;
    int num = 0;
    switch (part) {
    case 0:
        num = 1;
        break;
    case 1:
        num = 0;
        break;
    }
    actor->StartFade(num, from, to, frames);
}

void CommandParent(const char* texts, const CommandArg* args, int count) {
    const int index = GetInt(texts, args, count, 0);
    const int node = GetInt(texts, args, count, 1);
    const int parent = GetInt(texts, args, count, 2);
    const int parent_node = GetInt(texts, args, count, 3);
    const float x = GetFloat(texts, args, count, 4);
    const float y = GetFloat(texts, args, count, 5);
    const float z = GetFloat(texts, args, count, 6);
    const int frames = GetInt(texts, args, count, 7);
    Actor* actors = GetActors();
    if (actors == nullptr) return;
    actors->SetParent(index, node, parent, parent_node, MakePoint(x, y, z), frames);
}

void CommandActor30(const char* texts, const CommandArg* args, int count) {
    const int index = GetInt(texts, args, count, 0);
    const int value = GetInt(texts, args, count, 1);
    Actor* actors = GetActors();
    if (actors == nullptr) return;
    actors->SetUnknown30(index, value != 0);
}

void CommandStopAnimation(const char* texts, const CommandArg* args, int count) {
    const int index = GetInt(texts, args, count, 0);
    const int part = GetInt(texts, args, count, 1);
    Actor* actors = GetActors();
    if (actors == nullptr) return;
    Common::IChara* chara = actors->sub_140370680(index);
    if (chara == nullptr) return;
    int slot = 23;
    switch (part) {
    case 0:
        slot = 23;
        break;
    case 1:
        slot = 24;
        break;
    case 2:
        slot = 10;
        break;
    case 3:
        slot = 11;
        break;
    case 4:
        slot = 9;
        break;
    case 5:
        slot = 5;
        break;
    }
    chara->vf22(slot);
    chara->vf01(0.0f, 0);
    chara->vf51(0, 0.0f);
    chara->vf04(0.0f, 0);
}

void CommandEyeColor(const char* texts, const CommandArg* args, int count) {
    const int index = GetInt(texts, args, count, 0);
    const int red = GetInt(texts, args, count, 1);
    const int green = GetInt(texts, args, count, 2);
    const int blue = GetInt(texts, args, count, 3);
    const int alpha = GetInt(texts, args, count, 4);
    const int end_red = GetInt(texts, args, count, 5);
    const int end_green = GetInt(texts, args, count, 6);
    const int end_blue = GetInt(texts, args, count, 7);
    const int end_alpha = GetInt(texts, args, count, 8);
    const int frames = GetInt(texts, args, count, 9);
    Actor* actors = GetActors();
    if (actors == nullptr) return;
    ActorChara* actor = actors->GetActor(index);
    if (actor == nullptr) return;
    actor->StartEyeColor(Eva::EmColor32(PackColor(red, green, blue, alpha)),
                         Eva::EmColor32(PackColor(end_red, end_green, end_blue, end_alpha)), frames);
}

void CommandStopEyeColor(const char* texts, const CommandArg* args, int count) {
    const int index = GetInt(texts, args, count, 0);
    Actor* actors = GetActors();
    if (actors == nullptr) return;
    ActorChara* actor = actors->GetActor(index);
    if (actor == nullptr) return;
    actor->StopEyeColor();
}

void CommandChara51(const char* texts, const CommandArg* args, int count) {
    const int index = GetInt(texts, args, count, 0);
    int group = GetInt(texts, args, count, 1);
    Actor* actors = GetActors();
    Common::IChara* chara = actors != nullptr ? actors->sub_140370680(index) : nullptr;
    const int mask = GetGroupMask(group);
    if (chara != nullptr) chara->vf51(mask, 0.0f);
}

// A direction in the space of the character.
void CommandChara50(const char* texts, const CommandArg* args, int count) {
    const int index = GetInt(texts, args, count, 0);
    int group = GetInt(texts, args, count, 1);
    const float x = GetFloat(texts, args, count, 2);
    const float y = GetFloat(texts, args, count, 3);
    const float z = GetFloat(texts, args, count, 4);
    const float value = GetFloat(texts, args, count, 5);
    Actor* actors = GetActors();
    Common::IChara* chara = actors != nullptr ? actors->sub_140370680(index) : nullptr;
    const int mask = GetGroupMask(group);
    if (chara == nullptr) return;
    Eva::EmVector direction(x, y, z, 1.0f);
    Eva::EmMatrix matrix;
    chara->vf62(matrix);
    direction = TransformDirection(direction, matrix);
    chara->vf50(&direction, value, mask);
}

void CommandChara48(const char* texts, const CommandArg* args, int count) {
    const int index = GetInt(texts, args, count, 0);
    int group = GetInt(texts, args, count, 1);
    const int id = GetInt(texts, args, count, 2);
    const int start = GetInt(texts, args, count, 3);
    const int loop_start = GetInt(texts, args, count, 4);
    const int loop_end = GetInt(texts, args, count, 5);
    const int mode = GetInt(texts, args, count, 6);
    Actor* actors = GetActors();
    Common::IChara* chara = actors != nullptr ? actors->sub_140370680(index) : nullptr;
    const int mask = GetGroupMaskOrAll(group);
    if (chara == nullptr) return;
    if (mode == 2) {
        chara->vf49(group);
    } else {
        ClusterPlay play;
        play.id = static_cast<short>(id);
        play.start = static_cast<float>(static_cast<short>(start));
        play.loop_start = static_cast<float>(static_cast<short>(loop_start));
        play.loop_end = static_cast<float>(static_cast<short>(loop_end));
        play.loop = mode == 1;
        chara->vf48(&play, mask);
    }
}

void CommandChara52(const char* texts, const CommandArg* args, int count) {
    const int index = GetInt(texts, args, count, 0);
    int group = GetInt(texts, args, count, 1);
    const int value = GetInt(texts, args, count, 2);
    Actor* actors = GetActors();
    Common::IChara* chara = actors != nullptr ? actors->sub_140370680(index) : nullptr;
    const int mask = GetGroupMask(group);
    if (chara != nullptr) chara->vf52(value == 0, mask);
}

void CommandShake(const char* texts, const CommandArg* args, int count) {
    const int index = GetInt(texts, args, count, 0);
    const int part = GetInt(texts, args, count, 1);
    const float x = GetFloat(texts, args, count, 2);
    const float y = GetFloat(texts, args, count, 3);
    const float z = GetFloat(texts, args, count, 4);
    const float random_x = GetFloat(texts, args, count, 5);
    const float random_y = GetFloat(texts, args, count, 6);
    const float random_z = GetFloat(texts, args, count, 7);
    const float value = GetFloat(texts, args, count, 8);
    const float random = GetFloat(texts, args, count, 9);
    const float interval = GetFloat(texts, args, count, 10);
    const float random_interval = GetFloat(texts, args, count, 11);
    Actor* actors = GetActors();
    if (actors == nullptr) return;
    ActorChara* actor = actors->GetActor(index);
    if (actor == nullptr) return;
    ActorChara::Unknown200 shake;
    shake.m_base10 = Eva::EmVector(x, y, z, 0.0f);
    shake.m_random20 = Eva::EmVector(random_x, random_y, random_z, 0.0f);
    shake.m_value30 = value;
    shake.m_random34 = random;
    shake.m_interval38 = interval;
    shake.m_random3c = random_interval;
    shake.m_time40 = 0.0f;
    shake.m_active00 = 1;
    actor->SetShake(part, shake);
}

void CommandLook(const char* texts, const CommandArg* args, int count) {
    const int index = GetInt(texts, args, count, 0);
    const int mode = GetInt(texts, args, count, 1);
    const int target = GetInt(texts, args, count, 2);
    const int node = GetInt(texts, args, count, 3);
    const float x = GetFloat(texts, args, count, 4);
    const float y = GetFloat(texts, args, count, 5);
    const float z = GetFloat(texts, args, count, 6);
    const float speed = GetFloat(texts, args, count, 7);
    const int flag0 = GetInt(texts, args, count, 8);
    const int flag1 = GetInt(texts, args, count, 9);
    const int flag2 = GetInt(texts, args, count, 10);
    Actor* actors = GetActors();
    if (actors == nullptr) return;
    ActorChara* actor = actors->GetActor(index);
    Common::IChara* chara = actors->sub_140370680(target);
    if (actor == nullptr || chara == nullptr) return;
    Eva::EmVector place = Eva::EmMathConst::vW;
    const int parent = node - 1;
    unsigned int flags = 0;
    if (flag0 == 1) flags |= 1;
    if (flag1 == 1) flags |= 2;
    if (flag2 == 1) flags |= 4;
    if (mode == 2) {
        flags |= 0x10000;
        place = Eva::EmVector(x, y, z, 1.0f);
    }
    actor->SetLook(mode, chara, parent, place, speed, flags);
}

void CommandEyes(const char* texts, const CommandArg* args, int count) {
    ActorChara::Unknown190Base eyes;
    const int index = GetInt(texts, args, count, 0);
    eyes.m_motions00[0].m_id00 = GetInt(texts, args, count, 1);
    eyes.m_motions00[0].m_frames04 = GetInt(texts, args, count, 2);
    eyes.m_motions00[0].m_blend08 = GetFloat(texts, args, count, 3);
    eyes.m_motions00[1].m_id00 = GetInt(texts, args, count, 4);
    eyes.m_motions00[1].m_frames04 = GetInt(texts, args, count, 5);
    eyes.m_motions00[1].m_blend08 = GetFloat(texts, args, count, 6);
    eyes.m_motions00[2].m_id00 = GetInt(texts, args, count, 7);
    eyes.m_motions00[2].m_frames04 = GetInt(texts, args, count, 8);
    eyes.m_motions00[2].m_blend08 = GetFloat(texts, args, count, 9);
    const char* order = GetText(texts, args, count, 10);
    const int delay = GetInt(texts, args, count, 11);
    eyes.m_id50 = GetInt(texts, args, count, 12);
    eyes.m_blend54 = GetFloat(texts, args, count, 13);
    const int frames = GetInt(texts, args, count, 14);
    eyes.m_delay4c = static_cast<float>(delay);
    eyes.m_frames58 = static_cast<float>(frames);
    if (order != nullptr) {
        eyes.m_name28 = order;
        std::transform(eyes.m_name28.begin(), eyes.m_name28.end(), eyes.m_name28.begin(), toupper);
        for (size_t i = eyes.m_name28.find_first_not_of("ABC"); i != std::string::npos;
             i = eyes.m_name28.find_first_not_of("ABC")) {
            eyes.m_name28.erase(i, 1);
        }
    }
    Actor* actors = GetActors();
    if (actors == nullptr) return;
    ActorChara* actor = actors->GetActor(index);
    if (actor == nullptr) return;
    actors->StopBlink(index);
    actor->SetEyes(eyes);
}

void CommandBaseHeight(const char* texts, const CommandArg* args, int count) {
    const int index = GetInt(texts, args, count, 0);
    const float scale = GetFloat(texts, args, count, 1);
    Actor* actors = GetActors();
    if (actors == nullptr) return;
    Common::IChara* chara = actors->sub_140370680(index);
    if (chara == nullptr) return;
    Eva::Skeleton* skeleton = chara->vf166();
    Eva::EmColor value = Eva::EmMathConst::cOne;
    const std::string node("B_C_Base", 8);
    if (skeleton != nullptr) {
        const int nodeIndex = skeleton->FindNodeIndex(node.c_str());
        chara->vf70(reinterpret_cast<Eva::EmVector&>(value), nodeIndex);
    }
    value.v = _mm_mul_ps(value.v, _mm_set1_ps(scale));
    chara->vf151(node.c_str(), reinterpret_cast<const Eva::EmVector&>(value));
}

void CommandSubBuffer(const char* texts, const CommandArg* args, int count) {
    const int index = GetInt(texts, args, count, 0);
    const int mode = GetInt(texts, args, count, 1);
    Actor* actors = GetActors();
    if (actors == nullptr) return;
    Common::IChara* chara = actors->sub_140370680(index);
    if (chara == nullptr) return;
    const int id = s_subBuffer;
    int type = 0;
    switch (mode) {
    case 1: {
        Common::CharaSubBufferDrawParam param;
        SetSubBufferDrawType(param);
        param.unk10.Set(0.4f, 1.0f, 0.66f, 0.53571f);
        param.unk20.x = 0.45f;
        param.unk20.y = 2.5f;
        param.unk20.z = 2.7f;
        param.unk30.r = 0.0f;
        param.unk30.g = 1.0f;
        param.unk30.b = 2.0f;
        param.unk40.Set(0.0f, 0.0f, 1.0f, 0.0f);
        Common::Scene::GetInstancePtr()->SetCharaSubBufferDraw(s_subBuffer, param);
        type = 2;
        break;
    }
    case 2: {
        Common::CharaSubBufferDrawParam param;
        SetSubBufferDrawType(param);
        param.unk10.Set(0.87946f, 0.53125f, 1.0f, 0.55804f);
        param.unk20.x = 0.558f;
        param.unk20.y = 4.107f;
        param.unk20.z = 3.215f;
        param.unk30.r = 0.0f;
        param.unk30.g = 1.0f;
        param.unk30.b = 2.0f;
        param.unk40.Set(0.0f, 0.0f, 1.0f, 0.0f);
        Common::Scene::GetInstancePtr()->SetCharaSubBufferDraw(s_subBuffer, param);
        type = 2;
        break;
    }
    }
    chara->vf133(type, &id);
}

void CommandCameraName(const char* texts, const CommandArg* args, int count) {
    const char* name = GetText(texts, args, count, 0);
    if (Camera* camera = GetCamera()) camera->sub_1403770d0(name);
}

void CommandCameraC0(const char* texts, const CommandArg* args, int count) {
    const float x = GetFloat(texts, args, count, 0);
    const float y = GetFloat(texts, args, count, 1);
    const float z = GetFloat(texts, args, count, 2);
    const int mode = GetInt(texts, args, count, 3);
    const int actor = GetInt(texts, args, count, 4);
    const int node = GetInt(texts, args, count, 5);
    const Eva::EmVector place = MakePoint(x, y, z);
    Camera* camera = GetCamera();
    if (camera == nullptr) return;
    switch (mode) {
    case 0:
        camera->sub_1403773b0(place);
        break;
    case 1: {
        Camera::Anchor anchor;
        anchor.m_actor = actor;
        anchor.m_node = node;
        anchor.m_offset = place;
        camera->m_anchorc0 = anchor;
        break;
    }
    }
}

void CommandCameraE0(const char* texts, const CommandArg* args, int count) {
    const float x = GetFloat(texts, args, count, 0);
    const float y = GetFloat(texts, args, count, 1);
    const float z = GetFloat(texts, args, count, 2);
    const int mode = GetInt(texts, args, count, 3);
    const int actor = GetInt(texts, args, count, 4);
    const int node = GetInt(texts, args, count, 5);
    const Eva::EmVector place = MakePoint(x, y, z);
    Camera* camera = GetCamera();
    if (camera == nullptr) return;
    switch (mode) {
    case 0:
        camera->sub_1403770a0(place);
        break;
    case 1: {
        Camera::Anchor anchor;
        anchor.m_actor = actor;
        anchor.m_node = node;
        anchor.m_offset = place;
        camera->m_anchore0 = anchor;
        break;
    }
    }
}

void CommandCamera376f40(const char* texts, const CommandArg* args, int count) {
    const float x = GetFloat(texts, args, count, 0);
    const float y = GetFloat(texts, args, count, 1);
    const float z = GetFloat(texts, args, count, 2);
    if (Camera* camera = GetCamera()) camera->sub_140376f40(x, y, z);
}

void CommandCamera377320(const char* texts, const CommandArg* args, int count) {
    const int value0 = GetInt(texts, args, count, 0);
    const int value1 = GetInt(texts, args, count, 1);
    const float x = GetFloat(texts, args, count, 2);
    const float y = GetFloat(texts, args, count, 3);
    const float z = GetFloat(texts, args, count, 4);
    float value5 = GetFloat(texts, args, count, 5);
    float value6 = GetFloat(texts, args, count, 6);
    int value7 = GetInt(texts, args, count, 7);
    if (count <= 5) {
        value5 = 1.0f;
        value6 = 0.0f;
        value7 = 0;
    }
    Camera* camera = GetCamera();
    if (camera == nullptr) return;
    camera->sub_140377320(value0, value1, MakePoint(x, y, z), value5, value6, value7 == 0);
    camera->sub_1403773e0(0.0f, 0);
}

void CommandCamera377070(const char* texts, const CommandArg* args, int count) {
    const int value0 = GetInt(texts, args, count, 0);
    const float value1 = GetFloat(texts, args, count, 1);
    if (Camera* camera = GetCamera()) camera->sub_140377070(value0, value1);
}

void CommandCamera377380(const char* texts, const CommandArg* args, int count) {
    const int value0 = GetInt(texts, args, count, 0);
    const float value1 = GetFloat(texts, args, count, 1);
    if (Camera* camera = GetCamera()) camera->sub_140377380(value0, value1);
}

void CommandCamera377040(const char* texts, const CommandArg* args, int count) {
    const int value0 = GetInt(texts, args, count, 0);
    const float value1 = GetFloat(texts, args, count, 1);
    if (Camera* camera = GetCamera()) camera->sub_140377040(value0, value1);
}

void CommandCameraAngle(const char* texts, const CommandArg* args, int count) {
    const float degrees = GetFloat(texts, args, count, 0);
    if (Camera* camera = GetCamera()) camera->sub_140376f80(degrees * 0.0174532924f);
}

void CommandStage385160(const char* texts, const CommandArg* args, int count) {
    const int value = GetInt(texts, args, count, 0);
    if (Stage* stage = GetStage()) stage->sub_140385160(value != 0);
}

void CommandSelectArea(const char* texts, const CommandArg* args, int count) {
    const int area = GetInt(texts, args, count, 0);
    if (Stage* stage = GetStage()) stage->SelectArea(area - 1, 0);
}

void CommandStage365150(const char* texts, const CommandArg* args, int count) {
    const int value = GetInt(texts, args, count, 0);
    if (Stage* stage = GetStage()) stage->sub_140365150(value != 0);
}

void CommandEnableShip(const char* texts, const CommandArg* args, int count) {
    const int enable = GetInt(texts, args, count, 0);
    if (Stage* stage = GetStage()) stage->EnableShip(enable != 0);
}

void CommandEnableObject(const char* texts, const CommandArg* args, int count) {
    const char* name = GetText(texts, args, count, 0);
    const int enable = GetInt(texts, args, count, 1);
    if (Stage* stage = GetStage()) stage->EnableObject(name, enable != 0);
}

void CommandStage17d4c0(const char* texts, const CommandArg* args, int count) {
    const int value = GetInt(texts, args, count, 0);
    if (Stage* stage = GetStage()) stage->sub_14017d4c0(value != 0);
}

void CommandEffect(const char* texts, const CommandArg* args, int count) {
    enum { TYPE_STAGE = 4 };  // GUESS: the type whose effects belong to the stage
    const int index = GetInt(texts, args, count, 0);
    const int type = GetInt(texts, args, count, 1);
    const int node = GetInt(texts, args, count, 2);
    int id = GetInt(texts, args, count, 3);
    const int bone = GetInt(texts, args, count, 4);
    const float x = GetFloat(texts, args, count, 5);
    const float y = GetFloat(texts, args, count, 6);
    const float z = GetFloat(texts, args, count, 7);
    const float rotationX = GetFloat(texts, args, count, 8);
    const float rotationY = GetFloat(texts, args, count, 9);
    const float rotationZ = GetFloat(texts, args, count, 10);
    const int mode = GetInt(texts, args, count, 11);
    Actor* actors = GetActors();
    Effects* effects = GetEffects();
    Common::IChara* chara = nullptr;
    Vfx::IVfxOwner* owner = nullptr;
    if (actors != nullptr) {
        chara = actors->sub_140370680(index);
        owner = static_cast<Vfx::IVfxOwner*>(actors->GetUnknown50(index));
    }
    if (owner == nullptr) return;
    Vfx::Manager* manager = Vfx::Manager::GetInstancePtr();
    if (manager == nullptr) return;

    MobVfxParam param;
    Eva::EmMatrix matrix = Eva::EmMathConst::mIdentity;
    if (chara != nullptr && node != -1) chara->vf72(matrix, node);
    param.m_effectId00 = bone;
    param.m_owner08 = owner;
    param.m_pos10 = TransformPoint(Eva::EmVector(x, y, z, 1.0f), matrix);
    param.m_dir20 = Eva::EmVector(0.0f, 0.0f, -1.0f, 1.0f);
    Eva::EmMatrix world;
    chara->vf62(world);
    Eva::EmMatrix rotation;
    Battle::SetRotationXYZ(&rotation, rotationX, rotationY, rotationZ);
    param.m_dir20 = TransformDirection(param.m_dir20, MultiplyMatrix(world, rotation));

    int flags;
    int value = -1;
    switch (mode) {
    case 0:
        flags = 0;
        break;
    case 2:
        flags = 1;
        value = 1;
        break;
    case 3:
        flags = 1;
        value = 2;
        break;
    default:
        flags = 1;
        break;
    }
    if (id < 0 && type == TYPE_STAGE) {
        const std::string name = effects != nullptr ? effects->GetName() : std::string();
        id = manager->GetIdByName(TYPE_STAGE, name.c_str());
    }
    Stage* stage = GetStage();
    manager->Play(&param, type, id, flags, value, stage != nullptr ? stage->GetStage() : -1);
}

void CommandScreenEffect(const char* texts, const CommandArg* args, int count) {
    const int index = GetInt(texts, args, count, 0);
    const int bone = GetInt(texts, args, count, 1);
    const int id = GetInt(texts, args, count, 2);
    const float x = GetFloat(texts, args, count, 3);
    const float y = GetFloat(texts, args, count, 4);
    const float z = GetFloat(texts, args, count, 5);
    const int stop = GetInt(texts, args, count, 6);
    const int reset = GetInt(texts, args, count, 7);
    Actor* actors = GetActors();
    if (actors == nullptr) return;
    Vfx::IVfxOwner* owner = static_cast<Vfx::IVfxOwner*>(actors->GetUnknown50(index));
    if (owner == nullptr) return;
    Pe::Manager* manager = Pe::Manager::GetInstancePtr();
    if (manager == nullptr) return;
    if (reset) {
        manager->Reset();
    } else if (stop) {
        manager->Stop(owner);
    } else {
        Pe::EffectParam param;
        param.id = id;
        param.owner = owner;
        param.bone = bone;
        param.position = MakePoint(x, y, z);
        param.file = nullptr;
        param.screen = 0;
        param.value3c = index;
        manager->Play(param);
    }
}

// The aura of a character. The table comes from the files of the system.
void CommandAura(const char* texts, const CommandArg* args, int count) {
    const int index = GetInt(texts, args, count, 0);
    const int effect = GetInt(texts, args, count, 1);
    const int flag = GetInt(texts, args, count, 2);
    Actor* actors = GetActors();
    const AuraFile* file = static_cast<const AuraFile*>(SystemResourceManager::GetInstancePtr()->GetFile1());
    const Common::CharaModelSpecFile* charas =
        reinterpret_cast<const Common::CharaModelSpecFile*>(g_mob_files->GetFile(0));
    if (actors == nullptr) return;
    const Common::CharaModelSpec* spec = Common::FindCharaModelSpec(charas, actors->GetCode(index));
    Vfx::IVfxOwner* owner = static_cast<Vfx::IVfxOwner*>(actors->GetUnknown50(index));
    if (spec == nullptr || owner == nullptr) return;

    int type = 0;
    const int costume = actors->GetUnknown28(index);
    const AuraRecord* aura = sub_14085c550(file, actors->GetCode(index), costume);
    if (aura == nullptr) aura = sub_14085c550(file, actors->GetCode(index), 0);
    if (aura != nullptr) type = aura->m_type08;
    const GivenMob* mob = static_cast<const GivenMob*>(actors->GetUnknown10(index));
    bool given = false;
    if (mob != nullptr && (mob->m_flagsb0 & 0x10)) {
        type = 5;
        const int state = mob->m_chara4d8->vf29();
        if (state != 100 && static_cast<unsigned int>(state - 101) <= 1) type = 6;
        given = true;
    }
    if ((!given && static_cast<unsigned int>(type) >= 0x48) ||
        static_cast<unsigned int>(type) >= static_cast<unsigned int>(file->m_num08)) {
        type = 0;
    }

    const AuraType* types = file->GetTypes();
    if (types == nullptr) return;
    const AuraEffect* effects = types[type].GetEffects(file);
    if (effects == nullptr) return;
    Vfx::Manager* manager = Vfx::Manager::GetInstancePtr();
    if (manager == nullptr) return;
    MobVfxParam param;
    param.m_effectId00 = effects[effect].m_id04;
    param.m_owner08 = owner;
    manager->Play(&param, 0, 1, flag != 0, -1, -1);
}

void CommandDof(const char* texts, const CommandArg* args, int count) {
    const int mode = GetInt(texts, args, count, 0);
    const float rangeNear = GetFloat(texts, args, count, 1);
    const float value2c = GetFloat(texts, args, count, 2);
    const int value30 = GetInt(texts, args, count, 3);
    const int value34 = GetInt(texts, args, count, 4);
    PostEffect* effect = GetPostEffect();
    if (effect == nullptr) return;
    switch (mode) {
    case 0:
        effect->m_dof.SetEnable(0);
        break;
    case 1: {
        effect->m_dof.SetEnable(1);
        DofParam param;
        param.m_rangeNear = rangeNear;
        param.m_value2c = value2c;
        param.m_mode = value30;
        param.m_value34 = value34;
        effect->m_dof.Start(param, 0);
        break;
    }
    default:
        effect->m_dof.Restore();
        break;
    }
}

void CommandVfxMask(const char* texts, const CommandArg* args, int count) {
    const int bit = GetInt(texts, args, count, 0);
    Vfx::Manager::GetInstancePtr()->Func39D0(1 << bit);
}

void CommandSound(const char* texts, const CommandArg* args, int count) {
    const int type = GetInt(texts, args, count, 0);
    int cue = GetInt(texts, args, count, 1);
    const int kind = GetInt(texts, args, count, 2);
    if (type == 1 && static_cast<unsigned int>(kind - 1) <= 2) {
        // The line of the voice that the created character has.
        const Lobby::LobbyCharaEntry* entry = Common::AvatarDataManager::GetInstancePtr()->FindEntry(0);
        if (entry != nullptr) {
            const unsigned int voice = CheckVoice(entry->m_block00.m_unknown00[2]);
            int lines = (kind == 1) + 1;
            if (kind == 2) {
                lines = 5;
            } else if (kind == 3) {
                lines = 1;
            }
            cue += lines * voice;
            if (sub_1402900d0(entry->m_block00.m_unknown00[0])) cue += lines * 15;
        }
    }
    GetSoundPlayer()->Play(type, cue);
}

void CommandStopSound(const char* texts, const CommandArg* args, int count) {
    const int type = GetInt(texts, args, count, 0);
    const int releaseMs = GetInt(texts, args, count, 1);
    GetSoundPlayer()->Stop(type, releaseMs);
}

void CommandMusic(const char* texts, const CommandArg* args, int count) {
    const int mode = GetInt(texts, args, count, 0);
    const int cue = GetInt(texts, args, count, 1);
    const int value = GetInt(texts, args, count, 2);
    switch (mode) {
    case 0:
        Sound::StopBankType(1, 0);
        Sound::CreateAndPlayCue(1, cue, 0, nullptr, nullptr, nullptr, nullptr, -1.0f, value, 0, 0);
        break;
    }
}

void CommandStopMusic(const char* texts, const CommandArg* args, int count) {
    const int mode = GetInt(texts, args, count, 0);
    const int releaseMs = GetInt(texts, args, count, 1);
    Sound::StopBankType(mode != 0 ? -1 : 1, releaseMs);
}

void CommandShaderParam(const char* texts, const CommandArg* args, int count) {
    const int id = GetInt(texts, args, count, 0);
    Common::SceneShaderParam::GetInstancePtr()->ApplyToAll(id, -1, 0);
}

void CommandDofFade(const char* texts, const CommandArg* args, int count) {
    const int mode = GetInt(texts, args, count, 0);
    const float rangeNear = GetFloat(texts, args, count, 1);
    const float value2c = GetFloat(texts, args, count, 2);
    const int value30 = GetInt(texts, args, count, 3);
    const int value34 = GetInt(texts, args, count, 4);
    const int frames = GetInt(texts, args, count, 5);
    PostEffect* effect = GetPostEffect();
    if (effect == nullptr) return;
    switch (mode) {
    case 0:
        effect->m_dof.SetEnable(0);
        break;
    case 1: {
        effect->m_dof.SetEnable(1);
        DofParam param;
        param.m_rangeNear = rangeNear;
        param.m_value2c = value2c;
        param.m_mode = value30;
        param.m_value34 = value34;
        effect->m_dof.Start(param, frames);
        break;
    }
    default:
        effect->m_dof.Restore();
        break;
    }
}

void CommandColor(const char* texts, const CommandArg* args, int count) {
    const int mode = GetInt(texts, args, count, 0);
    const float value70 = GetFloat(texts, args, count, 1);
    const float value74 = GetFloat(texts, args, count, 2);
    const float value78 = GetFloat(texts, args, count, 3);
    const float value7c = GetFloat(texts, args, count, 4);
    const float value80 = GetFloat(texts, args, count, 5);
    const float value84 = GetFloat(texts, args, count, 6);
    const float value88 = GetFloat(texts, args, count, 7);
    const float value8c = GetFloat(texts, args, count, 8);
    const float value90 = GetFloat(texts, args, count, 9);
    const float value94 = GetFloat(texts, args, count, 10);
    const float value98 = GetFloat(texts, args, count, 11);
    const float value9c = GetFloat(texts, args, count, 12);
    const float valuea0 = GetFloat(texts, args, count, 13);
    const float red = GetFloat(texts, args, count, 14);
    const float green = GetFloat(texts, args, count, 15);
    const float blue = GetFloat(texts, args, count, 16);
    const float alpha = GetFloat(texts, args, count, 17);
    const int frames = GetInt(texts, args, count, 18);
    PostEffect* effect = GetPostEffect();
    if (effect == nullptr) return;
    switch (mode) {
    case 0:
        effect->m_color.SetEnable(0);
        break;
    case 1: {
        effect->m_color.SetEnable(1);
        ColorParam param;
        param.m_value70 = value70;
        param.m_value74 = value74;
        param.m_value78 = value78;
        param.m_value7c = value7c;
        param.m_value80 = value80;
        param.m_value84 = value84;
        param.m_value88 = value88;
        param.m_value8c = value8c;
        param.m_value90 = value90;
        param.m_value94 = value94;
        param.m_value98 = value98;
        param.m_value9c = value9c;
        param.m_valuea0 = valuea0;
        param.m_red = red;
        param.m_green = green;
        param.m_blue = blue;
        param.m_alpha = alpha;
        effect->m_color.Start(param, frames);
        break;
    }
    default:
        effect->m_color.Restore();
        break;
    }
}

void CommandShadow(const char* texts, const CommandArg* args, int count) {
    const int mode = GetInt(texts, args, count, 0);
    const float shadowFar = GetFloat(texts, args, count, 1);
    const float value08 = GetFloat(texts, args, count, 2);
    const float value0c = GetFloat(texts, args, count, 3);
    const float value10 = GetFloat(texts, args, count, 4);
    const float scale = GetFloat(texts, args, count, 5);
    const int frames = GetInt(texts, args, count, 6);
    SceneParam* scene = GetSceneParam();
    if (scene == nullptr) return;
    if (static_cast<unsigned int>(mode) > 1) {
        scene->m_shadow.sub_14037ff40();
    } else {
        scene->m_shadow.SetPerspective(mode == 0);
        ShadowSetting setting;
        setting.Reset();
        setting.shadow_far = shadowFar;
        setting.unknown08 = value08;
        setting.unknown0c = value0c;
        setting.unknown10 = value10;
        setting.ortho_proj_scale = scale;
        scene->m_shadow.Start(setting, frames);
    }
}

void CommandLightShaft(const char* texts, const CommandArg* args, int count) {
    const int mode = GetInt(texts, args, count, 0);
    const int valuef0 = GetInt(texts, args, count, 1);
    const float x = GetFloat(texts, args, count, 2);
    const float y = GetFloat(texts, args, count, 3);
    const float z = GetFloat(texts, args, count, 4);
    const float red = GetFloat(texts, args, count, 5);
    const float green = GetFloat(texts, args, count, 6);
    const float blue = GetFloat(texts, args, count, 7);
    const float value110 = GetFloat(texts, args, count, 8);
    const float value114 = GetFloat(texts, args, count, 9);
    const float value118 = GetFloat(texts, args, count, 10);
    const float value11c = GetFloat(texts, args, count, 11);
    const float value120 = GetFloat(texts, args, count, 12);
    const float value124 = GetFloat(texts, args, count, 13);
    const int frames = GetInt(texts, args, count, 14);
    PostEffect* effect = GetPostEffect();
    if (effect == nullptr) return;
    switch (valuef0) {
    case 0:
        effect->m_lightShaft.SetValuef0(0);
        break;
    case 1:
        effect->m_lightShaft.SetValuef0(1);
        break;
    }
    switch (mode) {
    case 0:
        effect->m_lightShaft.SetEnable(0);
        break;
    case 1: {
        effect->m_lightShaft.SetEnable(1);
        LightShaftParam param;
        param.m_position = Eva::EmVector(x, y, z, 1.0f);
        param.m_color.r = red > 0.0f ? red : 0.0f;
        param.m_color.g = green > 0.0f ? green : 0.0f;
        param.m_color.b = blue > 0.0f ? blue : 0.0f;
        param.m_color.a = 1.0f;
        param.m_value110 = value110;
        param.m_value114 = value114;
        param.m_value118 = value118;
        param.m_value11c = value11c;
        param.m_value120 = value120;
        param.m_value124 = value124;
        effect->m_lightShaft.Start(param, frames);
        break;
    }
    default:
        effect->m_lightShaft.Restore();
        break;
    }
}

void CommandShimmerDof(const char* texts, const CommandArg* args, int count) {
    const int mode = GetInt(texts, args, count, 0);
    const float value = GetFloat(texts, args, count, 1);
    SceneParam* param = GetSceneParam();
    if (param == nullptr) return;
    switch (mode) {
    case 0: {
        ShimmerDofSetting setting;
        setting.Reset();
        setting.enable = 1;
        setting.unknown04 = value;
        param->m_shimmerDof.Set(setting);
        break;
    }
    case 1:
        param->m_shimmerDof.SetEnable(0);
        break;
    case 2:
        param->m_shimmerDof.m_saved.Apply();
        break;
    }
}

void CommandAddPicture(const char* texts, const CommandArg* args, int count) {
    const char* name = GetText(texts, args, count, 0);
    const int index = GetInt(texts, args, count, 1);
    const int type = GetInt(texts, args, count, 2);
    const int mode = GetInt(texts, args, count, 3);
    const int frames = GetInt(texts, args, count, 4);
    CutTexture* texture = GetCutTexture();
    if (texture == nullptr) return;
    texture->Add(name, CutTextureDraw(index, type, mode, static_cast<float>(frames)));
}

void CommandMovePicture(const char* texts, const CommandArg* args, int count) {
    const char* name = GetText(texts, args, count, 0);
    const int fromX = GetInt(texts, args, count, 1);
    const int fromY = GetInt(texts, args, count, 2);
    const int toX = GetInt(texts, args, count, 3);
    const int toY = GetInt(texts, args, count, 4);
    const int frames = GetInt(texts, args, count, 5);
    CutTexture* texture = GetCutTexture();
    if (texture == nullptr) return;
    const Eva::EmVector from = MakePosition(static_cast<float>(fromX), static_cast<float>(fromY));
    const Eva::EmVector to = MakePosition(static_cast<float>(toX), static_cast<float>(toY));
    texture->AddMoveEffect(name, from, to, frames);
    texture->Update(0.0f);
}

void CommandPictureUV(const char* texts, const CommandArg* args, int count) {
    const char* name = GetText(texts, args, count, 0);
    const float fromLeft = GetFloat(texts, args, count, 1);
    const float fromTop = GetFloat(texts, args, count, 2);
    const float fromRight = GetFloat(texts, args, count, 3);
    const float fromBottom = GetFloat(texts, args, count, 4);
    const float toLeft = GetFloat(texts, args, count, 5);
    const float toTop = GetFloat(texts, args, count, 6);
    const float toRight = GetFloat(texts, args, count, 7);
    const float toBottom = GetFloat(texts, args, count, 8);
    const int frames = GetInt(texts, args, count, 9);
    CutTexture* texture = GetCutTexture();
    if (texture == nullptr) return;
    const Eva::EmRectFloat from(fromLeft, fromTop, fromRight, fromBottom);
    const Eva::EmRectFloat to(toLeft, toTop, toRight, toBottom);
    texture->AddUVEffect(name, from, to, frames);
    texture->Update(0.0f);
}

void CommandPictureColor(const char* texts, const CommandArg* args, int count) {
    const char* name = GetText(texts, args, count, 0);
    const int fromRed = GetInt(texts, args, count, 1);
    const int fromGreen = GetInt(texts, args, count, 2);
    const int fromBlue = GetInt(texts, args, count, 3);
    const int fromAlpha = GetInt(texts, args, count, 4);
    const int toRed = GetInt(texts, args, count, 5);
    const int toGreen = GetInt(texts, args, count, 6);
    const int toBlue = GetInt(texts, args, count, 7);
    const int toAlpha = GetInt(texts, args, count, 8);
    const int frames = GetInt(texts, args, count, 9);
    CutTexture* texture = GetCutTexture();
    if (texture == nullptr) return;
    texture->AddColorEffect(name, PackColor(fromRed, fromGreen, fromBlue, fromAlpha),
                            PackColor(toRed, toGreen, toBlue, toAlpha), frames);
    texture->Update(0.0f);
}

void CommandPictureScale(const char* texts, const CommandArg* args, int count) {
    const char* name = GetText(texts, args, count, 0);
    const float fromX = GetFloat(texts, args, count, 1);
    const float fromY = GetFloat(texts, args, count, 2);
    const float toX = GetFloat(texts, args, count, 3);
    const float toY = GetFloat(texts, args, count, 4);
    const int frames = GetInt(texts, args, count, 5);
    CutTexture* texture = GetCutTexture();
    if (texture == nullptr) return;
    texture->AddScaleEffect(name, fromX, fromY, toX, toY, frames);
    texture->Update(0.0f);
}

void CommandCaptionOption(const char* texts, const CommandArg* args, int count) {
    const int value1 = GetInt(texts, args, count, 0);
    const int value2 = GetInt(texts, args, count, 1);
    if (Caption* caption = GetCaption()) caption->ShowPicture(value1, value2 == 0);
}

void CommandCaption(const char* texts, const CommandArg* args, int count) {
    const int kind = GetInt(texts, args, count, 0);
    const char* text = GetText(texts, args, count, 1);
    const int value2 = GetInt(texts, args, count, 2);
    const int value3 = GetInt(texts, args, count, 3);
    const int value4 = GetInt(texts, args, count, 4);
    CutsceneFile* file = GetFile();
    Caption* caption = GetCaption();
    if (caption == nullptr) return;
    std::string name;
    switch (kind) {
    case 0:
        // The name of the scene; with "D16" in it only the first six characters stay.
        if (file != nullptr) {
            const FileHeader* header = file->m_header;
            if (header != nullptr && header->GetSection20() != nullptr) {
                char buffer[0x100];
                sub_140032a20(buffer, "%s", header->GetSection20());
                name.assign(buffer, strlen(buffer));
                if (name.find("D16") != std::string::npos && name.length() >= 10) {
                    name.erase(6, static_cast<int>(name.length()) - 1);
                }
            }
        }
        break;
    case 1:
        if (text != nullptr) name = text;
        break;
    }
    caption->ShowText(name.c_str(), value2, sub_14028ffa0(value3), value4);
}

}  // namespace Demo
}  // namespace Game
}  // namespace XG
