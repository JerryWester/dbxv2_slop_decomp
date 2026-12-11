#include "Game/Menu/RoomSearchBg.h"
#include "Eva/EmDrawContext.h"
#include "Eva/EmSprite.h"
#include "Eva/EmTextureContainer.h"
#include "Eva/IEmSpriteBatch.h"
#include "Eva/IEmSpriteNode.h"
#include "Game/Battle/CharacterFileHandle.h"
#include "Game/Common/FileSystemAccess.h"
#include "Game/Common/FrameTiming.h"
#include "Job/Functor.h"
#include "XG/Heap.h"
#include "XG/Monitor.h"

namespace XG {
namespace Job {

inline Helper::~Helper() {
    Clear();
}

}  // namespace Job

namespace Game {
namespace Menu {

struct RoomJobManager;
extern RoomJobManager* g_141568168;  // dat_141568168
Job::QueuePrefix* sub_1402c8c40(RoomJobManager* manager, int index);

inline void RoomSearchBg::Release() {
    Destroy();
    if (m_emb28) {
        Common::ReleaseFile(m_emb28);
        m_emb28 = nullptr;
    }
    if (m_ems20) {
        Common::ReleaseFile(m_ems20);
        m_ems20 = nullptr;
    }
}

RoomSearchBg::RoomSearchBg()
    : m_ems20(nullptr), m_emb28(nullptr), m_textures30(nullptr), m_node38(nullptr), m_batch40(nullptr),
      m_monitor60(nullptr) {
    Release();
}

inline RoomSearchBg::~RoomSearchBg() {
    Release();
}

void RoomSearchBg::Create(int priority) {
    Destroy();
    m_textures30 = Eva::EmTextureContainer::Instantiate(nullptr, -1, nullptr, static_cast<void*>(nullptr));
    m_textures30->Create(m_emb28->GetData(), 0, 0);
    const Eva::EMS_HEADER* header = static_cast<const Eva::EMS_HEADER*>(m_ems20->GetData());
    m_node38 = Eva::IEmSpriteNode::Instantiate(nullptr, -1, nullptr, header, 0, m_textures30);
    m_batch40 = Eva::IEmSpriteBatch::Instantiate(nullptr, -1, nullptr, nullptr);
    m_batch40->SetNode(m_node38, -1, 0, 0.0f);
    m_priority48 = priority;
    m_monitor60 = XG_NEW Monitor(0);
    RegisterJob(sub_1402c8c40(g_141568168, 0x13), this, &RoomSearchBg::Update, nullptr);
    RegisterJob(sub_1402c8c40(g_141568168, 0x17), this, &RoomSearchBg::Draw, nullptr);
}

int RoomSearchBg::IsCreated() {
    return m_textures30 != nullptr;
}

void RoomSearchBg::Destroy() {
    Clear();
    if (m_batch40) {
        m_batch40->Uninstantiate();
        m_batch40 = nullptr;
    }
    if (m_node38) {
        m_node38->Uninstantiate();
        m_node38 = nullptr;
    }
    if (m_textures30) {
        m_textures30->Uninstantiate();
        m_textures30 = nullptr;
    }
    m_priority48 = 0;
    m_fade_in4c = 0;
    m_duration50 = 0.0f;
    m_time54 = 0.0f;
    m_visible58 = 0;
    if (m_monitor60) {
        delete m_monitor60;
        m_monitor60 = nullptr;
    }
}

void RoomSearchBg::FadeOut(float duration) {
    if (m_textures30) {
        MonitorLock lock(*m_monitor60);
        if (!(m_time54 >= m_duration50)) {
            float alpha = m_time54 / m_duration50;
            if (m_fade_in4c == 0) {
                alpha = 1.0f - alpha;
            }
            m_time54 = (1.0f - alpha) * duration;
        } else {
            m_time54 = 0.0f;
        }
        m_fade_in4c = 0;
        m_duration50 = duration;
    }
}

int RoomSearchBg::IsLoaded() {
    if (m_ems20 && m_ems20->IsLoaded() && m_emb28 && m_emb28->IsLoaded()) {
        return 1;
    }
    return 0;
}

void RoomSearchBg::Load() {
    Release();
    m_ems20 = Common::RequestFile("data/ui/sprite/SEARCHBG.ems", 0, 0x80);
    m_emb28 = Common::RequestFile("data/ui/sprite/SEARCHBG.emb", 0, 0x80);
}

int RoomSearchBg::IsFadeOutDone() {
    if (!m_textures30) {
        return 1;
    }
    MonitorLock lock(*m_monitor60);
    return m_fade_in4c == 0 && !(m_duration50 > m_time54);
}

int RoomSearchBg::IsFadingOut() {
    if (!m_textures30) {
        return 0;
    }
    MonitorLock lock(*m_monitor60);
    return m_fade_in4c == 0 && m_duration50 > m_time54;
}

int RoomSearchBg::IsFadeInDone() {
    if (!m_textures30) {
        return 0;
    }
    MonitorLock lock(*m_monitor60);
    return m_fade_in4c != 0 && !(m_duration50 > m_time54);
}

int RoomSearchBg::IsFadingIn() {
    if (!m_textures30) {
        return 0;
    }
    MonitorLock lock(*m_monitor60);
    return m_fade_in4c != 0 && m_duration50 > m_time54;
}

void RoomSearchBg::Draw(Job::HandlePrefix* job) {
    if (m_visible58) {
        Eva::EmDrawContext* context = Eva::EmDraw::GetInstance()->GetContext(job->GetContextId());
        Eva::EmGeDeviceContext* device = context->GetGeDeviceContext();
        device->PushPriority();
        device->SetPriorityScene(static_cast<Eva::EmPriorityScene>(3));
        device->SetPrioritySubScene(43);
        device->SetPriorityPass(static_cast<Eva::EmPriorityPass>(13));
        device->SetPriorityUser(m_priority48);
        device->ApplyPriority();
        device->SetCullMode(static_cast<Eva::EmCullMode>(0));
        m_batch40->Draw(context, -1, 0, 1);
        device->SetCullMode(static_cast<Eva::EmCullMode>(2));
        device->PopPriority();
    }
}

void RoomSearchBg::Update(Job::HandlePrefix*) {
    float alpha;
    {
        MonitorLock lock(*m_monitor60);
        if (m_fade_in4c) {
            alpha = 1.0f;
        } else {
            alpha = 0.0f;
        }
        if (m_duration50 > m_time54) {
            m_time54 += Common::GetFrameDelta();
            if (m_time54 >= m_duration50) {
                m_time54 = m_duration50;
            } else {
                alpha = m_time54 / m_duration50;
                if (m_fade_in4c == 0) {
                    alpha = 1.0f - alpha;
                }
            }
        }
    }
    if (alpha > 0.0f) {
        Eva::EmSpriteAccum accum;
        accum.SetColor(1.0f, 1.0f, 1.0f, alpha);
        Eva::EmSpriteAccum::Push(&accum);
        m_batch40->Update(-1, 0);
        Eva::EmSpriteAccum::Pop();
        m_visible58 = 1;
    } else {
        m_visible58 = 0;
    }
}

void RoomSearchBg::FadeIn(float duration) {
    if (m_textures30) {
        MonitorLock lock(*m_monitor60);
        if (!(m_time54 >= m_duration50)) {
            float alpha = m_time54 / m_duration50;
            if (m_fade_in4c == 0) {
                alpha = 1.0f - alpha;
            }
            m_time54 = alpha * duration;
        } else {
            m_time54 = 0.0f;
        }
        m_fade_in4c = 1;
        m_duration50 = duration;
    }
}

}  // namespace Menu
}  // namespace Game
}  // namespace XG
