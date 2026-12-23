#include "XG/Heap.h"
#include "Game/Battle/HudText.h"
#include "Eva/EmDrawContext.h"
#include "Eva/EmSprite.h"
#include "Eva/IEmSpriteAction.h"
#include "Eva/IEmSpriteNode.h"
#include "Game/Sprite/Sprite.h"
#include "Game/Sprite/System.h"
#include "XG/OggyManager.h"
#include <string>

// Out of line in retail.
namespace std {
extern template basic_string<wchar_t>::basic_string(const wchar_t*);  // 0x1401ca950
}

namespace XG {
OggyManager* sub_140790710();  // the instance
namespace Game { namespace Battle {

enum { kAlignCenter = 1, kAlignEnd = 2 };

HudText::HudText() : m_kind58(-1), m_is_visible5c(0), m_is_ready60(0), m_has_text64(0), m_is_placed68(0) {}

HudText::~HudText() {
    Release();
}

void HudText::InitHtml(const wchar_t* text, unsigned int kind, unsigned int align_x, unsigned int align_y, float width,
                       float height, int is_padded, unsigned int requested, unsigned int fallback) {
    if (m_draw00.HasSlot() || kind > kLastKind) return;
    if (text == nullptr) {
        m_has_text64 = 0;
        return;
    }
    std::wstring buffer(L"");
    if (is_padded) buffer += L" ";
    buffer += text;
    if (is_padded) buffer += L" ";
    m_draw00.ConfigureTextSlot(kind, buffer.c_str(), requested, 0, fallback, 0, 0);
    Common::Message::TextParam* param = m_draw00.GetParam();
    param->SetWidth(width);
    param->SetHeight(height);
    param->SetWord30(0);
    param->SetWord28(align_x);
    param->SetWord2c(align_y);
    m_kind58 = kind;
    m_has_text64 = 1;
    m_is_ready60 = 1;
    m_is_placed68 = 0;
}

void HudText::Init(const wchar_t* text, unsigned int kind, unsigned int align_x, unsigned int align_y, float width,
                   float height, int is_padded, unsigned int requested, unsigned int fallback) {
    if (m_draw00.HasSlot() || kind > kLastKind) return;
    if (text == nullptr) {
        m_has_text64 = 0;
        return;
    }
    std::wstring buffer(L"");
    if (is_padded) buffer += L" ";
    buffer += text;
    if (is_padded) buffer += L" ";
    Common::Message::TextParam* param = m_draw00.GetParam();
    param->SetWidth(width);
    param->SetHeight(height);
    param->SetWord30(0);
    param->SetWord28(align_x);
    param->SetWord2c(align_y);
    m_draw00.ConfigureText(kind, buffer.c_str(), requested, 0, fallback);
    m_kind58 = kind;
    m_has_text64 = 1;
    m_is_ready60 = 1;
    m_is_placed68 = 0;
}

void HudText::Release() {
    if (m_draw00.HasSlot()) {
        m_draw00.ReleaseSlot();
    }
}

void HudText::Draw(Eva::EmDrawContext* context) {
    if (!m_is_placed68 || !m_is_visible5c || !m_has_text64 || !m_draw00.HasSlot()) return;
    OggyManager* manager = sub_140790710();
    manager->BeginDraw(context->GetGeDevice());
    m_draw00.CallCb690(reinterpret_cast<std::uintptr_t>(context));
    manager->SetDevice(context->GetGeDevice());
}

int HudText::IsReady() {
    return m_draw00.HasSlot();
}

void HudText::SetAlign(unsigned int align_x, unsigned int align_y) {
    if (!m_draw00.HasSlot()) return;
    Common::Message::TextParam* param = m_draw00.GetParam();
    param->SetWord28(align_x);
    param->SetWord2c(align_y);
}

void HudText::SetHtmlText(const wchar_t* text, int is_padded) {
    if (!m_draw00.HasSlot()) return;
    if (text == nullptr) {
        m_has_text64 = 0;
        m_draw00.SetHtmlText(L"");
        return;
    }
    std::wstring buffer(L"");
    if (is_padded) buffer += L" ";
    buffer += text;
    if (is_padded) buffer += L" ";
    m_has_text64 = 1;
    m_draw00.SetHtmlText(buffer.c_str());
}

void HudText::SetText(const wchar_t* text, int is_padded) {
    if (!m_draw00.HasSlot()) return;
    if (text == nullptr) {
        m_has_text64 = 0;
        m_draw00.SetHtmlText(L"");
        return;
    }
    std::wstring buffer(L"");
    if (is_padded) buffer += L" ";
    buffer += text;
    if (is_padded) buffer += L" ";
    m_has_text64 = 1;
    m_draw00.CallCce80(reinterpret_cast<std::uintptr_t>(buffer.c_str()));
}

void HudText::PlaceHtml(const Sprite::Sprite* sprite, int index, const Eva::EmVector& position, float alpha,
                        const Eva::EmVector& scale, int is_animated) {
    if (!m_is_ready60 || !m_is_visible5c || !m_has_text64 || !m_draw00.HasSlot()) return;
    Eva::EmVector node_position(Eva::EmMathConst::vZero);
    Eva::EmColor node_color(Eva::EmMathConst::cOne);
    Eva::EmVector node_scale(Eva::EmMathConst::vOne);
    float limit = 0.0f;
    if (sprite != nullptr && index >= 0) {
        if (is_animated) {
            const float frame = sprite->GetFrameFloat();
            Sprite::sub_140365d00(&node_position, &node_color, &node_scale, nullptr, sprite, index, frame, frame, frame,
                                  0);
        }
        const Eva::IEmSpriteNode* node = static_cast<const Eva::IEmSpriteNode*>(sprite->GetNode(index));
        const Eva::IEmSpriteAction* action = node != nullptr ? node->GetActionConst() : nullptr;
        const Eva::EmSpritePolygon* polygon = action != nullptr ? action->GetPolygonConst() : nullptr;
        if (polygon != nullptr) {
            const Eva::EmSpriteVertex* vertices = polygon->GetVertices();
            float left = 32767.0f;
            float right = -32767.0f;
            for (unsigned char i = 0; i < 4; ++i) {
                const float x = vertices[i].x;
                if (left > x) {
                    left = x;
                } else if (right < x) {
                    right = x;
                }
            }
            limit = right - left;
        }
    }
    Common::Message::TextParam* param = m_draw00.GetParam();
    const float text_alpha = node_color.a * alpha;
    float scale_x = node_scale.x * scale.x;
    float scale_y = node_scale.y * scale.y;
    if (m_kind58 == 1) {
        scale_x *= 0.8f;
        scale_y *= 0.8f;
    }
    const float text_width = m_draw00.GetEntryFloat4c();
    if (limit > 0.0f && text_width * scale_x > limit) {
        scale_x = limit / text_width;
    }
    float x = node_position.x + position.x;
    float y = node_position.y + position.y;
    const float width = param->GetWidth();
    switch (param->GetWord28()) {
    case kAlignCenter:
        x += width * -0.5f;
        break;
    case kAlignEnd:
        x -= width;
        break;
    }
    const float height = param->GetHeight();
    switch (param->GetWord2c()) {
    case kAlignCenter:
        y += height * -0.5f;
        break;
    case kAlignEnd:
        y -= height;
        break;
    }
    param->SetFloat08(x);
    param->SetFloat0c(y);
    param->SetFloat1c(scale_x);
    param->SetFloat20(scale_y);
    param->SetFloat24(text_alpha);
    m_draw00.RefreshParameters();
    m_is_placed68 = 1;
}

void HudText::Place(const Sprite::Sprite* sprite, int index, const Eva::EmVector& position, float alpha,
                    const Eva::EmVector& scale, int is_animated) {
    if (!m_is_ready60 || !m_is_visible5c || !m_has_text64 || !m_draw00.HasSlot()) return;
    Eva::EmVector node_position(Eva::EmMathConst::vZero);
    Eva::EmColor node_color(Eva::EmMathConst::cOne);
    Eva::EmVector node_scale(Eva::EmMathConst::vOne);
    float limit = 0.0f;
    if (sprite != nullptr && index >= 0) {
        if (is_animated) {
            const float frame = sprite->GetFrameFloat();
            Sprite::sub_140365d00(&node_position, &node_color, &node_scale, nullptr, sprite, index, frame, frame, frame,
                                  0);
        }
        const Eva::IEmSpriteNode* node = static_cast<const Eva::IEmSpriteNode*>(sprite->GetNode(index));
        const Eva::IEmSpriteAction* action = node != nullptr ? node->GetActionConst() : nullptr;
        const Eva::EmSpritePolygon* polygon = action != nullptr ? action->GetPolygonConst() : nullptr;
        if (polygon != nullptr) {
            const Eva::EmSpriteVertex* vertices = polygon->GetVertices();
            float left = 32767.0f;
            float right = -32767.0f;
            for (unsigned char i = 0; i < 4; ++i) {
                const float x = vertices[i].x;
                if (left > x) {
                    left = x;
                } else if (right < x) {
                    right = x;
                }
            }
            limit = right - left;
        }
    }
    Common::Message::TextParam* param = m_draw00.GetParam();
    const float text_alpha = node_color.a * alpha;
    float scale_x = node_scale.x * scale.x;
    float scale_y = node_scale.y * scale.y;
    if (m_kind58 == 1) {
        scale_x *= 0.8f;
        scale_y *= 0.8f;
    }
    const float entry_scale = m_draw00.GetEntryFloat48();
    const float text_width = m_draw00.GetEntryFloat4c() * entry_scale;
    if (scale_x != 1.0f && entry_scale < 1.0f) {
        if (scale_x > 1.0f) {
            scale_x = 1.0f;
        } else if (scale_x > entry_scale) {
            scale_x = 1.0f;
        } else {
            scale_x /= entry_scale;
        }
    }
    if (limit > 0.0f && text_width * scale_x > limit) {
        scale_x = limit / text_width;
    }
    float x = node_position.x + position.x;
    float y = node_position.y + position.y;
    const float width = param->GetWidth();
    switch (param->GetWord28()) {
    case kAlignCenter:
        x += width * -0.5f;
        break;
    case kAlignEnd:
        x -= width;
        break;
    }
    const float height = param->GetHeight();
    switch (param->GetWord2c()) {
    case kAlignCenter:
        y += height * -0.5f;
        break;
    case kAlignEnd:
        y -= height;
        break;
    }
    param->SetFloat08(x);
    param->SetFloat0c(y);
    param->SetFloat1c(scale_x);
    param->SetFloat20(scale_y);
    param->SetFloat24(text_alpha);
    m_draw00.RefreshParameters();
    m_is_placed68 = 1;
}
}}}  // namespace XG::Game::Battle
