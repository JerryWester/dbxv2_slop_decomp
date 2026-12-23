#include "Game/Common/FileManager.h"
#include "XG/Heap.h"
#include "XG/HeapManager.h"

namespace XG { namespace Game { namespace Common {

void FileManager::CreateInstance() {
    if (s_instance != nullptr) {
        delete s_instance;
        s_instance = nullptr;
    }
    s_instance = XG_NEW FileManager();
}

void FileManager::DestroyInstance() {
    if (s_instance != nullptr) {
        delete s_instance;
        s_instance = nullptr;
    }
}

FileManager* FileManager::GetInstance() {
    return s_instance;
}

void FileManager::StartStep74() {
    m_unknown74 = 0;
    SetProc(nullptr);
    m_unknown74 = 1;
    SetProc(nullptr);
}

void FileManager::Start() {
    Clear();
    m_paths.Clear();
    m_paths.Setup();
    SetProc(&FileManager::StateBinding);
    m_binder.Initialize(&m_paths);
    m_started = 1;
    m_binding = 1;
    m_bound = 0;
    m_unknown6c = 0;
    m_unknown70 = 0;
    m_unknown74 = 0;
}

void FileManager::StartStep70() {
    m_unknown70 = 0;
    SetProc(nullptr);
    m_unknown70 = 1;
    SetProc(nullptr);
}

void FileManager::StateBound(int) {
    m_binding = 0;
    m_bound = 1;
    SetProc(nullptr);
}

void FileManager::StateBinding(int) {
    if (GetCount() == 0) {
        m_binder.Start(0);
        SetState(0);
    }
    m_binder.Update();
    if (!m_binder.IsRunning()) {
        SetProc(&FileManager::StateBound);
    }
}

void FileManager::Update() {
    if (m_bound || m_binding) {
        Exec(0);
    }
}

}}}  // namespace XG::Game::Common
