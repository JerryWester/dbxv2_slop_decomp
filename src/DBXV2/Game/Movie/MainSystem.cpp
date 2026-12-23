#include "XG/Heap.h"

#include <cmath>
#include <cstring>

#include "Game/Movie/MainSystem.h"

#include "Afx/IFramework.h"
#include "Eva/EmDrawContext.h"
#include "Eva/EmDrawUtil.h"
#include "Eva/EmSampler.h"
#include "Eva/IEmThread.h"
#include "GE/Device.h"
#include "GE/Resource.h"
#include "Game/Common/FileSystemAccess.h"
#include "Game/Common/IFileSystem.h"
#include "Game/Common/SubSceneProcedureManager.h"
#include "RenderPass/RenderPass.h"

namespace std {
extern template basic_string<char>& basic_string<char>::operator=(const char*);  // 0x1402ff400
}

namespace XG {
namespace GE {
XGCORE_API ErrorCode CreateTexture2D(const TextureCreationDesc& desc, Texture2D** texture, const char* name);
}

namespace Game {
namespace Movie {

// Values the library fills in. Only the fields used here are named, from their
// use; the sizes are those of the stack buffers.
struct MovieInfo {
    unsigned char unk00[0x1c];
    unsigned int width;       // +0x1c
    unsigned int height;      // +0x20
    unsigned int frameRate;   // +0x24, times 1000
    unsigned char unk28[8];
    unsigned int frameCount;  // +0x30
    unsigned char unk34[0x324];
    int alphaCount;           // +0x358
    unsigned char unk35c[0x44];
};

struct FrameInfo {
    struct Plane {
        const void* data;
        unsigned char unk08[0x10];
    };

