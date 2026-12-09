#include "Eva/EmSprite.h"

#include <cmath>
#include <cstring>

namespace XG {
namespace Eva {

namespace {

constexpr float radians_per_degree = 0.017453292f;
constexpr auto line_strip = static_cast<EmPrimitiveType>(3);

struct CollisionVertex {
    float x;
    float y;
    float z;
    unsigned int color;
};

static inline CollisionVertex* allocateVertices(EmGeDeviceContext* context, unsigned int bytes) {
    auto* list = context->m_device.m_command_list;
    if (!list)
        return nullptr;
    return static_cast<CollisionVertex*>(list->AllocateBuffer(bytes, 8));
}

}  // namespace

EmSpriteCollision::EmSpriteCollision()
    : m_type(NONE), m_unk08(0), m_translate_x(0.0f), m_translate_y(0.0f),
      m_scale_x(0.0f), m_scale_y(0.0f), m_rotate(0.0f) {}

EmSpriteCollision::EmSpriteCollision(const EmSpriteCollision& other) = default;
EmSpriteCollision& EmSpriteCollision::operator=(const EmSpriteCollision& other) = default;

void EmSpriteCollision::SetDefaultValue() {
    m_type = NONE;
    m_unk08 = 0;
    m_rect.Set(0.0f, 0.0f, 0.0f, 1.0f);
    m_circle.Set(0.0f, 0.0f, 0.0f, 1.0f);
    m_translate_x = 0.0f;
    m_translate_y = 0.0f;
    m_scale_x = 1.0f;
    m_scale_y = 1.0f;
    m_rotate = 0.0f;
    m_color.value = 0xffff00ff;
}

void EmSpriteCollision::SetType(unsigned int type) { m_type = type; }
void EmSpriteCollision::SetRect(const EmVector& rect) { m_rect = rect; }
void EmSpriteCollision::SetRadius(float radius) { m_circle.z = radius; }
void EmSpriteCollision::SetColor(EmColor32& color) { m_color = color; }

void EmSpriteCollision::SetCircle(float x, float y) {
    m_circle.x = x;
    m_circle.y = y;
}

void EmSpriteCollision::SetTranslate(float x, float y) {
    m_translate_x = x;
    m_translate_y = y;
}

void EmSpriteCollision::SetScale(float x, float y) {
    m_scale_x = x;
    m_scale_y = y;
}

int EmSpriteCollision::HitTest(float x, float y) const {
    const auto type = m_type;
    if (type != NONE) {
        x -= m_translate_x;
        y -= m_translate_y;
        const float angle = m_rotate * -radians_per_degree;
        const float sine = sinf(angle);
        const float cosine = cosf(angle);
        const float local_y = (sine * x + cosine * y) / m_scale_y;
        const float local_x = (cosine * x - sine * y) / m_scale_x;
        switch (type) {
        case RECT:
            if (!(local_x >= m_rect.x) || local_x > m_rect.z ||
                !(local_y >= m_rect.y) || local_y > m_rect.w)
                break;
            return 1;
        case CIRCLE: {
            const float dx = local_x - m_circle.x;
            const float dy = local_y - m_circle.y;
            if (dy * dy + dx * dx > m_circle.z * m_circle.z)
                break;
            return 1;
        }
        default:
            break;
        }
    }
    return 0;
}

void EmSpriteCollision::Draw(EmDrawContext* context) const {
    auto* device_context = &context->m_ge_device_context;
    if (m_type == RECT)
        drawRect(device_context);
    else if (m_type == CIRCLE)
        drawCircle(device_context);
}

__declspec(noinline) void EmSpriteCollision::drawRect(EmGeDeviceContext* context) const {
    constexpr unsigned int count = 4;
    auto* vertices = allocateVertices(context, (count + 1) * sizeof(CollisionVertex));
    vertices[0].x = vertices[1].x = m_rect.x * m_scale_x;
    vertices[2].x = vertices[3].x = m_rect.z * m_scale_x;
    vertices[0].y = vertices[3].y = m_rect.y * m_scale_y;
    vertices[1].y = vertices[2].y = m_rect.w * m_scale_y;

    const float angle = m_rotate * radians_per_degree;
    const float sine = sinf(angle);
    const float cosine = cosf(angle);
    for (unsigned int i = 0; i < count; ++i) {
        auto& v = vertices[i];
        const float x = v.x;
        const float y = v.y;
        v.x = (x * cosine - y * sine) + m_translate_x;
        v.y = (y * cosine + x * sine) + m_translate_y;
        v.z = 0.0f;
        v.color = m_color.value;
    }
    std::memcpy(&vertices[count].x, &vertices[0].x, sizeof(float));
    std::memcpy(&vertices[count].y, &vertices[0].y, sizeof(float));
    std::memcpy(&vertices[count].z, &vertices[0].z, sizeof(float));
    std::memcpy(&vertices[count].color, &vertices[0].color, sizeof(unsigned int));
    context->DrawPrimitiveDirect(line_strip, count, vertices, sizeof(CollisionVertex));
}

__declspec(noinline) void EmSpriteCollision::drawCircle(EmGeDeviceContext* context) const {
    constexpr int count = 12;
    constexpr float radians_per_segment = 0.52359879f;
    auto* vertices = allocateVertices(context, (count + 1) * sizeof(CollisionVertex));
    const float angle = m_rotate * radians_per_degree;
    const float sine = sinf(angle);
    const float cosine = cosf(angle);
    for (int i = 0; i < count; ++i) {
        auto& v = vertices[i];
        const float segment_angle = i * radians_per_segment;
        v.x = sinf(segment_angle) * m_circle.z;
        v.y = cosf(segment_angle) * m_circle.z;
        v.x *= m_scale_x;
        v.y *= m_scale_y;
        const float x = v.x;
        const float y = v.y;
        v.x = ((x * cosine - y * sine) + m_translate_x) + m_circle.x;
        v.y = ((x * sine + y * cosine) + m_translate_y) + m_circle.y;
        v.z = 0.0f;
        v.color = m_color.value;
    }
    std::memcpy(&vertices[count].x, &vertices[0].x, sizeof(float));
    std::memcpy(&vertices[count].y, &vertices[0].y, sizeof(float));
    std::memcpy(&vertices[count].z, &vertices[0].z, sizeof(float));
    std::memcpy(&vertices[count].color, &vertices[0].color, sizeof(unsigned int));
    context->DrawPrimitiveDirect(line_strip, count, vertices, sizeof(CollisionVertex));
}

}  // namespace Eva
}  // namespace XG
