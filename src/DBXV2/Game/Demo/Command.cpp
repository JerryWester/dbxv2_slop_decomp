#include "XG/Heap.h"

#include <string.h>
#include <string>

#include "Eva/EmMath.h"
#include "Game/Demo/Caption.h"
#include "Game/Demo/CutTexture.h"
#include "Game/Demo/FileName.h"
#include "Game/Demo/Player.h"
#include "Game/Demo/SceneParam.h"

namespace std {
extern template string::~basic_string();                   // 0x140020520
extern template string& string::assign(const char*);  // 0x1400bcc50
}  // namespace std

void sub_140032a20(char* output, const char* format, ...);
int sub_14028ffa0(int value);

namespace XG {
namespace Game {
namespace Demo {

// The commands of a cutscene file. The arguments are offsets into the text
// block, 8 bytes each; a missing argument is 0.
// GUESS: names; the table with the addresses is at 0x140fd5bd0 and on.
typedef unsigned __int64 CommandArg;

void CommandShimmerDof(const char* texts, const CommandArg* args, int count);       // 0x14036e000
void CommandAddPicture(const char* texts, const CommandArg* args, int count);       // 0x14036e100
void CommandMovePicture(const char* texts, const CommandArg* args, int count);      // 0x14036e2b0
void CommandPictureUV(const char* texts, const CommandArg* args, int count);        // 0x14036e490
void CommandPictureColor(const char* texts, const CommandArg* args, int count);     // 0x14036e750
void CommandPictureScale(const char* texts, const CommandArg* args, int count);     // 0x14036ea40
void CommandCaptionOption(const char* texts, const CommandArg* args, int count);    // 0x14036ebf0
void CommandCaption(const char* texts, const CommandArg* args, int count);          // 0x14036eca0

namespace {

inline int GetInt(const char* texts, const CommandArg* args, int count, int index) {
    if (index < count) {
        const char* value = GetName00(reinterpret_cast<const FileRecord*>(&args[index]), texts);
        if (value != nullptr) return *reinterpret_cast<const int*>(value);
    }
    return 0;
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
    return player != nullptr ? player->m_sceneParam : nullptr;
}

inline CutTexture* GetCutTexture() {
    Player* player = Player::GetCurrent();
    return player != nullptr ? player->m_cutTexture : nullptr;
}

inline Caption* GetCaption() {
    Player* player = Player::GetCurrent();
    return player != nullptr ? player->m_caption : nullptr;
}

inline CutsceneFile* GetFile() {
    Player* player = Player::GetCurrent();
    return player != nullptr ? player->m_file : nullptr;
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

}  // namespace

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
    CutTextureDraw draw;
    draw.m_index = index;
    draw.m_type = type;
    draw.m_position = Eva::EmMathConst::vW;
    draw.m_uv = Eva::EmRectFloat(0.0f, 0.0f, 1.0f, 1.0f);
    draw.m_color = 0xffffffff;
    draw.m_scaleX = 1.0f;
    draw.m_scaleY = 1.0f;
    draw.m_mode = mode;
    draw.m_restFrames = static_cast<float>(frames);
    texture->Add(name, draw);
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
