#include "GE/BitmapFont.h"
#include "GE/Device.h"
#include "GE/Resource.h"
#include <string.h>

namespace XG {
namespace GE {

namespace {
// One corner of a glyph quad: position, packed color and texture coordinate.
struct FontVertex {
    float x, y, z;
    Color color;
    float u, v;
};

enum : unsigned int {
    CMD_DRAW_DIRECT = 0x24,
};

// GE::DeviceBase bodies, inlined here by LTCG.
inline void* allocBuffer(DeviceBase* device, unsigned int size, unsigned int align) {
    CmdUnit* unit = device->m_command_list;
    if (!unit) return 0;
    return unit->AllocateBuffer(size, align);
}

inline void drawDirect(DeviceBase* device, unsigned int type, unsigned int count, const void* data,
                       unsigned int stride) {
    unsigned long long* cmd = device->m_command_list->Allocate(6, 8);
    cmd[0] = (CMD_DRAW_DIRECT << 16) | 6;
    cmd[1] = type;
    cmd[2] = count;
    cmd[3] = 0;
    cmd[4] = stride;
    cmd[5] = reinterpret_cast<unsigned long long>(data);
}
}  // namespace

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

void BitmapFont::DrawTextW(float x, float y, float z, const char* text) {
    if (!text || !m_device) return;
    int length = (int)strlen(text);
    if (length <= 0) return;
    if (m_texture) m_device->SetTexture(0, m_texture);
    float cell_width = (float)m_desc.cell_width;
    float cell_height = (float)m_desc.cell_height;
    FontVertex* vertices =
        static_cast<FontVertex*>(allocBuffer(m_device, length * 6 * sizeof(FontVertex), 16));
    FontVertex* vertex = vertices;
    const unsigned char* cursor = reinterpret_cast<const unsigned char*>(text);
    if (*cursor) {
        float inv_width = 1.0f / cell_width;
        float inv_height = 1.0f / cell_height;
        do {
            const Cell& cell = m_cells[*cursor];
            float left = cell.offset_x * m_scale + x;
            float right = cell.width * m_scale + left;
            float top = cell.offset_y * m_scale + y;
            float bottom = cell.height * m_scale + top;
            float u0 = cell.u * inv_width;
            float u1 = inv_width * cell.width + u0;
            float v0 = cell.v * inv_height;
            float v1 = inv_height * cell.height + v0;
            vertex[0].x = left;
            vertex[0].y = top;
            vertex[0].z = z;
            vertex[0].color = m_color;
            vertex[0].u = u0;
            vertex[0].v = v0;
            vertex[1].x = right;
            vertex[1].y = top;
            vertex[1].z = z;
            vertex[1].color = m_color;
            vertex[1].u = u1;
            vertex[1].v = v0;
            vertex[2].x = left;
            vertex[2].y = bottom;
            vertex[2].z = z;
            vertex[2].color = m_color;
            vertex[2].u = u0;
            vertex[2].v = v1;
            vertex[3].x = left;
            vertex[3].y = bottom;
            vertex[3].z = z;
            vertex[3].color = m_color;
            vertex[3].u = u0;
            vertex[3].v = v1;
            vertex[4].x = right;
            vertex[4].y = top;
            vertex[4].z = z;
            vertex[4].color = m_color;
            vertex[4].u = u1;
            vertex[4].v = v0;
            vertex[5].x = right;
            vertex[5].y = bottom;
            vertex[5].z = z;
            vertex[5].color = m_color;
            vertex[5].u = u1;
            vertex[5].v = v1;
            vertex += 6;
            ++cursor;
            x += cell.advance * m_scale;
        } while (*cursor);
    }
    drawDirect(m_device, 4, length * 2, vertices, sizeof(FontVertex));
}

}  // namespace GE
}  // namespace XG
