#include "Game/Common/CmnDemoStage.h"
#include <string.h>
#include "Game/Battle/SceneCtrl.h"
#include "Game/Common/JobManager.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Common {

void ReleaseMap(int handle, int unk);  // 0x140348520 GUESS name

CmnDemoStage::CmnDemoStage()
    : m_stage(-1),
      m_unk24(0),
      m_unk28(nullptr),
      m_map(nullptr),
      m_stage_map(nullptr),
      m_state(STATE_NONE),
      m_files(4),
      m_unk1f0(nullptr),
      m_collision(nullptr) {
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

// Drops the stage. In state 2 the map is left alone.
void CmnDemoStage::Release() {
    if (m_collision != nullptr) m_collision->Clear();
    if (m_state != STATE_2 && m_stage_map != nullptr) {
        m_stage_map->Release();
        if (m_stage_map != nullptr) {
            delete m_stage_map;
            m_stage_map = nullptr;
        }
    }
    m_stage = -1;
    m_unk24 = 0;
    m_unk28 = nullptr;
    m_state = STATE_NONE;
    Battle::SceneCtrl::GetInstancePtr()->Update();
    if (m_map != nullptr) {
        ReleaseMap(m_map->m_handle, 0);
        m_map = nullptr;
    }
    if (m_collision != nullptr) {
        m_collision->Clear();
        m_collision->Destroy();
        m_collision = nullptr;
    }
    Battle::ReleaseCharacterFiles(&m_files);
    ReleaseSettings();
}

void* CmnDemoStage::GetUnknown4CF0() { return m_stage_map != nullptr ? m_stage_map->m_unk70 : nullptr; }

void* CmnDemoStage::GetUnknown4D10() { return m_unk28; }

const void* CmnDemoStage::GetCameraSettings() const { return m_settings.m_camera; }

}  // namespace Common
}  // namespace Game
}  // namespace XG
