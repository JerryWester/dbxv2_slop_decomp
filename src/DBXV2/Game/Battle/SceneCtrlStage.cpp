// XG::Game::Battle::SceneCtrlStage
#include "Game/Battle/SceneCtrlStage.h"
#include "Game/Common/FileSystemAccess.h"

namespace XG {
namespace Game {
namespace Battle {

// External battle/stage-render services (borrowed ABI views). GUESS: names.
struct StagePathEntry {
    const char* m_prefix00;
    const char* m_altName08;
    const char* m_name10;
    const char* m_unk18;
    const char* m_unk20;
};
static_assert(sizeof(StagePathEntry) == 0x28, "StagePathEntry size");

extern StagePathEntry g_140fa74b0[];

int sub_1402d6140(int stageId);
int sub_1402d6150(int stageId);

class BattleMgrStageView : public XG::Singleton<BattleMgrStageView> {
public:
    int IsTtlMode();  // 0x140156360
};

class StageSpmMgrView : public XG::Singleton<StageSpmMgrView> {
public:
    void RegisterSpm(const void* data, int slot);           // 0x1402d0780
    void ClearAll();                                        // 0x1402d09b0
    void ActivateSpm(int a, int b, int c);                  // 0x1402d1040
};

struct StagePathBuilder {
    std::string BuildPath(int stageId);  // 0x1402407e0
};

std::string StagePathBuilder::BuildPath(int stageId) {
    StagePathEntry* entry = &g_140fa74b0[stageId];
    std::string path(entry->m_prefix00);
    if (sub_1402d6140(stageId)) {
        path += entry->m_altName08;
    } else {
        path += entry->m_name10;
    }
    path += "/";
    if (sub_1402d6150(stageId)) {
        path += entry->m_altName08;
    } else {
        path += entry->m_name10;
    }
    path += ".spm";
    return path;
}

SceneCtrlStage::SceneCtrlStage()
    : m_stageFile08(nullptr), m_ttlFile10(nullptr), m_commonFile18(nullptr) {}

inline SceneCtrlStage::~SceneCtrlStage() {
    StageSpmMgrView::GetInstancePtr()->ClearAll();
    Common::ReleaseFile(m_stageFile08);
    m_stageFile08 = nullptr;
    Common::ReleaseFile(m_ttlFile10);
    m_ttlFile10 = nullptr;
    Common::ReleaseFile(m_commonFile18);
    m_commonFile18 = nullptr;
}

void SceneCtrlStage::Release() {
    StageSpmMgrView::GetInstancePtr()->ClearAll();
    Common::ReleaseFile(m_stageFile08);
    m_stageFile08 = nullptr;
    Common::ReleaseFile(m_ttlFile10);
    m_ttlFile10 = nullptr;
    Common::ReleaseFile(m_commonFile18);
    m_commonFile18 = nullptr;
}

int SceneCtrlStage::IsLoaded() {
    if (m_stageFile08 == nullptr) {
        return 0;
    }
    BattleMgrStageView* bm = BattleMgrStageView::GetInstancePtr();
    if (bm != nullptr && bm->IsTtlMode() && m_ttlFile10 == nullptr) {
        return 0;
    }
    if (m_commonFile18 == nullptr) {
        return 0;
    }
    BattleMgrStageView* bm2 = BattleMgrStageView::GetInstancePtr();
    if (bm2 != nullptr && bm2->IsTtlMode()) {
        if (!m_commonFile18->IsLoaded() || !m_ttlFile10->IsLoaded() || !m_stageFile08->IsLoaded()) {
            return 0;
        }
    } else {
        if (!m_commonFile18->IsLoaded() || !m_stageFile08->IsLoaded()) {
            return 0;
        }
    }
    return 1;
}

void SceneCtrlStage::Request(const int* stageId) {
    StagePathBuilder builder;
    std::string stagePath = builder.BuildPath(*stageId);
    m_stageFile08 = Common::RequestFile(stagePath.c_str(), 0, 0x80);

    BattleMgrStageView* bm = BattleMgrStageView::GetInstancePtr();
    if (bm != nullptr && bm->IsTtlMode()) {
        std::string ttlPath("data/stage/BFttl/BFttl.spm");
        m_ttlFile10 = Common::RequestFile(ttlPath.c_str(), 0, 0x80);
    }

    std::string commonPath("data/stage/Common/Common.spm");
    m_commonFile18 = Common::RequestFile(commonPath.c_str(), 0, 0x80);
}

void SceneCtrlStage::Setup() {
    if (m_commonFile18 != nullptr) {
        StageSpmMgrView* mgr = StageSpmMgrView::GetInstancePtr();
        mgr->RegisterSpm(m_commonFile18->GetData(), 1);
        mgr->ActivateSpm(0x105, -1, 0);
    }
    if (m_stageFile08 != nullptr) {
        StageSpmMgrView* mgr = StageSpmMgrView::GetInstancePtr();
        mgr->RegisterSpm(m_stageFile08->GetData(), 0);
        mgr->ActivateSpm(0, -1, 0);
    }
}

void SceneCtrlStage::SetupAlt() {
    BattleMgrStageView* bm = BattleMgrStageView::GetInstancePtr();
    if (bm != nullptr && bm->IsTtlMode()) {
        if (m_commonFile18 != nullptr) {
            StageSpmMgrView* mgr = StageSpmMgrView::GetInstancePtr();
            mgr->RegisterSpm(m_commonFile18->GetData(), 1);
            mgr->ActivateSpm(0x105, -1, 0);
        }
        if (m_ttlFile10 != nullptr) {
            StageSpmMgrView* mgr = StageSpmMgrView::GetInstancePtr();
            mgr->RegisterSpm(m_ttlFile10->GetData(), 0);
            mgr->ActivateSpm(0, -1, 0);
        }
    }
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
