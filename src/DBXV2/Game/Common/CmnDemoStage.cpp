#include "Game/Common/CmnDemoStage.h"
#include <string.h>
#include <string>
#include "Eva/EmCamera.h"
#include "Game/Battle/SceneCtrl.h"
#include "Game/Common/JobManager.h"
#include "Game/Common/SceneShaderParam.h"
#include "XG/Heap.h"
#include "XG/HavokWorld.h"
#include "XG/MapObject.h"
#include "XG/MapWorld.h"

// The material of the physics library, as in Demo/Stage.cpp.
struct hkBaseObject {
    virtual ~hkBaseObject();  // 0x140ab7dd0
};
struct hkReferencedObject : hkBaseObject {
    virtual ~hkReferencedObject() {}
    unsigned __int64 m_memSizeAndFlags08;
};
struct hkStringPtr {
    ~hkStringPtr();  // 0x140ab94f0
    const char* m_text;
};
struct hknpMaterial : hkReferencedObject {
    hknpMaterial();  // 0x140ca6ec0
    hkStringPtr m_name10;
    unsigned __int64 m_flags18;
    unsigned char m_type20;
    unsigned char unk21;
    unsigned short m_dynamicFriction22;  // half of a float
    unsigned short m_staticFriction24;
    unsigned short m_restitution26;
    // Not an array: cl would place it with the buffers it guards.
    unsigned __int64 unk28, unk30, unk38, unk40, unk48, unk50, unk58;
};

namespace XG {
// Only what the physics library is asked for here; GUESS: names.
struct StageWorldInfo {
    StageWorldInfo();   // 0x140ca9150
    ~StageWorldInfo();  // 0x140ca93a0

