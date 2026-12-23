#include "Game/Common/CharaGaze.h"
#include "Eva/EmMaterial.h"
#include "Eva/EmMaterialContainer.h"
#include "Eva/Model.h"
#include "Eva/Skeleton.h"
#include "Game/Common/Chara.h"

namespace XG {
namespace Game {
namespace Common {

static_assert(sizeof(CharaGaze) == 0x28, "size of the views in Actor.h and ILobbyChara.h");

namespace {

enum { EYE_NUM = 2, EYE_MATERIAL_NUM = 4, MODEL_FACE = 2 };

// Offsets of the picture for the left and the right eye.
const float s_gaze_u[CharaGaze::DIRECTION_NUM][EYE_NUM] = {
    {-0.15f, -0.04f}, {0.0f, 0.0f}, {0.04f, 0.15f},
    {-0.15f, -0.04f}, {0.0f, 0.0f}, {0.04f, 0.15f},
    {-0.15f, -0.04f}, {0.0f, 0.0f}, {0.04f, 0.15f},
};
const float s_gaze_v[CharaGaze::DIRECTION_NUM][EYE_NUM] = {
    {-0.03f, -0.0015f}, {-0.025f, -0.025f}, {-0.0015f, -0.03f},
    {0.0f, 0.0f}, {0.0f, 0.0f}, {0.0f, 0.0f},
    {0.07f, 0.08f}, {0.07f, 0.07f}, {0.08f, 0.07f},
};
const char* s_eye_materials[EYE_MATERIAL_NUM][EYE_NUM] = {
    {"eye_l", "eye_r"},
    {"eye_l_sub", "eye_r_sub"},
    {"eye_L_SS", "eye_R_SS"},
    {"eye_L_SS3", "eye_R_SS3"},
};

}  // namespace

void ApplyGaze(IChara* chara, const CharaGaze* gaze) {
    if (chara == nullptr) return;
    if (gaze->m_active00 <= 0) return;
    Eva::Skeleton* skeleton = chara->vf166();
    if (skeleton == nullptr) return;
    Eva::Model* model = skeleton->GetModel(MODEL_FACE);
    if (model == nullptr) return;
    Eva::EmMaterialContainer* materials = model->GetMaterial();
    if (materials == nullptr) return;
    // The end direction has no upper check in the original either.
    if (gaze->m_from08 < 0 || gaze->m_from08 >= CharaGaze::DIRECTION_NUM || gaze->m_to0c < 0) return;

    const Eva::EmVector scale = chara->vf170();
    float scale_u = 1.0f;
    float scale_v = 1.0f;
    if (scale.x > 0.0f) scale_u = scale.x * 1.25f;
    if (scale.y > 0.0f) scale_v = scale.y * (1.0f / 0.7f);

    for (int eye = 0; eye < EYE_NUM; ++eye) {
        float rate = 1.0f;
        const float from_u = gaze->m_from10 * s_gaze_u[gaze->m_from08][eye];
        const float from_v = gaze->m_from10 * s_gaze_v[gaze->m_from08][eye];
        const float to_u = gaze->m_to14 * s_gaze_u[gaze->m_to0c][eye];
        const float to_v = gaze->m_to14 * s_gaze_v[gaze->m_to0c][eye];
        if (gaze->m_time18 > 0.0f && gaze->m_frames1c > 0.0f) rate = 1.0f - gaze->m_time18 / gaze->m_frames1c;
        const float u = (from_u + (to_u - from_u) * rate) * scale_u;
        const float v = (from_v + (to_v - from_v) * rate) * scale_v;
        for (int i = 0; i < sizeof(s_eye_materials) / sizeof(s_eye_materials[0]); ++i) {
            const int index = materials->GetIndex(s_eye_materials[i][eye]);
            if (index >= 0) {
                if (Eva::EmMaterial* material = materials->GetMaterial(index)) {
                    material->SetParameter(static_cast<Eva::EmShaderParamId>(19), &u, 1);  // TexScrl0U
                    material->SetParameter(static_cast<Eva::EmShaderParamId>(20), &v, 1);  // TexScrl0V
                }
            }
        }
    }
}

void CharaGaze::Reset() {
    m_active00 = 0;
    m_unk04 = 0;
    m_from08 = 0;
    m_to0c = 0;
    m_from10 = 1.0f;
    m_to14 = 1.0f;
    m_time18 = 0.0f;
    m_frames1c = 0.0f;
    m_hold20 = 0.0f;
    m_elapsed24 = 0.0f;
}

int CharaGaze::IsActive() const { return m_active00 > 0; }

void CharaGaze::Advance(float seconds) {
    if (m_active00 <= 0) return;
    const float frames = seconds * 60.0f;
    m_time18 -= frames;
    if (m_time18 < 0.0f) m_time18 = 0.0f;
    m_elapsed24 += frames;
    if (m_elapsed24 >= m_hold20) m_active00 = 0;
}

}  // namespace Common
}  // namespace Game
}  // namespace XG
