#pragma once
#include <list>
#include <stdexcept>  // std::string; <string> itself changes what cl expands in the list of items
#include "Eva/EmDrawUtil.h"
#include "Eva/EmTextureContainer.h"
#include "Eva/EmMath.h"

namespace XG {
namespace Eva {
class EmDrawContext;
class EmGeDeviceContext;
}  // namespace Eva
namespace Game {
namespace Battle { class CharacterFileHandle; }
namespace Demo {

class CutEffector;

// GUESS: all names of this header besides CutTexture.

struct FileHeader;

// What is drawn and for how long; the effectors change it.
struct CutTextureDraw {
    enum Type {
        TYPE_PICTURE = 0,     // in its own size at the position
        TYPE_FULL_SCREEN = 1
    };
    enum Mode {
        MODE_CUT = 0,  // GUESS: as long as the cut of the scene is the same
        MODE_TIME = 1  // for a number of frames
    };

    CutTextureDraw() : m_uv(0.0f, 0.0f, 0.0f, 0.0f) {}
    // The whole texture in its own colors. GUESS: a constructor; Demo/Command
    // sets these values without the null of the default constructor.
    CutTextureDraw(int index, int type, int mode, float restFrames) {
        m_index = index;
        m_type = type;
        m_position = Eva::EmMathConst::vW;
        m_uv.left = 0.0f;
        m_uv.top = 0.0f;
        m_uv.right = 1.0f;
        m_uv.bottom = 1.0f;
        m_color = 0xffffffff;
        m_scaleX = 1.0f;
        m_scaleY = 1.0f;
        m_mode = mode;
        m_restFrames = restFrames;
    }
    CutTextureDraw(const CutTextureDraw& other)
        : m_index(other.m_index), m_type(other.m_type), m_position(other.m_position), m_uv(other.m_uv),
          m_color(other.m_color), m_scaleX(other.m_scaleX), m_scaleY(other.m_scaleY), m_mode(other.m_mode),
          m_restFrames(other.m_restFrames) {}

    int m_index;               // +0x00 which texture of the file
    int m_type;                // +0x04 Type
    Eva::EmVector m_position;  // +0x10 for a screen of 1280 x 720
    Eva::EmRectFloat m_uv;     // +0x20
    unsigned int m_color;      // +0x30
    float m_scaleX;            // +0x34
    float m_scaleY;            // +0x38
    int m_mode;                // +0x3c Mode
    float m_restFrames;        // +0x40
};
static_assert(sizeof(CutTextureDraw) == 0x50, "CutTextureDraw size");

// One picture that is shown, with the effects that change it.
struct CutTextureItem {
    std::string m_name;                 // +0x00
    CutTextureDraw m_draw;              // +0x20
    int m_cut;                          // +0x70 GUESS: the cut it was added in
    int m_isOver;                       // +0x74
    std::list<CutEffector*> m_effects;  // +0x78, not owned here
};
static_assert(sizeof(CutTextureItem) == 0x90, "CutTextureItem size");

// The texture file of the pictures and how it is sampled.
struct CutTextureResource {
    CutTextureResource() : m_file(nullptr), m_textures(nullptr), m_sampler(0xffffffff) {}
    ~CutTextureResource() { Release(); }
    void Release();
    void Create();
    bool Has(const CutTextureDraw& draw) const {
        if (m_textures == nullptr) {
            return false;
        }
        const int index = draw.m_index;
        return index >= 0 && index < m_textures->GetSize();
    }

    Battle::CharacterFileHandle* m_file;   // +0x00
    Eva::EmTextureContainer* m_textures;   // +0x08
    unsigned int m_sampler;                // +0x10
};
static_assert(sizeof(CutTextureResource) == 0x18, "CutTextureResource size");

// The pictures a cutscene lays over the screen. RTTI name, vtable 0x140fd8060.
class CutTexture {
public:
    CutTexture();                  // 0x140387c00
    virtual ~CutTexture();         // 0x140387d40 (deleting)

    void Add(const char* name, const CutTextureDraw& draw);  // 0x140387fa0
    void Draw(Eva::EmDrawContext* context);                  // 0x140388160
    void Create();                                           // 0x140388380 makes the textures of the loaded file
    int IsLoaded() const;                                    // 0x140388490
    void Request(const FileHeader* file);                    // 0x1403884c0 the texture file of a cutscene
    void Release();                                          // 0x140388760
    void Update(float seconds);                              // 0x140388d10 removes the pictures whose time is over
    void Clear();                                            // 0x140388f50 removes all pictures

    // Give an effect to every picture of the name; defined in CutEffector.cpp.
    void AddColorEffect(const char* name, const unsigned int& from, const unsigned int& to, int frames);  // 0x140387e40
    void AddMoveEffect(const char* name, const Eva::EmVector& from, const Eva::EmVector& to, int frames);  // 0x140388600
    void AddScaleEffect(const char* name, float fromX, float fromY, float toX, float toY, int frames);  // 0x1403887c0
    void AddUVEffect(const char* name, const Eva::EmRectFloat& from, const Eva::EmRectFloat& to, int frames);  // 0x140388970

private:
    void DrawPicture(Eva::EmDrawContext* context, const CutTextureDraw& draw);     // 0x140389000
    void DrawFullScreen(Eva::EmDrawContext* context, const CutTextureDraw& draw);  // expanded in Draw
    void SetStates(Eva::EmGeDeviceContext* device);                                // 0x140389230

    CutTextureResource m_resource;       // +0x08
    std::list<CutTextureItem> m_items;   // +0x20
    float m_width;                       // +0x30
    float m_height;                      // +0x34
};
static_assert(sizeof(CutTexture) == 0x38, "CutTexture size");

}  // namespace Demo
}  // namespace Game
}  // namespace XG