    unsigned char unknown00[0xb8];
    float m_unknownb8;
    unsigned char unknownbc[0x44];
};
HavokWorld* sub_140303820(StageWorldInfo* info, float size, int arg3, int arg4, int arg5, int arg6);
struct StagePhysics {
    HavokMaterialId AddMaterial(const char* name, const hknpMaterial& material);  // 0x140302c80
};

namespace Game {
namespace Common {

extern StageMap* g_1415827e8;          // the stage of a battle, null outside

// The names of a stage, see Battle/SceneCtrlStage.cpp.
struct StagePathEntry {
    const char* m_prefix00;
    const char* m_altName08;
    const char* m_name10;
    const char* m_unk18;
    const char* m_unk20;
};
extern StagePathEntry g_140fa74b0[];
int sub_1402d6140(int stage);

CmnDemoStage::CmnDemoStage()
    : m_stage(-1),
      m_unk24(0),
      m_world(nullptr),
      m_map(nullptr),
      m_stage_map(nullptr),
      m_state(STATE_NONE),
      m_files(FILE_NUM),
      m_load_job(nullptr),
      m_physics(nullptr) {
    memset(&m_settings, 0, sizeof(m_settings));
}

void CmnDemoStage::Func4A20() {
    if (m_stage_map != nullptr) m_stage_map->Func66F00();
}

Job::HandlePrefix* CmnDemoStage::RegisterJob(int section, JobCallback callback, void* owner) {
    return RegisterJobImpl(reinterpret_cast<Job::QueuePrefix*>(JobManager::GetInstancePtr()->GetSection(section)), this,
                           callback, owner);
}

void CmnDemoStage::Func4B30(Eva::EmDrawContext* context, Job::HandlePrefix* job) {
    if (m_stage_map != nullptr) m_stage_map->Func67F60(context, job);
}

void CmnDemoStage::Func4B50(Eva::EmDrawContext* context) {
    if (m_stage_map != nullptr) m_stage_map->Func68090(context);
}

void CmnDemoStage::Func4B70(Eva::EmDrawContext* context) {
    if (m_stage_map != nullptr) m_stage_map->Func680C0(context);
}

void CmnDemoStage::Func4B90(Eva::EmDrawContext* context) {
    if (m_stage_map != nullptr) m_stage_map->Func681C0(context);
}

void CmnDemoStage::Func4BB0(Eva::EmDrawContext* context) {
    if (m_stage_map != nullptr) m_stage_map->Func68450(context);
}

void CmnDemoStage::Func4BD0(Eva::EmDrawContext* context) {
    if (m_stage_map != nullptr) m_stage_map->Func684B0(context);
}

// Drops the stage. The map of a battle is left alone.
void CmnDemoStage::Release() {
    if (m_physics != nullptr) m_physics->ProcessCommands();
    if (m_state != STATE_BATTLE && m_stage_map != nullptr) {
        m_stage_map->Release();
        if (m_stage_map != nullptr) {
            delete m_stage_map;
            m_stage_map = nullptr;
        }
    }
    m_stage = -1;
    m_unk24 = 0;
    m_world = nullptr;
    m_state = STATE_NONE;
    Battle::SceneCtrl::GetInstancePtr()->Update();
    if (m_map != nullptr) {
        XG::MapWorld::Destroy(m_map->m_index, 0);
        m_map = nullptr;
    }
    if (m_physics != nullptr) {
        m_physics->ProcessCommands();
        m_physics->RemoveReference();
        m_physics = nullptr;
    }
    Battle::ReleaseCharacterFiles(&m_files);
    CancelLoadJob();
}

void* CmnDemoStage::GetUnknown4CF0() { return m_stage_map != nullptr ? m_stage_map->m_unk70 : nullptr; }

XG::MapWorld* CmnDemoStage::GetWorld() { return m_world; }

const void* CmnDemoStage::GetCameraSettings() const { return &m_settings.m_camera; }

void CmnDemoStage::Load(int stage) {
    m_unk24 = 0;
    Release();
    if (g_1415827e8 != nullptr) {
        m_state = STATE_BATTLE;
        m_world = static_cast<int>(g_141587a58.size()) <= 0 ? nullptr : g_141587a58[0];
        m_stage = g_1415827e8->m_stage;
    } else {
        m_stage = stage;
        m_stage_map = new (nullptr, -1, nullptr) StageMap(m_stage);
        if (!Battle::SceneCtrl::GetInstancePtr()->IsStageLoaded()) {
            Battle::SceneCtrl::GetInstancePtr()->Update();
            Battle::SceneCtrl::GetInstancePtr()->ReleaseStage();
            int id = stage;
            Battle::SceneCtrl::GetInstancePtr()->RequestStage(&id);
        }
        if (m_physics == nullptr) {
            StageWorldInfo info;
            info.m_unknownb8 = 0.1f;
            m_physics = sub_140303820(&info, 1200.0f, 1, 1, 1, 0);
            if (m_physics != nullptr) {
                hknpMaterial material;
                material.m_flags18 = 1;
                material.m_type20 = 0;
                material.m_dynamicFriction22 = 0x3f00;
                material.m_staticFriction24 = 0x3f00;
                material.m_restitution26 = 0;
                reinterpret_cast<StagePhysics*>(m_physics)->AddMaterial("CommonChara", material);
            }
        }
    }

    const StagePathEntry& names = g_140fa74b0[m_stage];
    Battle::SetCharacterFile(&m_files, FILE_1, "data/stage/template.map", 1, 0x80);
    {
        std::string path(names.m_prefix00);
        path += names.m_altName08;
        path += "_EVE.map";
        Battle::SetCharacterFile(&m_files, FILE_EVENT, path.c_str(), 1, 0x80);
    }
    if (m_state == STATE_NONE) {
        std::string path(names.m_prefix00);
        if (!sub_1402d6140(m_stage)) {
            path += names.m_name10;
        } else {
            path += names.m_altName08;
        }
        path += "/";
        path += names.m_unk18;
        path += ".spm";
        Battle::SetCharacterFile(&m_files, FILE_SPM, path.c_str(), 1, 0x80);
        SceneShaderParam::GetInstancePtr()->Clear();
    }
    Battle::RequestCharacterFiles(&m_files);
    CancelLoadJob();
    m_load_job = RegisterJob(10, &CmnDemoStage::sub_1402b5600, nullptr);
}

// Takes the first nine objects out of the stage, in a battle only the gates.
// GUESS: what flag 0x20000000 of an object does.
void CmnDemoStage::HideGates() {
    if (m_stage_map != nullptr) {
        for (unsigned int i = 0; i < 9; ++i) {
            XG::MapObject* object = m_stage_map->Func69890(i);
            if (object != nullptr) {
                object->ClearFlag10000(0);
                object->SetFlag20000000(0);
            }
        }
    }
    StageMap* battle = g_1415827e8;
    if (battle != nullptr) {
        XG::MapWorld* world = static_cast<int>(g_141587a58.size()) > 0 ? g_141587a58[0] : nullptr;
        if (world != nullptr) {
            for (unsigned int i = 0; i < 9; ++i) {
                XG::MapObject* object = battle->Func699C0()->GetObject(i);
                if (object != nullptr) {
                    std::string name(object->m_name.c_str());
                    if (name.find("GATE_to_") != std::string::npos) object->SetFlag20000000(0);
                }
            }
        }
    }
}

void CmnDemoStage::Func53D0(Job::HandlePrefix* job) {
    if (m_stage_map != nullptr) m_stage_map->Func6A030(job);
}

void CmnDemoStage::SetupCamera(Eva::EmCamera* camera) {
    camera->SetNearClip(m_settings.m_camera.m_near);
    camera->SetFarClip(m_settings.m_camera.m_far);
    camera->SetFovY(m_settings.m_camera.m_fov);
}

void CmnDemoStage::CancelLoadJob() {
    if (m_load_job != nullptr) {
        Job::HandlePrefix* job = m_load_job;
        job->Detach();
        m_jobs.remove(job);
        m_load_job = nullptr;
    }
}

}  // namespace Common
}  // namespace Game
}  // namespace XG
