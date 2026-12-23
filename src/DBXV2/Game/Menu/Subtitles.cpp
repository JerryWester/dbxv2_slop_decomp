#include "XG/Heap.h"
#include "Game/Menu/Subtitles.h"
#include <algorithm>
#include <string>
#include "Afx/IFramework.h"
#include "Eva/EmDrawContext.h"
#include "Eva/EmSprite.h"
#include "Eva/EmTextureContainer.h"
#include "Eva/IEmSpriteAction.h"
#include "Eva/IEmSpriteContainer.h"
#include "Eva/IEmSpriteNode.h"
#include "Game/Common/JobManager.h"
#include "Game/Sprite/Sprite.h"
#include "Job/Functor.h"

namespace XG {
namespace Job {
inline Helper::~Helper() {
    Clear();
}
}  // namespace Job

namespace Game {
namespace Menu {

// GUESS: a rectangle type with a constructor; the callers read it in place.
struct NodeRect {
    NodeRect() : left(0.0f), top(0.0f), right(0.0f), bottom(0.0f) {}
    float left, top, right, bottom;
};

namespace {
enum { kNodeBackground = 5, kNodeText = 7 };
}

// The rectangle around the four corners of a node.
NodeRect sub_14068f610(const Eva::IEmSpriteNode* node) {
    const Eva::EmSpritePolygon* polygon = node->GetActionConst()->GetPolygonConst();
    NodeRect rect;
    for (int i = 0; i < 4; ++i) {
        if (polygon->GetVertices()[i].x < rect.left) rect.left = polygon->GetVertices()[i].x;
        if (polygon->GetVertices()[i].x > rect.right) rect.right = polygon->GetVertices()[i].x;
        if (polygon->GetVertices()[i].y < rect.top) rect.top = polygon->GetVertices()[i].y;
        if (polygon->GetVertices()[i].y > rect.bottom) rect.bottom = polygon->GetVertices()[i].y;
    }
    return rect;
}

Subtitles::Subtitles() : m_files18(2), m_sprite38(nullptr), m_textures40(nullptr), m_container48(nullptr) {
    Battle::SetCharacterFile(&m_files18, 0, "data/ui/sprite/SUBTITLE.emb", 0, 0x80);
    Battle::SetCharacterFile(&m_files18, 1, "data/ui/sprite/SUBTITLE.ems", 0, 0x80);
}

Subtitles::~Subtitles() {
    Release();
}

void Subtitles::Load() {
    Battle::RequestCharacterFiles(&m_files18);
}

int Subtitles::IsLoaded() {
    return Battle::AreCharacterFilesReady(&m_files18);
}

void Subtitles::Release() {
    Clear();
    if (m_sprite38 != nullptr) {
        delete m_sprite38;
        m_sprite38 = nullptr;
    }
    if (m_container48 != nullptr) {
        m_container48->Uninstantiate();
        m_container48 = nullptr;
    }
    if (m_textures40 != nullptr) {
        m_textures40->Uninstantiate();
        m_textures40 = nullptr;
    }
}

void Subtitles::SetSettings(const SubtitlesSettings& settings) {
    m_settings50 = settings;
    m_rows60.clear();
}

void Subtitles::Create(const SubtitlesSettings& settings) {
    SetSettings(settings);
    const void* textures = Battle::GetLoadedCharacterFile(&m_files18, 0);
    m_textures40 = Eva::EmTextureContainer::Instantiate(nullptr, -1, nullptr, static_cast<void*>(nullptr));
    m_textures40->Create(textures, 3, 0);
    const void* sprites = Battle::GetLoadedCharacterFile(&m_files18, 1);
    m_container48 = Eva::IEmSpriteContainer::Instantiate(
        nullptr, -1, nullptr, static_cast<const Eva::EMS_HEADER*>(sprites), m_textures40);
    m_sprite38 = XG_NEW Sprite::Sprite();
    m_sprite38->Bind(m_container48, m_textures40);
    m_sprite38->SetPaused(1);
    RegisterJob(reinterpret_cast<Job::QueuePrefix*>(Common::JobManager::GetInstancePtr()->GetSection(2)), this,
                &Subtitles::UpdateJob, this);
    RegisterJob(reinterpret_cast<Job::QueuePrefix*>(Common::JobManager::GetInstancePtr()->GetSection(0x17)), this,
                &Subtitles::DrawJob, this);
}

void Subtitles::UpdateJob(Job::HandlePrefix* job) {
    Subtitles* target = static_cast<Subtitles*>(job->GetTarget());
    if (target != nullptr) target->Update();
}

void Subtitles::Update() {
    Timer* timer = Afx::IFramework::GetInstance()->vf20();
    for (Row& row : m_rows60) {
        row.m_time58 -= timer->GetElapsedTime();
    }
    auto end = std::remove_if(m_rows60.begin(), m_rows60.end(), [](const Row& row) { return row.m_time58 <= 0.0f; });
    m_rows60.erase(end, m_rows60.end());
}

void Subtitles::DrawJob(Job::HandlePrefix* job) {
    Subtitles* target = static_cast<Subtitles*>(job->GetTarget());
    if (target == nullptr) return;
    const unsigned int id = job->GetContextId();
    Eva::EmDrawContext* context = Eva::EmDraw::GetInstance()->GetContext(id);
    Eva::EmGeDeviceContext* device = context->GetGeDeviceContext();
    device->PushPriority();
    device->SetPriorityScene(static_cast<Eva::EmPriorityScene>(3));
    device->SetPrioritySubScene(43);
    device->SetPriorityPass(static_cast<Eva::EmPriorityPass>(13));
    device->SetPriorityUser(0xfffff);
    device->ApplyPriority();
    device->SetCullMode(static_cast<Eva::EmCullMode>(0));
    target->Draw(context);
    device->PopPriority();
    device->SetCullMode(static_cast<Eva::EmCullMode>(2));
}

void Subtitles::Draw(Eva::EmDrawContext* context) {
    if (m_sprite38 == nullptr) return;
    for (std::size_t i = 0; i < m_rows60.size(); ++i) {
        Eva::EMS_ACTION_TRANS row_place;
        static_cast<const Eva::IEmSpriteNode*>(m_sprite38->GetNode(static_cast<int>(i)))->GetActionConst()->GetTrans(&row_place);
        if (m_settings50.background != 0) {
            m_sprite38->DrawSimple(m_settings50.background == 1 ? kNodeBackground : kNodeBackground + 1, -1.0f,
                                   &row_place.translate.x, 1.0f, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f, context, -1.0f, -1.0f, -1.0f,
                                   nullptr, 0);
        }
        const Eva::IEmSpriteNode* node = static_cast<const Eva::IEmSpriteNode*>(
            m_sprite38->GetNode(m_settings50.is_large ? kNodeText + 1 : kNodeText));
        Common::Message::TextParam* param = m_rows60[i].m_draw00.GetParam();
        const NodeRect rect = sub_14068f610(node);
        const float height = rect.bottom - rect.top;
        param->SetWidth(rect.right - rect.left);
        param->SetHeight(height);
        Eva::EMS_ACTION_TRANS text_place;
        Eva::EMS_ACTION_MOTION motion;
        node->GetActionConst()->GetMotion(&motion);
        param->SetFloat1c(motion.scale_x);
        param->SetFloat20(motion.scale_y);
        node->GetActionConst()->GetTrans(&text_place);
        const float x = text_place.translate.x + row_place.translate.x;
        const float y = text_place.translate.y + row_place.translate.y - height * 0.5f;
        param->SetFloat08(x);
        param->SetFloat0c(y);
        m_rows60[i].m_draw00.RefreshParameters();
        m_rows60[i].m_draw00.CallCb690(reinterpret_cast<std::uintptr_t>(context));
    }
}

void Subtitles::Add(const std::wstring& name, const std::wstring& text) {
    if (m_sprite38 == nullptr) return;
    std::vector<std::wstring> rows = Split(name, text);
    if (rows.size() > kMaxRows) rows.resize(kMaxRows);
    const int count = static_cast<int>(rows.size() + m_rows60.size() - kMaxRows);
    for (int i = 0; i < count; ++i) {
        m_rows60.pop_back();
    }
    for (const std::wstring& row : rows) {
        m_rows60.emplace_front(m_settings50.time);
        Common::Message::TextDraw& draw = m_rows60.front().m_draw00;
        draw.ConfigureTextSlot(1, row.c_str(), 0, 0, 0, 0, 0);
        draw.GetParam()->SetWord28(0);
    }
}

// Breaks the text where a row is full. Every row starts with the name.
std::vector<std::wstring> Subtitles::Split(const std::wstring& name, const std::wstring& text) {
    std::vector<std::wstring> rows;
    const Eva::IEmSpriteNode* node = static_cast<const Eva::IEmSpriteNode*>(
        m_sprite38->GetNode(m_settings50.is_large ? kNodeText + 1 : kNodeText));
    Eva::EMS_ACTION_MOTION motion;
    node->GetActionConst()->GetMotion(&motion);
    const NodeRect rect = sub_14068f610(node);
    const float width = (rect.right - rect.left) / motion.scale_x;
    Common::Message::TextDraw draw;
    draw.ConfigureTextSlot(1, L"", 0, 0, 0, 0, 0);
    std::wstring row = name + L':';
    for (std::size_t i = 0; i < text.size();) {
        row += text[i];
        draw.SetHtmlText(row.c_str());
        if (draw.GetEntryFloat4c() >= width) {
            row.pop_back();
            row.insert(name.size(), L"</font>");
            row.insert(0, L"<font color='#FFE372'>");
            rows.push_back(row);
            row = name + L':';
        } else {
            ++i;
        }
    }
    if (row.size() > name.size() + 1) {
        row.insert(name.size(), L"</font>");
        row.insert(0, L"<font color='#FFE372'>");
        rows.push_back(row);
    }
    return rows;
}

}  // namespace Menu
}  // namespace Game
}  // namespace XG
