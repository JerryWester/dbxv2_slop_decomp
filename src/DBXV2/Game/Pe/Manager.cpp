#include "Game/Pe/Manager.h"

#include "Game/Common/FrameTiming.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Pe {

Manager::Manager() : m_resource(nullptr), m_runtime(nullptr), m_queue0(nullptr), m_queue1(nullptr), m_queue2(nullptr), m_active(1), m_unk34(0) {}

void Manager::Apply() {
    if (m_runtime != nullptr) {
        m_runtime->Apply();
    }
}

void Manager::Stop(Vfx::IVfxOwner* owner) {
    if (m_runtime != nullptr) {
        m_runtime->Stop(owner);
    }
}

void Manager::Reset() {
    if (m_runtime != nullptr) {
        m_runtime->Reset();
    }
}

void Manager::DestroyRuntime() {
    if (m_runtime != nullptr) {
        delete m_runtime;
        m_runtime = nullptr;
    }
}

void Manager::sub_14079c350(Vfx::IVfxOwner* owner) {
    if (m_runtime != nullptr) {
        m_runtime->sub_14079ccf0(owner);
    }
}

void Manager::Detach(Vfx::IVfxOwner* owner) {
    if (m_runtime != nullptr) {
        m_runtime->Detach(owner);
    }
}

int Manager::IsLoaded() const { return m_resource != nullptr ? m_resource->IsLoaded() : 1; }

void Manager::Load() {
    Release();
    m_resource = new (nullptr, -1, nullptr) Resource;
    if (m_resource != nullptr) {
        m_resource->Load();
    }
}

void Manager::Release() {
    if (m_runtime != nullptr) {
        delete m_runtime;
        m_runtime = nullptr;
    }
    delete m_resource;
    m_resource = nullptr;
}

void Manager::RegisterJobs(Job::QueuePrefix* queue0, Job::QueuePrefix* queue1, Job::QueuePrefix* queue2) {
    if (m_runtime != nullptr) {
        m_runtime->RegisterJobs(queue0, queue1, queue2);
    }
    m_queue0 = queue0;
    m_queue1 = queue1;
    m_queue2 = queue2;
}

void Manager::SetActive(int active) {
    if (m_runtime != nullptr) {
        m_runtime->SetActive(active);
    }
    m_active = active;
}

void Manager::CreateRuntime() {
    if (m_resource != nullptr && m_queue0 != nullptr && m_queue1 != nullptr && m_queue2 != nullptr) {
        DestroyRuntime();
        m_runtime = new (nullptr, -1, nullptr) Runtime(m_resource);
        m_runtime->RegisterJobs(m_queue0, m_queue1, m_queue2);
    }
}

// Nothing new starts while time stands still.
void Manager::Play(const EffectParam& param) {
    if (Common::GetFrameDeltaScale() >= 0.1f && m_runtime != nullptr) {
        EffectParam copy;
        copy.id = param.id;
        copy.owner = param.owner;
        copy.bone = param.bone;
        copy.position = param.position;
        copy.value30 = param.value30;
        copy.screen = param.screen;
        copy.value3c = param.value3c;
        m_runtime->Play(copy);
    }
}

void Manager::sub_14079c5f0() {
    if (m_runtime != nullptr) {
        m_runtime->sub_14079d1d0();
    }
}

}  // namespace Pe
}  // namespace Game
}  // namespace XG
