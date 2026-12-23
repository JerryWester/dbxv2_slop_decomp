#pragma once
#include "XG/Api.h"
#include "XG/Math.h"

namespace XG {
namespace GE {

class DeviceBase;
class Texture2D;

// Fixed-cell ASCII font drawn as textured quads.
class XGCORE_API BitmapFont {
public:
    // Only the copies are exported, no moves.
    BitmapFont& operator=(const BitmapFont&) = default;

    struct FontDesc {
        int cell_width;    // 0x00
        int cell_height;   // 0x04
        int unk08;
        int line_height;   // 0x0c
    };

    struct Cell {
        short u, v;          // 0x00
        short offset_x;      // 0x04
        short offset_y;      // 0x06
        short advance;       // 0x08
        short width;         // 0x0a
        short height;        // 0x0c
    };

    BitmapFont();

    void SetTexture(Texture2D* texture);
    void SetFontDesc(const FontDesc& desc);
    const Cell& GetCell(unsigned char code) const;
    void SetCell(unsigned char code, const Cell& cell);
    int GetTextWidth(const char* text, int length) const;
    int GetTextHeight(const char* text) const;
    void SetScale(float scale);
    void SetColor(Color color);
    void DrawTextW(float x, float y, float z, const char* text);

    DeviceBase* m_device;     // 0x000
    Texture2D* m_texture;     // 0x008
    FontDesc m_desc;          // 0x010
    Cell m_cells[256];        // 0x020
    float m_scale;            // 0xe20
    Color m_color;            // 0xe24
};

}  // namespace GE
}  // namespace XG
