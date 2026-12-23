#pragma once
#include <deque>
#include <vector>
#include "Game/Battle/CharacterFileTable.h"
#include "Game/Common/Message/TextDraw.h"
#include "Job/Helper.h"

namespace XG {
namespace Eva {
class EmDrawContext;
class EmTextureContainer;
class IEmSpriteContainer;
}  // namespace Eva
namespace Game {
namespace Sprite { class Sprite; }
namespace Menu {

// How the subtitles look. GUESS: names.
struct SubtitlesSettings {
    SubtitlesSettings() : is_large(true), background(2), time(6.0f) {}
    bool is_large;   // +0x00 selects the node that gives place and size of a row
    int background;  // +0x04 0 has none, 1 and 2 are two different ones
    float time;      // +0x08 seconds that a row stays
};

// Up to five rows of text, the newest one first, each with the name of its
// speaker. A row disappears after some seconds.
// Class name from RTTI (Job::Functor). GUESS: all other names.
class Subtitles : public Job::Helper {
public:
    Subtitles();   // 0x14068f430
    ~Subtitles();  // 0x14068f550

    void Load();      // 0x14068f600
    int IsLoaded();   // 0x14068f700
    void Release();   // 0x14068f820
    void SetSettings(const SubtitlesSettings& settings);  // 0x14068fc40, removes all rows
    void Create(const SubtitlesSettings& settings);       // 0x14068fc70, when the files are loaded
    void Add(const std::wstring& name, const std::wstring& text);  // 0x14068fdc0

private:
    enum { kMaxRows = 5 };
    struct Row {
        explicit Row(float time) : m_time58(time) {}
        Common::Message::TextDraw m_draw00;
        float m_time58;  // +0x58 seconds left
    };

    void DrawJob(Job::HandlePrefix* job);    // 0x14068f710, section 0x17
    void UpdateJob(Job::HandlePrefix* job);  // 0x14068f7f0, section 2
    void Draw(Eva::EmDrawContext* context);  // 0x14068f880
    std::vector<std::wstring> Split(const std::wstring& name, const std::wstring& text);  // 0x140690040
    void Update();                           // 0x140690570

    Battle::CharacterFileTable m_files18;       // +0x18, SUBTITLE.emb and .ems
    Sprite::Sprite* m_sprite38;                 // +0x38
    Eva::EmTextureContainer* m_textures40;      // +0x40
    Eva::IEmSpriteContainer* m_container48;     // +0x48
    SubtitlesSettings m_settings50;             // +0x50
    std::deque<Row> m_rows60;                   // +0x60
};
static_assert(sizeof(Subtitles) == 0x88, "the manager has a member behind it");

}  // namespace Menu
}  // namespace Game
}  // namespace XG
