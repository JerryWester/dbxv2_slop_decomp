#include "Game/Battle/HudModel.h"

#include "Eva/EmDrawContext.h"
#include "Eva/EmMaterialContainer.h"
#include "Eva/EmObject.h"
#include "Eva/EmTextureContainer.h"

namespace XG {
namespace Game {
namespace Battle {

using Eva::EmMatrix;
using Eva::EmVector;

namespace {

// In the form of the exact QuatToMatrix of xgcore Eva/TransformMath.
inline void SetRotation(EmMatrix& m, const EmVector& q) {
    const float x2 = q.x * 2.0f;
    const float y2 = q.y * 2.0f;
    const float z2 = q.z * 2.0f;
    const float wx = q.w * x2;
    const float xx = q.x * x2;
    const float yy = q.y * y2;
    const float wy = y2 * q.w;
    const float wz = q.w * z2;
    const float xy = y2 * q.x;
    const float zz = z2 * q.z;
    const float xz = q.x * z2;
    const float yz = q.y * z2;
    m.r[3] = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);
    m.m[0][3] = 0.0f;
    m.m[1][3] = 0.0f;
    m.m[2][3] = 0.0f;
    m.m[0][0] = 1.0f - (yy + zz);
    m.m[0][1] = xy + wz;
    m.m[1][0] = xy - wz;
    m.m[0][2] = xz - wy;
    m.m[1][1] = 1.0f - (zz + xx);
    m.m[1][2] = yz + wx;
    m.m[2][2] = 1.0f - (yy + xx);
    m.m[2][0] = wy + xz;
    m.m[2][1] = yz - wx;
}

inline void Scale(EmMatrix& m, const EmVector& scale) {
    m.r[0] = _mm_mul_ps(m.r[0], scale.v);
    m.r[1] = _mm_mul_ps(m.r[1], scale.v);
    m.r[2] = _mm_mul_ps(m.r[2], scale.v);
    m.r[3] = _mm_mul_ps(m.r[3], scale.v);
}

inline void Translate(EmMatrix& m, const EmVector& way) {
    for (int i = 0; i < 4; ++i) {
        m.m[i][0] += m.m[i][3] * way.x;
        m.m[i][1] += m.m[i][3] * way.y;
        m.m[i][2] += m.m[i][3] * way.z;
    }
}

}  // namespace

HudModel::~HudModel() {}

void HudModel::Create() { ModelFiles::Create(); }

int HudModel::IsReady() const { return ModelFiles::IsReady(); }

void HudModel::Draw(Eva::EmDrawContext* context) {
    if (!(m_flags & FLAG_VISIBLE)) return;
    EmMatrix matrix;
    Battle::SetRotation(matrix, m_rotation);
    Scale(matrix, m_scale);
    Translate(matrix, m_position);
    Eva::EmObject* object = GetModel();
    if (object) object->SetBaseMatrix(matrix);
    ModelFiles::Draw(context);
}

void HudModel::SetFlags(unsigned int flags, int enable) {
    if (enable) {
        m_flags |= flags;
    } else {
        m_flags &= ~flags;
    }
}

void HudModel::SetRotation(const EmVector& rotation) { m_rotation = rotation; }

ModelFiles::~ModelFiles() {
    ReleaseCharacterFiles(&m_files);
    if (m_object) {
        m_object->Uninstantiate();
        m_object = nullptr;
    }
    if (m_materials) {
        m_materials->Uninstantiate();
        m_materials = nullptr;
    }
    if (m_textures) {
        m_textures->Uninstantiate();
        m_textures = nullptr;
    }
}

void ModelFiles::Create() {
    if (!m_object) {
        const void* data = GetLoadedCharacterFile(&m_files, FILE_OBJECT);
        if (data) {
            m_object =
                Eva::EmObject::Instantiate(nullptr, -1, nullptr, static_cast<const Eva::EMO_HEADER*>(data), 0, 1);
            ResetCharacterFile(&m_files, FILE_OBJECT);
        }
    }
    if (!m_textures) {
        const void* data = GetLoadedCharacterFile(&m_files, FILE_TEXTURES);
        if (data) {
            m_textures = Eva::EmTextureContainer::Instantiate(nullptr, -1, nullptr, static_cast<void*>(nullptr));
            m_textures->Create(data, 0, 0);
            ResetCharacterFile(&m_files, FILE_TEXTURES);
        }
    }
    if (!m_materials) {
        const void* data = GetLoadedCharacterFile(&m_files, FILE_MATERIALS);
        if (data) {
            const CharacterFileEntry* entry = GetCharacterFileEntry(&m_files, FILE_MATERIALS);
            m_materials = Eva::EmMaterialContainer::Instantiate(nullptr, -1, nullptr, nullptr);
            m_materials->Create(static_cast<const Eva::EMM_HEADER*>(data), entry->path);
            ResetCharacterFile(&m_files, FILE_MATERIALS);
            m_object->AssignMaterial(m_materials);
        }
    }
}

void ModelFiles::Draw(Eva::EmDrawContext* context) {
    if (!m_object) return;
    context->SetTextureContainer(m_textures);
    context->SetMaterialContainer(m_materials);
    context->SetTextureEnable(1);
    context->SetMaterialEnable(1);
    m_object->Draw(context, static_cast<Eva::EmObjectConfig::DrawMode>(0));
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
