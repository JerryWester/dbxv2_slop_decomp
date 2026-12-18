// XG::Game::Battle::SceneCtrl
#include "Game/Battle/SceneCtrl.h"
#include "Game/Battle/SceneCtrlStage.h"

namespace XG {
namespace Game {
namespace Battle {

SceneCtrl::SceneCtrl() : m_initialized08(0), m_objs10(nullptr) {}

void SceneCtrl::Finalize() {
    if (m_initialized08 != 0) {
        SceneCtrlStage::GetInstancePtr()->Release();
        SingletonObjList* objs = m_objs10;
        if (objs != nullptr) {
            for (int i = static_cast<int>(objs->size()) - 1; i >= 0; --i) {
                SingletonObjBase* item = objs->at(i);
                if (item != nullptr) {
                    delete item;
                    objs->at(i) = nullptr;
                }
            }
            delete objs;
            m_objs10 = nullptr;
        }
        m_initialized08 = 0;
    }
}

void SceneCtrl::Initialize() {
    if (m_initialized08 == 0) {
        Finalize();
        SingletonObjList* objs = new (nullptr, -1, nullptr) SingletonObjList(8);
        m_objs10 = objs;
        objs->push_back(
            new (nullptr, -1, nullptr) SingletonObj<SceneCtrlStage>(
                new (nullptr, -1, nullptr) SceneCtrlStage()));
        SceneCtrlStage::GetInstancePtr()->Initialize();
        m_initialized08 = 1;
    }
}

int SceneCtrl::IsStageLoaded() {
    return SceneCtrlStage::GetInstancePtr()->IsLoaded() != 0;
}

void SceneCtrl::RequestStage(const int* stageId) {
    SceneCtrlStage::GetInstancePtr()->Request(stageId);
}

void SceneCtrl::ReleaseStage() {
    SceneCtrlStage::GetInstancePtr()->Release();
}

int SceneCtrl::SetupStage() {
    SceneCtrlStage::GetInstancePtr()->Setup();
    return 1;
}

void SceneCtrl::Update() {
    if (m_initialized08 != 0) {
        SceneCtrlStage::GetInstancePtr()->Update();
    }
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
