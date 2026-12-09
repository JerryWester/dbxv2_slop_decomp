#include "GE/BitmapFont.h"
#include <string.h>

namespace XG {
namespace GE {

BitmapFont::BitmapFont() : m_device(nullptr), m_texture(nullptr) {
    m_scale = 1.0f;
    unsigned char* color = reinterpret_cast<unsigned char*>(&m_color);
    color[1] = 0xff;
    color[2] = 0xff;
    color[0] = 0xff;
    color[3] = 0xff;
    memset(&m_desc, 0, sizeof(m_desc) + sizeof(m_cells));
}

void BitmapFont::SetTexture(Texture2D* texture) { m_texture = texture; }

void BitmapFont::SetFontDesc(const FontDesc& desc) {
    m_desc = desc;
    if (m_desc.cell_width <= 0) m_desc.cell_width = 1;
    if (m_desc.cell_height <= 0) m_desc.cell_height = 1;
    if (m_desc.unk08 <= 0) m_desc.unk08 = 1;
    if (m_desc.line_height <= 0) m_desc.line_height = 1;
}

const BitmapFont::Cell& BitmapFont::GetCell(unsigned char code) const { return m_cells[code]; }

void BitmapFont::SetCell(unsigned char code, const Cell& cell) { m_cells[code] = cell; }

int BitmapFont::GetTextWidth(const char* text, int length) const {
    if (!text) return 0;
    if (length < 0) length = (int)strlen(text);
    float width = 0.0f;
    const unsigned char* cursor = reinterpret_cast<const unsigned char*>(text);
    while (*cursor) {
        if (!length) break;
        --length;
        width += m_cells[*cursor++].advance * m_scale;
    }
    return (int)(width + 0.5f);
}

int BitmapFont::GetTextHeight(const char*) const { return (int)(m_desc.line_height * m_scale + 0.5f); }

void BitmapFont::SetScale(float scale) { m_scale = scale; }

void BitmapFont::SetColor(Color color) { m_color = color; }

}  // namespace GE
}  // namespace XG
