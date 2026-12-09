#include <string.h>
#include <math.h>
#include "Eva/EmSprite.h"

namespace XG {
namespace Eva {

static inline unsigned int toColorByte(float f) {
    float v = f * 255.0f;
    if (v < 0.0f) v = 0.0f;
    unsigned int u = static_cast<unsigned int>(v);
    return u < 255 ? u : 255;
}

static inline void setColor32(EmColor32& dst, const EmColor& src) {
    const unsigned int r = toColorByte(src.r);
    const unsigned int g = toColorByte(src.g);
    const unsigned int b = toColorByte(src.b);
    const unsigned int a = toColorByte(src.a);
    dst.SetR(r);
    dst.SetG(g);
    dst.SetB(b);
    dst.SetA(a);
}

// Vertex for the debug line drawings (DrawFrame, DrawCenter).
struct EmSpriteLineVertex {
    float x, y, z;
    unsigned int color;
};

void EmSpritePolygon::SetDefaultValue() {
    struct DefaultVertices { EmSpriteVertex vertex[4]; };
    static const DefaultVertices s_default = [] {
        DefaultVertices result;
        result.vertex[0] = EmSpriteVertex(0.0f, 0.0f, 0.0f, 0xffffffff, 0x00ffffff, 0.0f, 0.0f);
        result.vertex[1] = EmSpriteVertex(0.0f, 0.0f, 0.0f, 0xffffffff, 0x00ffffff, 1.0f, 0.0f);
        result.vertex[2] = EmSpriteVertex(0.0f, 0.0f, 0.0f, 0xffffffff, 0x00ffffff, 0.0f, 1.0f);
        result.vertex[3] = EmSpriteVertex(0.0f, 0.0f, 0.0f, 0xffffffff, 0x00ffffff, 1.0f, 1.0f);
        return result;
    }();
    memcpy(m_vertex, s_default.vertex, sizeof(m_vertex));
    m_center_x = 0.0f;
    m_center_y = 0.0f;
    m_sort_z.value = 0;
}

void EmSpritePolygon::SetPosition(const EMS_RECT& rect) {
    m_vertex[0].x = m_vertex[2].x = rect.left;
    m_vertex[1].x = m_vertex[3].x = rect.right;
    m_vertex[0].y = m_vertex[1].y = rect.top;
    m_vertex[2].y = m_vertex[3].y = rect.bottom;
}

void EmSpritePolygon::SetZ(float z) { m_vertex[0].z = m_vertex[1].z = m_vertex[2].z = m_vertex[3].z = z; }

void EmSpritePolygon::SetUV(const EMS_RECT& rect) {
    m_vertex[0].u = m_vertex[2].u = rect.left;
    m_vertex[1].u = m_vertex[3].u = rect.right;
    m_vertex[0].v = m_vertex[1].v = rect.top;
    m_vertex[2].v = m_vertex[3].v = rect.bottom;
}

void EmSpritePolygon::SetColor(const EmColor& color) {
    EmColor32 c;
    setColor32(c, color);
    m_vertex[0].color = m_vertex[1].color = m_vertex[2].color = m_vertex[3].color = c;
}

void EmSpritePolygon::SetColor(const EmColor& c0, const EmColor& c1, const EmColor& c2, const EmColor& c3) {
    setColor32(m_vertex[0].color, c0);
    setColor32(m_vertex[1].color, c1);
    setColor32(m_vertex[2].color, c2);
    setColor32(m_vertex[3].color, c3);
}

void EmSpritePolygon::SetColor(const EmColor32& color) {
    m_vertex[0].color = m_vertex[1].color = m_vertex[2].color = m_vertex[3].color = color;
}

void EmSpritePolygon::SetColor(const EmColor32& c0, const EmColor32& c1, const EmColor32& c2,
                               const EmColor32& c3) {
    m_vertex[0].color = c0;
    m_vertex[1].color = c1;
    m_vertex[2].color = c2;
    m_vertex[3].color = c3;
}

void EmSpritePolygon::SetFade(const EmColor& fade) {
    EmColor32 c;
    setColor32(c, fade);
    m_vertex[0].fade = m_vertex[1].fade = m_vertex[2].fade = m_vertex[3].fade = c;
}

void EmSpritePolygon::SetFade(const EmColor32& fade) {
    m_vertex[0].fade = m_vertex[1].fade = m_vertex[2].fade = m_vertex[3].fade = fade;
}

void EmSpritePolygon::SetCenter() {
    m_center_x = (m_vertex[0].x + m_vertex[1].x + m_vertex[2].x + m_vertex[3].x) * 0.25f;
    m_center_y = (m_vertex[0].y + m_vertex[1].y + m_vertex[2].y + m_vertex[3].y) * 0.25f;
}

void EmSpritePolygon::SetCenter(float x, float y) {
    m_center_x = x;
    m_center_y = y;
}

float EmSpritePolygon::GetCenterX() const { return m_center_x; }
float EmSpritePolygon::GetCenterY() const { return m_center_y; }

void EmSpritePolygon::SetSortZ() {
    m_sort_z = Fix::FromFloat((m_vertex[0].z + m_vertex[1].z + m_vertex[2].z + m_vertex[3].z) * 0.25f);
}

void EmSpritePolygon::SetSortZ(float z) { m_sort_z = Fix::FromFloat(z); }

EmSpritePolygon::Fix EmSpritePolygon::GetSortZ() const { return m_sort_z; }

int EmSpritePolygon::IsBackFace() const {
    return (m_vertex[2].x - m_vertex[1].x) * (m_vertex[3].y - m_vertex[1].y) -
               (m_vertex[3].x - m_vertex[1].x) * (m_vertex[2].y - m_vertex[1].y) >
           0.0f;
}

void EmSpritePolygon::TranslateX(float x) {
    m_vertex[0].x += x;
    m_vertex[1].x += x;
    m_vertex[2].x += x;
    m_vertex[3].x += x;
}
void EmSpritePolygon::TranslateY(float y) {
    m_vertex[0].y += y;
    m_vertex[1].y += y;
    m_vertex[2].y += y;
    m_vertex[3].y += y;
}
void EmSpritePolygon::TranslateZ(float z) {
    m_vertex[0].z += z;
    m_vertex[1].z += z;
    m_vertex[2].z += z;
    m_vertex[3].z += z;
}
void EmSpritePolygon::Translate(float x, float y, float z) {
    TranslateX(x);
    TranslateY(y);
    TranslateZ(z);
}

void EmSpritePolygon::ScaleX(float x) {
    float offset = (1.0f - x) * m_center_x;
    m_vertex[0].x = m_vertex[0].x * x + offset;
    m_vertex[1].x = m_vertex[1].x * x + offset;
    m_vertex[2].x = m_vertex[2].x * x + offset;
    m_vertex[3].x = m_vertex[3].x * x + offset;
}
void EmSpritePolygon::ScaleY(float y) {
    float offset = (1.0f - y) * m_center_y;
    m_vertex[0].y = m_vertex[0].y * y + offset;
    m_vertex[1].y = m_vertex[1].y * y + offset;
    m_vertex[2].y = m_vertex[2].y * y + offset;
    m_vertex[3].y = m_vertex[3].y * y + offset;
}
void EmSpritePolygon::Scale(float x, float y) {
    ScaleX(x);
    ScaleY(y);
}

void EmSpritePolygon::Rotate(float angle) {
    float s = sinf(angle);
    float c = cosf(angle);
    for (int i = 0; i < 4; i++) {
        float dx = m_vertex[i].x - m_center_x;
        float dy = m_vertex[i].y - m_center_y;
        m_vertex[i].x = dy * s + dx * c + m_center_x;
        m_vertex[i].y = dy * c - dx * s + m_center_y;
    }
}

void EmSpritePolygon::SkewX(float angle) {
    float t = tanf(angle);
    for (int i = 0; i < 4; i++) m_vertex[i].x += (m_vertex[i].y - m_center_y) * t;
}
void EmSpritePolygon::SkewY(float angle) {
    float t = tanf(angle);
    for (int i = 0; i < 4; i++) m_vertex[i].y += (m_vertex[i].x - m_center_x) * t;
}

void EmSpritePolygon::Write(EmSpriteVertex* dst) const { memcpy(dst, m_vertex, sizeof(m_vertex)); }

void EmSpritePolygon::Draw(EmDrawContext* context) const {
    GE::CmdUnit* list = context->m_ge_device_context.m_device.m_command_list;
    EmSpriteVertex* vertex = !list ? nullptr : static_cast<EmSpriteVertex*>(list->AllocateBuffer(sizeof(m_vertex), 8));
    Write(vertex);
    unsigned long long* cmd = context->m_ge_device_context.m_device.m_command_list->Allocate(6, 8);
    cmd[0] = 0x240006;
    cmd[1] = 5;  // triangle strip
    cmd[2] = 2;
    cmd[3] = 0;
    cmd[4] = sizeof(EmSpriteVertex);
    cmd[5] = reinterpret_cast<unsigned long long>(vertex);
}

void EmSpritePolygon::DrawFrame(EmDrawContext* context) const {
    GE::CmdUnit* list = context->m_ge_device_context.m_device.m_command_list;
    EmSpriteLineVertex* v =
        !list ? nullptr : static_cast<EmSpriteLineVertex*>(list->AllocateBuffer(sizeof(EmSpriteLineVertex) * 5, 8));
    static const int order[4] = {0, 1, 3, 2};
    for (int i = 0; i < 4; i++) {
        const EmSpriteVertex& src = m_vertex[order[i]];
        v[i].x = src.x;
        v[i].y = src.y;
        v[i].z = src.z;
        v[i].color = src.color.value;
    }
    v[4].x = m_vertex[0].x;
    v[4].y = m_vertex[0].y;
    for (int i = 0; i < 5; i++) {
        v[i].z = 0.0f;
        v[i].color = 0xff0000ff;
    }
    unsigned long long* cmd = context->m_ge_device_context.m_device.m_command_list->Allocate(6, 8);
    cmd[0] = 0x240006;
    cmd[1] = 3;  // line strip
    cmd[2] = 4;
    cmd[3] = 0;
    cmd[4] = sizeof(EmSpriteLineVertex);
    cmd[5] = reinterpret_cast<unsigned long long>(v);
}

void EmSpritePolygon::DrawCenter(EmDrawContext* context) const {
    GE::CmdUnit* list = context->m_ge_device_context.m_device.m_command_list;
    EmSpriteLineVertex* v =
        !list ? nullptr : static_cast<EmSpriteLineVertex*>(list->AllocateBuffer(sizeof(EmSpriteLineVertex) * 4, 8));
    v[0].x = m_center_x;
    v[0].y = m_center_y;
    v[0].z = 0.0f;
    v[0].color = 0xffff0000;
    v[1].x = m_center_x;
    v[1].y = m_center_y;
    v[1].z = 0.0f;
    v[1].color = 0xffff0000;
    v[2].x = m_center_x;
    v[2].y = m_center_y;
    v[2].z = 0.0f;
    v[2].color = 0xffff0000;
    v[3].x = m_center_x;
    v[3].y = m_center_y;
    v[3].z = 0.0f;
    v[3].color = 0xffff0000;
    v[0].y -= 10.0f;
    v[1].y += 10.0f;
    v[2].x -= 10.0f;
    v[3].x += 10.0f;
    unsigned long long* cmd = context->m_ge_device_context.m_device.m_command_list->Allocate(6, 8);
    cmd[0] = 0x240006;
    cmd[1] = 2;  // line list
    cmd[2] = 2;
    cmd[3] = 0;
    cmd[4] = sizeof(EmSpriteLineVertex);
    cmd[5] = reinterpret_cast<unsigned long long>(v);
}

}  // namespace Eva
}  // namespace XG
