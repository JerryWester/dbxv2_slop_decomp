#include "XG/OggyRotate3D.h"
#include <math.h>
#include "Afx/IFramework.h"
#include "Eva/EmCanvas.h"
#include "Eva/EmDrawContext.h"
#include "Eva/EmMatrixMath.h"
#include "GE/Device.h"
#include "GE/DrawUtil.h"
#include "GE/ShaderUtil.h"
#include "RenderPass/OrthoMatrix.h"
#include "XG/COggyPlayer.h"
#include "XG/Heap.h"
#include "XG/IkMath.h"
#include "XG/OggyManager.h"

namespace XG {
namespace Game { namespace Battle {
void SetRotationAxis(Eva::EmMatrix* out, const Eva::EmVector* axis, float s, float c);  // 0x140096ce0
}}

extern OggyManager* g_14158ddd8;  // the manager

OggyManager* sub_140790710() {
    if (g_14158ddd8 == nullptr) g_14158ddd8 = new (nullptr, -1, nullptr) COggyManager;
    return g_14158ddd8;
}

int sub_140790760() { return g_14158ddd8 != nullptr; }

// matrix = matrix * translation
void TranslateMatrix(Eva::EmMatrix* matrix, float x, float y, float z);  // 0x1407917d0

static __forceinline float Max(float a, float b) { return a > b ? a : b; }

static __forceinline void SetIdentity(Eva::EmMatrix& matrix) {
    const Eva::EmMatrix& identity = Eva::EmMathConst::mIdentity;
    matrix.Row(0) = identity.Row(0);
    matrix.Row(1) = identity.Row(1);
    matrix.Row(2) = identity.Row(2);
    matrix.Row(3) = identity.Row(3);
}

// matrix = matrix * scaling
static __forceinline void ScaleMatrix(Eva::EmMatrix& matrix, float x, float y, float z) {
    const Eva::EmVector scale(x, y, z, 1.0f);
    for (int i = 0; i < 4; ++i) matrix.r[i] = _mm_mul_ps(matrix.r[i], scale.v);
}

static __forceinline void SetRotation(Eva::EmMatrix& matrix, const Eva::EmVector& axis, float angle) {
    const float s = sinf(angle);
    const float c = cosf(angle);
    Game::Battle::SetRotationAxis(&matrix, &axis, s, c);
}

static __forceinline void SetPerspective(Eva::EmMatrix& matrix, float width, float height, float znear, float zfar) {
    SetIdentity(matrix);
    matrix.m[0][0] = 2.0f * znear / width;
    matrix.m[1][1] = 2.0f * znear / height;
    const float depth = 1.0f / (zfar - znear);
    matrix.m[2][2] = zfar * depth;
    matrix.m[2][3] = 1.0f;
    matrix.m[3][2] = -(zfar * znear * depth);
    matrix.m[3][3] = 0.0f;
}

OggyRotate3D::OggyRotate3D()
    : m_position_x(0.0f), m_position_y(0.0f), m_center_x(0.0f), m_center_y(0.0f), m_angle(0.0f), m_eye_x(0.0f),
      m_eye_y(0.0f) {
    m_axis.Set(0.0f, 1.0f, 0.0f, 1.0f);
    m_normal = m_axis;
    m_fov = 0.5235988f;
    m_changed = 1;
    m_width = 640;
    m_height = 360;
    m_screen_width = 640;
    m_screen_height = 360;
    SetIdentity(m_matrix);
}

inline OggyRotate3D::~OggyRotate3D() {}

void OggyRotate3D::Update(unsigned int width, unsigned int height) {
    if (m_fov <= 0.0f || m_fov >= 180.0f) return;  // the game compares radians with 180
    const Afx::ScreenInfo* screen = Afx::IFramework::GetInstance()->DoGetScreenInfo(0);
    if (!m_changed && width == m_width && height == m_height && screen->screen_width == m_screen_width &&
        screen->screen_height == m_screen_height) {
        return;
    }

    const float w = static_cast<float>(width);
    const float h = static_cast<float>(height);
    const float screen_width = static_cast<float>(screen->screen_width);
    const float screen_height = static_cast<float>(screen->screen_height);
    SetIdentity(m_matrix);
    TranslateMatrix(&m_matrix, m_position_x, m_position_y, 0.0f);

    // Turn it around the center; y points down in the movie.
    TranslateMatrix(&m_matrix, -m_center_x, -m_center_y, 0.0f);
    ScaleMatrix(m_matrix, 1.0f, -1.0f, 1.0f);
    {
        Eva::EmMatrix rotation;
        SetRotation(rotation, m_normal, m_angle);
        Game::Battle::PostMultiplyMatrix(&m_matrix, &rotation);
    }
    ScaleMatrix(m_matrix, 1.0f, -1.0f, 1.0f);
    TranslateMatrix(&m_matrix, m_center_x, m_center_y, 0.0f);

    // In the distance where the movie fills the view.
    const float distance = Max(h * 0.5f / tanf(m_fov * 0.5f), 2.0f);
    const float znear = Max(distance - w, 1.0f);
    const float ratio = znear / distance;
    TranslateMatrix(&m_matrix, -m_eye_x, -m_eye_y, distance);
    ScaleMatrix(m_matrix, 1.0f, -1.0f, 1.0f);
    {
        Eva::EmMatrix projection;
        SetPerspective(projection, ratio * w, ratio * h, znear, distance + w);
        Game::Battle::PostMultiplyMatrix(&m_matrix, &projection);
    }
    TranslateMatrix(&m_matrix, (m_eye_x - w * 0.5f) * (2.0f / w), (h * 0.5f - m_eye_y) * (2.0f / h), 0.0f);
    TranslateMatrix(&m_matrix, -1.0f / screen_width, 1.0f / screen_height, 0.0f);
    Eva::TransposeDirect(m_matrix, m_matrix);

    m_changed = 0;
    m_width = width;
    m_height = height;
    m_screen_width = screen->screen_width;
    m_screen_height = screen->screen_height;
}

void OggyRotate3D::Update(OggyPlayer* player) { Update(player->GetStageWidth(), player->GetStageHeight()); }

void ClearOggyCanvas(Eva::EmDrawContext* context, OggyPlayer* player, Eva::EmCanvas* canvas, const OggyRect* rect,
                     Color color) {
    if (rect->x >= rect->width || rect->y >= rect->height) return;
    Eva::EmGeDeviceContext* ge_context = context->GetGeDeviceContext();
    GE::DeviceWin32Dx11* device = context->GetGeDevice();
    const Afx::ScreenInfo* screen = Afx::IFramework::GetInstance()->DoGetScreenInfo(0);
    const float scale_x = static_cast<float>(screen->viewport_width) /
                          static_cast<float>(static_cast<unsigned int>(player->GetStageWidth()));
    const float scale_y = static_cast<float>(screen->viewport_height) /
                          static_cast<float>(static_cast<unsigned int>(player->GetStageHeight()));
    const float left = static_cast<float>(rect->x) * scale_x;
    const float top = static_cast<float>(rect->y) * scale_y;
    const float right = static_cast<float>(rect->width) * scale_x;
    const float bottom = static_cast<float>(rect->height) * scale_y;

    canvas->SetRenderTarget(context, 0);
    ge_context->ApplyRenderTarget();
    device->SetViewport(0, 0, screen->viewport_width, screen->viewport_height, 0.0f, 1.0f);
    GE::ShaderUtil::SetShader(*device, 0);
    GE::Blend blend = {0x01220122};
    device->SetBlendState(0, blend);
    {
        Eva::EmMatrix transform;
        RenderPass::SetOrthoOffCenterLH(transform, 0.0f, static_cast<float>(screen->viewport_width),
                                        static_cast<float>(screen->viewport_height), 0.0f, 0.0f, 1.0f);
        _MM_TRANSPOSE4_PS(transform.r[0], transform.r[1], transform.r[2], transform.r[3]);
        device->SetVertexShaderConstantFloat(0, &transform.m[0][0], 4);
    }
    __m128 area = _mm_set_ps(bottom, right, top, left);
    GE::DrawUtil::DrawFillRect2D(*device, reinterpret_cast<const Vector4&>(area), color, 0.0f);
    device->SetViewport(screen->viewport_x, screen->viewport_y, screen->viewport_width, screen->viewport_height, 0.0f,
                        1.0f);
}

// A corner of the canvas on the screen.
struct OggyCanvasVertex {
    float x;
    float y;
    float z;
    float u;
    float v;
};

void DrawOggyCanvas(Eva::EmDrawContext* context, OggyPlayer* player, Eva::EmCanvas* canvas, const OggyRect* rect,
                    OggyRotate3D* rotate) {
    if (rect->x >= rect->width || rect->y >= rect->height) return;
    Eva::EmGeDeviceContext* ge_context = context->GetGeDeviceContext();
    GE::DeviceWin32Dx11* device = context->GetGeDevice();
    const Afx::ScreenInfo* screen = Afx::IFramework::GetInstance()->DoGetScreenInfo(0);
    const float client_width = static_cast<float>(screen->client_width);
    const float client_height = static_cast<float>(screen->client_height);
    const float viewport_width = static_cast<float>(screen->viewport_width);
    const float viewport_height = static_cast<float>(screen->viewport_height);
    const float scale_x =
        viewport_width / (static_cast<float>(static_cast<unsigned int>(player->GetStageWidth())) * client_width);
    const float scale_y =
        viewport_height / (static_cast<float>(static_cast<unsigned int>(player->GetStageHeight())) * client_height);
    const float left = static_cast<float>(rect->x) * scale_x;
    const float top = static_cast<float>(rect->y) * scale_y;
    const float right = static_cast<float>(rect->width) * scale_x;
    const float bottom = static_cast<float>(rect->height) * scale_y;

    device->ResetSurface(0);
    device->SetViewport(screen->viewport_x, screen->viewport_y, screen->viewport_width, screen->viewport_height, 0.0f,
                        1.0f);
    GE::ShaderUtil::SetShader(*device, 1);
    device->SetRawTexture(0, canvas->GetTextureBuffer());
    player->BindSampler(device, 0);
    GE::Blend blend = {0x06250625};
    device->SetBlendState(0, blend);
    ge_context->SetZBufferState(0, 0);
    ge_context->SetCullMode(static_cast<Eva::EmCullMode>(0));
    ge_context->SetAlphaTestState(1);
    ge_context->SetAlphaTestFunc(static_cast<Eva::EmCmpType>(5), 0);
    ge_context->ApplyAlphaTestState();
    ge_context->ApplyAlphaTestFunc();
    rotate->Update(player->GetStageWidth(), player->GetStageHeight());
    ge_context->SetVertexShaderConstantF(0, &rotate->GetMatrix().m[0][0], 4);

    OggyCanvasVertex* v = static_cast<OggyCanvasVertex*>(device->AllocCommandBuffer(sizeof(OggyCanvasVertex) * 4, 0x10));
    v[0].x = v[2].x = static_cast<float>(rect->x);
    v[1].x = v[3].x = static_cast<float>(rect->width);
    v[0].y = v[1].y = static_cast<float>(rect->y);
    v[2].y = v[3].y = static_cast<float>(rect->height);
    v[0].z = v[1].z = v[2].z = v[3].z = 0.0f;
    v[0].u = v[2].u = left;
    v[1].u = v[3].u = right;
    v[0].v = v[1].v = top;
    v[2].v = v[3].v = bottom;
    device->DrawDirect(static_cast<GE::PrimitiveType>(5), 2, 0, v, sizeof(OggyCanvasVertex));

    ge_context->SetZBufferState(1, 1);
    ge_context->SetZTestFunc(static_cast<Eva::EmCmpType>(4));
    ge_context->SetCullMode(static_cast<Eva::EmCullMode>(2));
    GE::Blend no_blend = {0x01220122};
    ge_context->SetBlendState(0, no_blend);
    ge_context->SetAlphaTestState(0);
    ge_context->SetAlphaTestFunc(static_cast<Eva::EmCmpType>(8), 0);
}

// The game has this both expanded and as a function.
static __forceinline void DrawToCanvas(Eva::EmDrawContext* context, OggyPlayer* player, Eva::EmCanvas* canvas,
                                       const OggyRect* rect) {
    if (rect->x >= rect->width || rect->y >= rect->height) return;
    sub_140790710()->BeginDraw(context->GetGeDevice());
    player->DrawRegion(context, nullptr, nullptr, canvas->GetTargetBuffer(), nullptr, 0, 0, rect);
    sub_140790710()->SetDevice(context->GetGeDevice());
}

void DrawOggyRotated(Eva::EmDrawContext* context, OggyPlayer* player, Eva::EmCanvas* canvas, const OggyRect* rect,
                     Color color, OggyRotate3D* rotate) {
    ClearOggyCanvas(context, player, canvas, rect, color);
    DrawToCanvas(context, player, canvas, rect);
    DrawOggyCanvas(context, player, canvas, rect, rotate);
}

void DrawOggyToCanvas(Eva::EmDrawContext* context, OggyPlayer* player, Eva::EmCanvas* canvas, const OggyRect* rect) {
    DrawToCanvas(context, player, canvas, rect);
}

void OggyRotate3D::SetEye(float x, float y) {
    if (x != m_eye_x || y != m_eye_y) {
        m_eye_x = x;
        m_eye_y = y;
        m_changed = 1;
    }
}

void OggyRotate3D::SetFov(float fov) {
    if (fov != m_fov) {
        m_fov = fov;
        m_changed = 1;
    }
}

void OggyRotate3D::SetAngle(float angle) {
    if (angle != m_angle) {
        m_angle = angle;
        m_changed = 1;
    }
}

void OggyRotate3D::SetAxis(float x, float y, float z) {
    const Eva::EmVector axis(x, y, z, 1.0f);
    if (axis.x != m_axis.x || axis.y != m_axis.y || axis.z != m_axis.z || axis.w != m_axis.w) {
        m_axis = axis;
        m_normal = axis;
        Normalize(m_normal);
        m_changed = 1;
    }
}

void OggyRotate3D::SetCenter(float x, float y) {
    if (x != m_center_x || y != m_center_y) {
        m_center_x = x;
        m_center_y = y;
        m_changed = 1;
    }
}

void OggyRotate3D::SetPosition(float x, float y) {
    if (x != m_position_x || y != m_position_y) {
        m_position_x = x;
        m_position_y = y;
        m_changed = 1;
    }
}

void TranslateMatrix(Eva::EmMatrix* matrix, float x, float y, float z) {
    for (int i = 0; i < 4; ++i) {
        matrix->m[i][0] += matrix->m[i][3] * x;
        matrix->m[i][1] += matrix->m[i][3] * y;
        matrix->m[i][2] += matrix->m[i][3] * z;
    }
}

}  // namespace XG