    unsigned int number;             // +0x00
    unsigned int numberInFile;       // +0x04
    int width;                       // +0x08
    int height;                      // +0x0c
    unsigned char unk10[8];
    unsigned int frameRate;          // +0x18, times 1000
    unsigned char unk1c[0xc];
    unsigned long long time;         // +0x28
    unsigned char unk30[8];
    unsigned long long timeUnit;     // +0x38
    unsigned char unk40[8];
    Plane planes[2];                 // +0x48
    unsigned char unk78[0x68];
};

struct PlaneBuffer {
    void* data;
    int size;
    int pitch;
};

struct FrameBuffer {
    PlaneBuffer planes[4];
};

// The movie library, by address. GUESS: what they do, from the order of the
// calls and the use of the results.
extern "C" {
void sub_140a1fbe0(void* (*allocate)(void*, unsigned int), void (*free)(void*, void*), void* context);
void sub_140a1feb0(void* config, void* work, int workSize);   // sets the library up
void sub_140a1f480();                                         // closes it
void sub_140a1f3f0();                                         // lets it run once
void sub_140a1fc30();                                         // GUESS: vertical sync
void* sub_140a222f0(void* work, int workSize);                // creates a player
void sub_140a22a80(void* player);                             // destroys it
void sub_140a24800(void* player, int value);
void sub_140a249b0(void* player, float value);
int sub_140a24470(void* player);                              // whether it is paused
void sub_140a24510(void* player, int pause);
void sub_140a244b0(void* player, int loop);
void sub_140a24ac0(void* player);                             // stops
int sub_140a24270(void* player);                              // its status
void sub_140a24770(void* player, void* binder, const char* path);
void sub_140a229f0(void* player);                             // reads the header
int sub_140a233d0(void* player, MovieInfo* info);             // 1 if there is one
void sub_140a24580(void* player);                             // prepares
void sub_140a24a10(void* player);                             // starts
int sub_140a24620(void* player, FrameInfo* info);             // locks a frame, 1 if there is one
int sub_140a24380(void* player, FrameInfo* info);
void sub_140a221d0(void* player, FrameInfo* info, FrameBuffer* target);  // copies the frame
void sub_140a22d40(void* player, FrameInfo* info);            // unlocks it
}

extern int g_allocated_size;  // 0x141585294, bytes in use by the library

namespace {

enum LibraryStatus {
    STATUS_STOP = 0,
    STATUS_WAIT_PREPARE = 2,
    STATUS_READY = 4,
    STATUS_PLAY_END = 6,
    STATUS_ERROR = 7
};

enum {
    CLOSING_NONE = -1,
    CLOSING_REQUESTED = 0,
    CLOSING_WAIT = 2
};

const unsigned int kOpaqueBlend = 0x1220122;

}  // namespace

MainSystem::Player::Player() : m_handle(nullptr) {
    Reset();
}

inline void MainSystem::Player::Reset() {
    if (m_handle != nullptr) {
        sub_140a22a80(m_handle);
        m_handle = nullptr;
    }
    m_index = -1;
    m_handle = nullptr;
    m_status = STATUS_STOP;
    m_state = STATE_IDLE;
    m_path.clear();
    m_isHeld = 0;
    m_isFirstFrame = 0;
    m_isActive = 0;
    m_hasError = 0;
    m_frameNumber = 0;
    m_frameNumberInFile = 0;
    m_frameCount = 0;
    m_time = 0;
    m_frameSeconds = 0.0;
    m_frameRate = 0.0;
}

inline MainSystem::Player* MainSystem::GetPlayer(int player) {
    const int index = player < 0 ? m_current : player;
    if (index < 0 || static_cast<unsigned int>(index) >= PLAYER_NUM) return nullptr;
    return &m_players[index];
}

inline const MainSystem::Player* MainSystem::GetPlayer(int player) const {
    const int index = player < 0 ? m_current : player;
    if (index < 0 || static_cast<unsigned int>(index) >= PLAYER_NUM) return nullptr;
    return &m_players[index];
}

inline void MainSystem::StopPlayer(int player) {
    Player* target = GetPlayer(player);
    if (target != nullptr && target->m_isActive) {
        sub_140a24ac0(target->m_handle);
        target->m_state = STATE_STOPPING;
    }
}

inline void MainSystem::sub_1403001a0(int player) {
    if (player >= 0) {
        StopPlayer(player);
    } else {
        for (unsigned int i = 0; i < PLAYER_NUM; ++i) StopPlayer(i);
    }
}

inline int MainSystem::AreAllStopped() const {
    int result = 1;
    for (int i = 0; i < PLAYER_NUM; ++i) {
        const int status = m_players[i].m_status;
        if (status != STATUS_STOP && status != STATUS_PLAY_END) result = 0;
    }
    return result;
}

// The game has the code of Finalize here a second time. Finalize itself is a
// function of its own, so it cannot have been an inline function.
inline MainSystem::~MainSystem() {
    if (m_isInitialized) {
        sub_1403001a0(-1);
        for (;;) {
            int isStopped = 1;
            for (int i = 0; i < PLAYER_NUM; ++i) {
                const int status = m_players[i].m_status;
                if (status != STATUS_STOP && status != STATUS_PLAY_END) isStopped = 0;
            }
            if (isStopped) break;
            sub_140a1f3f0();
            UpdatePlayers();
            Eva::IEmThread::Sleep(10);
        }
        Eva::EmSamplerMemoryPool* samplers = Eva::EmSamplerMemoryPool::GetInstance();
        if (samplers != nullptr) samplers->SafeRemove(m_sampler);
        for (int i = 0; i < PLAYER_NUM; ++i) {
            sub_140a22a80(m_players[i].m_handle);
            m_players[i].m_handle = nullptr;
        }
        sub_140a1f480();
        for (int i = 0; i < BUFFER_NUM; ++i) ReleaseBuffer(&m_buffers[i]);
        m_hasAlpha = 0;
        m_isInterleaved = 0;
        m_isUpdateWanted = 0;
        m_isFrameWanted = 0;
        m_isInitialized = 0;
        m_closing = CLOSING_NONE;
    }
}

MainSystem::MainSystem()
    : m_isInitialized(0),
      m_current(0),
      m_bufferIndex(0),
      m_sampler(0xffffffff),
      m_hasAlpha(0),
      m_isInterleaved(0),
      m_hasTextures(0),
      m_clearColor(0),
      m_isUpdateWanted(0),
      m_isFrameWanted(0) {
    memset(m_buffers, 0, sizeof(m_buffers));
    m_closing = CLOSING_NONE;
}

void MainSystem::sub_1402ff680() {
    if (m_isInitialized && m_closing == CLOSING_NONE) m_isUpdateWanted = 1;
}

void MainSystem::Finalize() {
    if (!m_isInitialized) return;
    sub_1403001a0(-1);
    for (;;) {
        int isStopped = 1;
        for (int i = 0; i < PLAYER_NUM; ++i) {
            const int status = m_players[i].m_status;
            if (status != STATUS_STOP && status != STATUS_PLAY_END) isStopped = 0;
        }
        if (isStopped) break;
        sub_140a1f3f0();
        UpdatePlayers();
        Eva::IEmThread::Sleep(10);
    }
    Eva::EmSamplerMemoryPool* samplers = Eva::EmSamplerMemoryPool::GetInstance();
    if (samplers != nullptr) samplers->SafeRemove(m_sampler);
    for (int i = 0; i < PLAYER_NUM; ++i) {
        sub_140a22a80(m_players[i].m_handle);
        m_players[i].m_handle = nullptr;
    }
    sub_140a1f480();
    for (int i = 0; i < BUFFER_NUM; ++i) ReleaseBuffer(&m_buffers[i]);
    m_hasAlpha = 0;
    m_isInterleaved = 0;
    m_isUpdateWanted = 0;
    m_isFrameWanted = 0;
    m_isInitialized = 0;
    m_closing = CLOSING_NONE;
}

double MainSystem::GetFrameSeconds() const {
    const Player* player = GetPlayer(-1);
    return player != nullptr ? player->m_frameSeconds : 0.0;
}

unsigned int MainSystem::GetFrameNumber() const {
    const Player* player = GetPlayer(-1);
    return player != nullptr ? player->m_frameNumber : 0;
}

unsigned int MainSystem::GetFrameNumberInFile() const {
    const Player* player = GetPlayer(-1);
    return player != nullptr ? player->m_frameNumberInFile : 0;
}

double MainSystem::GetFrameRate() const {
    const Player* player = GetPlayer(-1);
    return player != nullptr ? player->m_frameRate : 0.0;
}

unsigned int MainSystem::GetFrameCount() const {
    const Player* player = GetPlayer(-1);
    return player != nullptr ? player->m_frameCount : 0;
}

int MainSystem::IsAtEnd() const {
    const Player* player = &m_players[m_current];
    if (player != nullptr && player->m_status == STATUS_PLAY_END) return 1;
    return 0;
}

int MainSystem::sub_1402ff920() {
    if (m_closing != CLOSING_NONE) return -3;
    if (!m_isInitialized) {
        sub_140a1fbe0(&Allocate, &Free, nullptr);
        sub_140a1feb0(nullptr, nullptr, 0);
        for (unsigned int i = 0; i < PLAYER_NUM; ++i) {
            m_players[i].Reset();
            m_players[i].m_index = i;
            m_players[i].m_handle = sub_140a222f0(nullptr, 0);
            sub_140a24800(m_players[i].m_handle, 3);
            sub_140a249b0(m_players[i].m_handle, 1.0f);
        }
        m_current = 0;
        Common::SubSceneProcedureManager::GetInstancePtr()->Set(0x11, &SetupSubScene);
        Eva::EmSamplerMemoryPool* samplers = Eva::EmSamplerMemoryPool::GetInstance();
        if (samplers != nullptr) {
            GE::SamplerCreationDesc desc;
            desc.address_u = 1;
            desc.address_v = 1;
            desc.filter_min = 2;
            desc.filter_mag = 2;
            desc.filter_mip = 2;
            m_sampler = samplers->CreateAddSampler(desc);
        }
        m_clearColor = 0;
        m_isUpdateWanted = 0;
        m_isFrameWanted = 0;
        m_isInitialized = 1;
    }
    return 0;
}

int MainSystem::IsPaused(int player) {
    Player* target = GetPlayer(player);
    if (target != nullptr && target->m_isActive) return sub_140a24470(target->m_handle);
    return 0;
}

int MainSystem::sub_1402ffb50(int player) {
    Player* target = GetPlayer(player);
    if (target != nullptr && target->m_isHeld) {
        if (target->m_hasError || target->m_status == STATUS_READY) return 1;
    }
    return 0;
}

int MainSystem::HasError(int player) {
    if (sub_1402ffb50(player) && GetPlayer(player)->m_hasError) return 1;
    return 0;
}

int MainSystem::sub_1402ffc10(int player) {
    Player* target = GetPlayer(player);
    if (target != nullptr && !target->m_isActive) return 1;
    return 0;
}

void MainSystem::Update() {
    if (m_closing != CLOSING_NONE) {
        switch (m_closing) {
        case CLOSING_REQUESTED:
            if (m_isInitialized) {
                sub_1403001a0(-1);
                m_closing = CLOSING_WAIT;
            } else {
                m_closing = CLOSING_NONE;
            }
            break;
        case CLOSING_WAIT:
            if (AreAllStopped()) {
                for (int i = 0; i < PLAYER_NUM; ++i) {
                    sub_140a22a80(m_players[i].m_handle);
                    m_players[i].m_handle = nullptr;
                }
                sub_140a1f480();
                for (int i = 0; i < BUFFER_NUM; ++i) ReleaseBuffer(&m_buffers[i]);
                m_hasAlpha = 0;
                m_isInterleaved = 0;
                m_isUpdateWanted = 0;
                m_isFrameWanted = 0;
                m_isInitialized = 0;
                m_closing = CLOSING_NONE;
            } else {
                sub_140a1f3f0();
                UpdatePlayers();
            }
            break;
        }
    }
    int isIdle = !m_isInitialized;
    if (m_closing != CLOSING_NONE) isIdle = 1;
    const Player* player = GetPlayer(-1);
    if (player != nullptr && player->m_isActive) isIdle = 0;
    if (isIdle) {
        m_isUpdateWanted = 0;
        m_isFrameWanted = 0;
        return;
    }
    if (m_isUpdateWanted) {
        sub_140a1fc30();
        sub_140a1f3f0();
        UpdatePlayers();
        m_isUpdateWanted = 0;
    }
    if (m_isFrameWanted) {
        TakeFrame(1);
        m_isFrameWanted = 0;
    }
}

void MainSystem::sub_1402ffe40(int pause, int player) {
    Player* target = GetPlayer(player);
    if (target != nullptr && target->m_isActive) sub_140a24510(target->m_handle, pause);
}

void MainSystem::sub_1402ffe80(int player) {
    Player* target = GetPlayer(player);
    if (target != nullptr) {
        target->m_isHeld = 0;
        m_current = target->m_index < 0 ? 0 : target->m_index;
    }
}

void MainSystem::Play(const char* path) {
    Player* target = GetPlayer(-1);
    if (target != nullptr) {
        if (target->m_isActive) sub_1403001a0(-1);
        target->m_state = STATE_REQUESTED;
        target->m_path = path;
        target->m_isActive = 1;
        target->m_hasError = 0;
        target->m_isHeld = 0;
    }
}

void MainSystem::sub_1402fffa0(const char* path, int player) {
    Player* target = GetPlayer(player);
    if (target != nullptr) {
        if (target->m_isActive) sub_1403001a0(player);
        target->m_state = STATE_REQUESTED;
        target->m_path = path;
        target->m_isActive = 1;
        target->m_hasError = 0;
        target->m_isHeld = 1;
    }
}

void MainSystem::Draw(Eva::EmDrawContext* context) {
    if (!m_isInitialized || m_closing != CLOSING_NONE) return;
    const Player* player = GetPlayer(-1);
    if (player != nullptr && player->m_isActive) DrawFullScreen(context);
}

void MainSystem::Draw(Eva::EmDrawContext* context, float screenWidth, float screenHeight, float width, float height,
                      float x, float y) {
    if (!m_isInitialized || m_closing != CLOSING_NONE) return;
    const Player* player = GetPlayer(-1);
    if (player != nullptr && player->m_isActive) {
        DrawFlags flags = {};
        DrawRectangle(context, screenWidth, screenHeight, width, height, x, y, flags);
    }
}

void MainSystem::Draw(Eva::EmDrawContext* context, float screenWidth, float screenHeight, float width, float height,
                      float x, float y, const DrawFlags& flags) {
    if (!m_isInitialized || m_closing != CLOSING_NONE) return;
    const Player* player = GetPlayer(-1);
    if (player != nullptr && player->m_isActive) {
        DrawRectangle(context, screenWidth, screenHeight, width, height, x, y, flags);
    }
}

void MainSystem::sub_140300140() {
    if (m_isInitialized && m_closing == CLOSING_NONE) m_closing = CLOSING_REQUESTED;
}

void MainSystem::SetLoop(int loop, int player) {
    if (!m_isInitialized) return;
    Player* target = GetPlayer(player);
    if (target != nullptr && target->m_handle != nullptr) sub_140a244b0(target->m_handle, loop);
}

void MainSystem::sub_140300250() {
    if (m_isInitialized && m_closing == CLOSING_NONE) m_isFrameWanted = 1;
}

void MainSystem::ClearBuffer(Buffer* buffer) {
    if (!m_hasTextures) return;
    GE::TextureMapIndex index;
    GE::TextureMap map;
    if (m_isInterleaved) {
        buffer->y->Map(index, map);
        memset(map.data, 0x10, buffer->y->GetHeight() * map.pitch);
        buffer->y->Unmap(index);
        buffer->u->Map(index, map);
        memset(map.data, 0x80, buffer->u->GetHeight() * map.pitch);
        buffer->u->Unmap(index);
    } else {
        buffer->y->Map(index, map);
        memset(map.data, 0x10, buffer->y->GetHeight() * map.pitch);
        buffer->y->Unmap(index);
        buffer->u->Map(index, map);
        memset(map.data, 0x80, buffer->u->GetHeight() * map.pitch);
        buffer->u->Unmap(index);
        buffer->v->Map(index, map);
        memset(map.data, 0x80, buffer->v->GetHeight() * map.pitch);
        buffer->v->Unmap(index);
        if (m_hasAlpha) {
            buffer->alpha->Map(index, map);
            memset(map.data, 0xff, buffer->alpha->GetHeight() * map.pitch);
            buffer->alpha->Unmap(index);
        }
    }
}

// The size of each block is kept in front of it.
void* MainSystem::Allocate(void* context, unsigned int size) {
    size += sizeof(int);
    int* memory = reinterpret_cast<int*>(XG_NEW char[size]);
    if (memory == nullptr) return nullptr;
    g_allocated_size += size;
    *memory = size;
    return memory + 1;
}

void MainSystem::Free(void* context, void* memory) {
    if (memory == nullptr) return;
    int* block = static_cast<int*>(memory) - 1;
    const int size = *block;
    delete[] reinterpret_cast<char*>(block);
    g_allocated_size -= size;
}

void MainSystem::ReleaseBuffer(Buffer* buffer) {
    if (buffer->y != nullptr) {
        buffer->y->ReleaseResource();
        buffer->y->Release();
        buffer->y = nullptr;
    }
    if (buffer->u != nullptr) {
        buffer->u->ReleaseResource();
        buffer->u->Release();
        buffer->u = nullptr;
    }
    if (buffer->v != nullptr) {
        buffer->v->ReleaseResource();
        buffer->v->Release();
        buffer->v = nullptr;
    }
    if (m_hasAlpha && buffer->alpha != nullptr) {
        buffer->alpha->ReleaseResource();
        buffer->alpha->Release();
        buffer->alpha = nullptr;
    }
    m_hasTextures = 0;
}

void MainSystem::DrawFullScreen(Eva::EmDrawContext* drawContext) {
    const Player* player = GetPlayer(-1);
    if (player == nullptr || player->m_state != STATE_PLAYING || player->m_hasError) return;
    Afx::IFramework* framework = Afx::IFramework::GetInstance();
    Eva::EmDrawContext* context = Eva::EmDraw::GetInstance()->GetContext(0);
    Eva::EmGeDeviceContext* device = context->GetGeDeviceContext();
    if (drawContext != nullptr) {
        context = drawContext;
        device = drawContext->GetGeDeviceContext();
    }
    const int screenWidth = framework->GetScreenWidth();
    const int screenHeight = framework->GetScreenHeight();
    device->PushPriority();
    device->SetPriorityScene(static_cast<Eva::EmPriorityScene>(3));
    device->SetPrioritySubScene(0x32);
    device->SetPriorityPass(static_cast<Eva::EmPriorityPass>(0xd));
    device->SetPriorityUser(0);
    device->ApplyPriority();
    const int viewportWidth = framework->GetViewportWidth();
    const int viewportHeight = framework->GetViewportHeight();
    const float width = static_cast<float>(screenWidth);
    const float height = static_cast<float>(screenHeight);
    const int aspect = framework->vf27(0);
    float left;
    float right;
    float top;
    float bottom;
    if (aspect == 2) {
        // the whole screen
        left = 0.0f;
        right = width;
        top = 0.0f;
        bottom = height;
    } else if (aspect == 1) {
        left = 0.0f;
        right = width;
        top = height * 0.125f;
        bottom = height * 0.875f;
    } else if (aspect == 3) {
        left = 0.0f;
        right = width;
        top = height * 0.05f;
        bottom = height * 0.95f;
    } else if (viewportHeight * 16 >= viewportWidth * 9) {
        left = 0.0f;
        right = width;
        top = (height - width * 0.5625f) * 0.5f;
        bottom = height - top;
    } else {
        left = (width - height * 1.7778f) * 0.5f;
        right = width - left;
        top = 0.0f;
        bottom = height;
    }
    DrawFlags flags = {};
    DrawRectangle(context, width, height, std::fabs(left - right), std::fabs(top - bottom), 0.0f, 0.0f, flags);
    device->PopPriority();
    device->ApplyPriority();
}

void MainSystem::DrawRectangle(Eva::EmDrawContext* context, float screenWidth, float screenHeight, float width,
                               float height, float x, float y, const DrawFlags& flags) {
    const Player* player = GetPlayer(-1);
    if (player == nullptr || player->m_state != STATE_PLAYING || player->m_hasError) return;
    const GE::ShaderStage pixelShader = static_cast<GE::ShaderStage>(4);
    Eva::EmGeDeviceContext* device = context->GetGeDeviceContext();
    Eva::EmSamplerMemoryPool* samplers = Eva::EmSamplerMemoryPool::GetInstance();
    if (samplers != nullptr) {
        if (m_isInterleaved) {
            samplers->SetSampler(context, pixelShader, 0, m_sampler);
            samplers->SetSampler(context, pixelShader, 1, m_sampler);
            if (flags.alpha && !flags.keepAlphaSampler) samplers->SetSampler(context, pixelShader, 3, m_sampler);
        } else {
            samplers->SetSampler(context, pixelShader, 0, m_sampler);
            samplers->SetSampler(context, pixelShader, 1, m_sampler);
            samplers->SetSampler(context, pixelShader, 2, m_sampler);
            if ((flags.alpha || m_hasAlpha) && !flags.keepAlphaSampler) {
                samplers->SetSampler(context, pixelShader, 3, m_sampler);
            }
        }
    }
    device->SetZBufferState(0, 0);
    device->SetCullMode(static_cast<Eva::EmCullMode>(0));
    GE::Blend blend = {kOpaqueBlend};
    GE::DeviceWin32Dx11* target = device->GetGeDevice();
    int technique = -1;
    if (m_isInterleaved) {
        if (flags.alpha) {
            technique = RenderPass::GetTechIndex(static_cast<RenderPass::RenderTechniqueId>(0xbe));
        } else if (!m_hasAlpha) {
            technique = RenderPass::GetTechIndex(static_cast<RenderPass::RenderTechniqueId>(0xbc));
        }
    } else {
        technique = RenderPass::GetTechIndex(
            static_cast<RenderPass::RenderTechniqueId>(flags.alpha || m_hasAlpha ? 0xbd : 0xbb));
    }
    if (technique != -1) {
        Eva::EmTechniqueContainer::GetInstance()->ApplyTechnique(context, technique);
    } else {
        Eva::EmDrawUtil::SetShader(context, Eva::EMDU_VERTEX_PT);
    }
    if (m_isInterleaved) {
        target->SetTexture(0, m_buffers[m_bufferIndex].y);
        target->SetTexture(1, m_buffers[m_bufferIndex].u);
    } else {
        target->SetTexture(0, m_buffers[m_bufferIndex].y);
        target->SetTexture(1, m_buffers[m_bufferIndex].u);
        target->SetTexture(2, m_buffers[m_bufferIndex].v);
        if ((flags.alpha || m_hasAlpha) && !flags.keepAlphaTexture) {
            target->SetTexture(3, m_buffers[m_bufferIndex].alpha);
        }
    }
    if (m_clearColor & 0xff000000) {
        device->ClearBuffer(0xf, m_clearColor & 0xffffff, 1.0f, 0);
        const float color[4] = {1.0f - (m_clearColor >> 24) / 255.0f};
        device->SetPixelShaderConstantF(0x6e, color, 1);
        device->GetBlendState(0, blend);
        GE::Blend alphaBlend = {0x1220625};
        device->SetBlendState(0, alphaBlend);
        device->ApplyBlendState(0);
    } else {
        const float color[4] = {1.0f, 0.0f, 0.0f, 0.0f};
        device->SetPixelShaderConstantF(0x6e, color, 1);
    }
    RenderPass::DrawRectangleBase(context, screenWidth, screenHeight, width, height, x, y);
    if (m_isInterleaved) {
        device->SetTexture(0, nullptr);
        device->SetTexture(1, nullptr);
    } else {
        device->SetTexture(0, nullptr);
        device->SetTexture(1, nullptr);
        device->SetTexture(2, nullptr);
        if (m_hasAlpha) device->SetTexture(3, nullptr);
    }
    device->SetZBufferState(1, 1);
    device->SetCullMode(static_cast<Eva::EmCullMode>(2));
    if (blend.value != kOpaqueBlend) device->SetBlendState(0, blend);
}

void MainSystem::SetupSubScene(Eva::EmDrawContext* context) {
    MainSystem* self = GetInstancePtr();
    const Player* player = self->GetPlayer(-1);
    if (player == nullptr || player->m_state != STATE_PLAYING || player->m_hasError) return;
    const GE::ShaderStage pixelShader = static_cast<GE::ShaderStage>(4);
    Eva::EmGeDeviceContext* device = context->GetGeDeviceContext();
    GE::DeviceWin32Dx11* target = device->GetGeDevice();
    int technique = -1;
    if (self->m_isInterleaved) {
        if (!self->m_hasAlpha) {
            technique = RenderPass::GetTechIndex(static_cast<RenderPass::RenderTechniqueId>(0xbc));
        }
    } else {
        if (self->m_hasAlpha) {
            technique = RenderPass::GetTechIndex(static_cast<RenderPass::RenderTechniqueId>(0xbd));
        } else {
            technique = RenderPass::GetTechIndex(static_cast<RenderPass::RenderTechniqueId>(0xbb));
        }
    }
    if (technique != -1) {
        Eva::EmTechniqueContainer::GetInstance()->ApplyTechnique(context, technique);
    } else {
        Eva::EmDrawUtil::SetShader(context, Eva::EMDU_VERTEX_PT);
    }
    if (self->m_isInterleaved) {
        target->SetTexture(0, self->m_buffers[self->m_bufferIndex].y);
        target->SetTexture(1, self->m_buffers[self->m_bufferIndex].u);
    } else {
        target->SetTexture(0, self->m_buffers[self->m_bufferIndex].y);
        target->SetTexture(1, self->m_buffers[self->m_bufferIndex].u);
        target->SetTexture(2, self->m_buffers[self->m_bufferIndex].v);
        if (self->m_hasAlpha) target->SetTexture(3, self->m_buffers[self->m_bufferIndex].alpha);
    }
    Eva::EmSamplerMemoryPool* samplers = Eva::EmSamplerMemoryPool::GetInstance();
    if (samplers != nullptr) {
        if (self->m_isInterleaved) {
            samplers->SetSampler(context, pixelShader, 0, self->m_sampler);
            samplers->SetSampler(context, pixelShader, 1, self->m_sampler);
        } else {
            samplers->SetSampler(context, pixelShader, 0, self->m_sampler);
            samplers->SetSampler(context, pixelShader, 1, self->m_sampler);
            samplers->SetSampler(context, pixelShader, 2, self->m_sampler);
            if (self->m_hasAlpha) samplers->SetSampler(context, pixelShader, 3, self->m_sampler);
        }
    }
    device->SetZBufferState(0, 0);
    device->SetCullMode(static_cast<Eva::EmCullMode>(0));
}

inline int MainSystem::CreateBuffer(Buffer* buffer, const MovieInfo& info) {
    GE::TextureCreationDesc desc;
    desc.width = info.width;
    desc.height = info.height;
    desc.mip_levels = 1;
    desc.dimension = 1;
    desc.scale = 0.0f;
    desc.unk1c = 0;
    desc.format = 7;
    desc.flags = 0x10000;
    int result;
    if (m_isInterleaved) {
        result = GE::CreateTexture2D(desc, &buffer->y, nullptr);
        if (result == 0) {
            desc.width /= 2;
            desc.height /= 2;
            desc.format = 6;
            result = GE::CreateTexture2D(desc, &buffer->u, nullptr);
        }
    } else {
        result = GE::CreateTexture2D(desc, &buffer->y, nullptr);
        if (result == 0) {
            desc.width /= 2;
            desc.height /= 2;
            result = GE::CreateTexture2D(desc, &buffer->u, nullptr);
        }
        if (result == 0) result = GE::CreateTexture2D(desc, &buffer->v, nullptr);
        if (result == 0 && m_hasAlpha) {
            desc.width = info.width;
            desc.height = info.height;
            result = GE::CreateTexture2D(desc, &buffer->alpha, nullptr);
        }
    }
    return result == 0;
}

void MainSystem::UpdatePlayers() {
    for (unsigned int i = 0; i < PLAYER_NUM; ++i) {
        Player* player = GetPlayer(i);
        if (player == nullptr) continue;
        player->m_status = sub_140a24270(player->m_handle);
        if (player->m_status == STATUS_ERROR) {
            player->m_hasError = 1;
            sub_1403001a0(i);
        }
        switch (player->m_state) {
        case STATE_REQUESTED:
            sub_140a24770(player->m_handle, Common::GetFileSystem()->GetBinder(), player->m_path.c_str());
            sub_140a229f0(player->m_handle);
            player->m_state = STATE_HEADER;
            break;
        case STATE_HEADER:
            if (player->m_status == STATUS_WAIT_PREPARE) {
                MovieInfo info;
                const int result = sub_140a233d0(player->m_handle, &info);
                if (result == 1) {
                    player->m_frameCount = info.frameCount;
                    player->m_frameRate = info.frameRate * 0.001;
                }
                if (!m_hasTextures) {
                    if (result == 1) {
                        m_hasAlpha = info.alphaCount == 1;
                        for (int j = 0; j < BUFFER_NUM; ++j) {
                            if (CreateBuffer(&m_buffers[j], info)) {
                                m_hasTextures = 1;
                                ClearBuffer(&m_buffers[j]);
                                player->m_state = STATE_PLAYING;
                                player->m_isFirstFrame = 1;
                            } else {
                                ReleaseBuffer(&m_buffers[j]);
                                sub_1403001a0(-1);
                            }
                        }
                    } else {
                        for (unsigned int j = 0; j < PLAYER_NUM; ++j) StopPlayer(j);
                    }
                    if (player->m_state == STATE_PLAYING) sub_140a24580(player->m_handle);
                } else {
                    player->m_state = STATE_PLAYING;
                    sub_140a24580(player->m_handle);
                }
            }
            break;
        case STATE_PLAYING:
            if (!player->m_isHeld) {
                if (player->m_status == STATUS_READY) {
                    sub_140a24a10(player->m_handle);
                    if (player->m_isFirstFrame) {
                        player->m_isFirstFrame = 0;
                    } else {
                        for (int j = 0; j < 2; ++j) {
                            sub_140a1f3f0();
                            player->m_status = sub_140a24270(player->m_handle);
                            TakeFrame(0);
                        }
                    }
                } else if (player->m_status == STATUS_PLAY_END || player->m_status == STATUS_STOP) {
                    player->m_state = STATE_STOPPING;
                }
            }
            break;
        case STATE_STOPPING:
            if (player->m_status == STATUS_STOP || player->m_status == STATUS_PLAY_END) {
                player->m_state = STATE_IDLE;
                player->m_isActive = 0;
            } else {
                sub_1403001a0(i);
            }
            break;
        }
    }
}

void MainSystem::TakeFrame(int decode) {
    Player* player = GetPlayer(-1);
    if (player == nullptr || player->m_state != STATE_PLAYING || player->m_hasError) return;
    FrameBuffer target;
    FrameInfo info;
    if (sub_140a24620(player->m_handle, &info) != 1) return;
    player->m_frameNumber = info.number;
    player->m_frameNumberInFile = info.numberInFile;
    const unsigned long long lastTime = player->m_time;
    player->m_time = info.time;
    player->m_frameSeconds = static_cast<double>(info.time - lastTime) / static_cast<double>(info.timeUnit);
    player->m_frameRate = info.frameRate * 0.001;
    if (decode && sub_140a24380(player->m_handle, &info) != 1) return;

    if (++m_bufferIndex >= BUFFER_NUM) m_bufferIndex = 0;
    Buffer* buffer = &m_buffers[m_bufferIndex];
    if (m_hasTextures) {
        GE::TextureMapIndex index;
        GE::TextureMap map;
        if (m_isInterleaved) {
            buffer->y->Map(index, map);
            target.planes[0].data = map.data;
            target.planes[0].size = buffer->y->GetHeight() * map.pitch;
            target.planes[0].pitch = map.pitch;
            buffer->u->Map(index, map);
            target.planes[1].data = map.data;
            target.planes[1].size = buffer->u->GetHeight() * map.pitch;
            target.planes[1].pitch = map.pitch;
        } else {
            buffer->y->Map(index, map);
            target.planes[0].data = map.data;
            target.planes[0].size = buffer->y->GetHeight() * map.pitch;
            target.planes[0].pitch = map.pitch;
            buffer->u->Map(index, map);
            target.planes[1].data = map.data;
            target.planes[1].size = buffer->u->GetHeight() * map.pitch;
            target.planes[1].pitch = map.pitch;
            buffer->v->Map(index, map);
            target.planes[2].data = map.data;
            target.planes[2].size = buffer->v->GetHeight() * map.pitch;
            target.planes[2].pitch = map.pitch;
            if (m_hasAlpha) {
                buffer->alpha->Map(index, map);
                target.planes[3].data = map.data;
                target.planes[3].size = buffer->alpha->GetHeight() * map.pitch;
                target.planes[3].pitch = map.pitch;
            }
        }
    }
    if (m_isInterleaved) {
        const int size = info.width * info.height;
        memcpy(target.planes[0].data, info.planes[0].data, size);
        memcpy(target.planes[1].data, info.planes[1].data, size / 2);
    } else {
        sub_140a221d0(player->m_handle, &info, &target);
    }
    buffer = &m_buffers[m_bufferIndex];
    if (m_hasTextures) {
        GE::TextureMapIndex index;
        if (m_isInterleaved) {
            buffer->y->Unmap(index);
            buffer->u->Unmap(index);
        } else {
            buffer->y->Unmap(index);
            buffer->u->Unmap(index);
            buffer->v->Unmap(index);
            if (m_hasAlpha) buffer->alpha->Unmap(index);
        }
    }
    sub_140a22d40(player->m_handle, &info);
}

}  // namespace Movie
}  // namespace Game
}  // namespace XG
