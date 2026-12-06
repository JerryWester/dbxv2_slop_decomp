#include "Game/Common/DisposableBufferManager.h"
#include "XG/Heap.h"
#include "GE/Resource.h"
#include "GE/Device.h"
#include "Eva/EmDrawContext.h"

namespace XG {
namespace Game {
namespace Common {

unsigned int DisposableBufferManager::m_max_buffer_num = 256;
unsigned int DisposableBufferManager::m_disposable_buffer_index;
GE::VertexBuffer** DisposableBufferManager::m_disposable_buffers;

DisposableBufferManager::DisposableBufferManager()
    : m_user_command(kInvalidUserCommand), m_request_num(0),
      m_request_user_command(kInvalidUserCommand), m_requests(nullptr) {}

DisposableBufferManager::~DisposableBufferManager() {
    releaseBuffers();
    finalizeUserCommand();
}

void DisposableBufferManager::BeginRegisteringRequest() {
    if (m_requests == nullptr) return;
    for (unsigned int i = 0; i < m_request_num; ++i) {
        RequestBuffer& request = m_requests[i];
        request.num = 0;
        request.registering = 1;
    }
}

void DisposableBufferManager::EndRegisteringRequest(Eva::EmDrawContext* context) {
    if (m_requests == nullptr || context == nullptr) return;
    for (unsigned int i = 0; i < m_request_num; ++i) {
        m_requests[i].registering = 0;
    }
    unsigned int total = 0;
    for (unsigned int i = 0; i < m_request_num; ++i) {
        total += m_requests[i].num;
    }
    if (total != 0) {
        registerRequestedBuffers(context);
    }
    for (unsigned int i = 0; i < m_request_num; ++i) {
        RequestBuffer& request = m_requests[i];
        for (unsigned int j = 0; j < request.max; ++j) request.buffers[j] = nullptr;
        request.num = 0;
    }
}

void DisposableBufferManager::Finalize() {
    releaseBuffers();
    finalizeUserCommand();
}

ErrorCode DisposableBufferManager::Initialize(const InitializeDesc& desc) {
    if (desc.request_num <= 0) return kErrorCode_Failed;
    initializeUserCommand();
    return createBuffers(desc);
}

void DisposableBufferManager::OnSync() {
    releaseDisposableBuffers();
}

void DisposableBufferManager::RegisterAsDisposableBuffer(Eva::EmDrawContext* context, GE::VertexBuffer* buffer) {
    Eva::EmGeDeviceContext* gedc = context->GetGeDeviceContext();
    gedc->PushPriority();
    gedc->SetPriorityScene(static_cast<Eva::EmPriorityScene>(0));
    gedc->SetPrioritySubScene(0);
    gedc->SetPriorityPass(static_cast<Eva::EmPriorityPass>(0));
    gedc->ApplyPriority();
    GE::VertexBuffer** cmd = static_cast<GE::VertexBuffer**>(
        gedc->GetGeDevice()->SetUserCommand(m_user_command, sizeof(GE::VertexBuffer*)));
    *cmd = buffer;
    gedc->PopPriority();
    gedc->ApplyPriority();
}

void DisposableBufferManager::RegisterAsDisposableBufferRequest(unsigned int index, GE::VertexBuffer* buffer) {
    if (buffer == nullptr || index >= m_request_num) return;
    RequestBuffer& request = m_requests[index];
    if (request.registering && request.num < request.max) {
        request.buffers[request.num] = buffer;
        ++request.num;
    }
}

ErrorCode DisposableBufferManager::createBuffers(const InitializeDesc& desc) {
    if (m_disposable_buffers == nullptr) {
        m_disposable_buffers = XG_NEW GE::VertexBuffer*[m_max_buffer_num];
        if (m_disposable_buffers == nullptr) return kErrorCode_Failed;
        for (unsigned int i = 0; i < m_max_buffer_num; ++i) m_disposable_buffers[i] = nullptr;
    }
    if (m_requests == nullptr && desc.request_num != 0) {
        m_requests = XG_NEW RequestBuffer[desc.request_num];
        if (m_requests == nullptr) return kErrorCode_Failed;
        m_request_num = desc.request_num;
        for (unsigned int i = 0; i < m_request_num; ++i) {
            m_requests[i].Initialize();
        }
    }
    return kErrorCode_Success;
}

void DisposableBufferManager::initializeUserCommand() {
    GE::Engine* engine = GE::Engine::GetInstance();
    if (m_user_command == kInvalidUserCommand) {
        m_user_command = engine->RegisterUserCommand(user_RegisterDisposableBuffer);
    }
    if (m_request_user_command == kInvalidUserCommand) {
        m_request_user_command = engine->RegisterUserCommand(user_RegisterDisposableRequestBuffer);
    }
}

void DisposableBufferManager::reallocateRegisteredBufferMemory() {
    unsigned int new_num = m_max_buffer_num + 64;
    GE::VertexBuffer** buffers = XG_NEW GE::VertexBuffer*[new_num];
    for (unsigned int i = 0; i < m_max_buffer_num; ++i) {
        buffers[i] = m_disposable_buffers[i];
        m_disposable_buffers[i] = nullptr;
    }
    if (m_disposable_buffers) delete[] m_disposable_buffers;
    for (unsigned int i = m_max_buffer_num; i < new_num; ++i) buffers[i] = nullptr;
    m_disposable_buffers = buffers;
    m_disposable_buffer_index = m_max_buffer_num;
    m_max_buffer_num = new_num;
}

void DisposableBufferManager::registerBuffer(GE::VertexBuffer* buffer) {
    if (buffer == nullptr) return;
    if (m_disposable_buffers[m_disposable_buffer_index] != nullptr) {
        reallocateRegisteredBufferMemory();
    }
    m_disposable_buffers[m_disposable_buffer_index] = buffer;
    increamentDisposableBufferIndex();
}

void DisposableBufferManager::registerRequestedBuffers(Eva::EmDrawContext* context) {
    Eva::EmGeDeviceContext* gedc = context->GetGeDeviceContext();
    gedc->PushPriority();
    gedc->SetPriorityScene(static_cast<Eva::EmPriorityScene>(0));
    gedc->SetPrioritySubScene(0);
    gedc->SetPriorityPass(static_cast<Eva::EmPriorityPass>(0));
    gedc->ApplyPriority();
    RequestCommand* cmd = static_cast<RequestCommand*>(
        gedc->GetGeDevice()->SetUserCommand(m_request_user_command, sizeof(RequestCommand)));
    cmd->num = 0;
    for (int i = 0; i < kRequestBufferNum; ++i) cmd->buffers[i] = nullptr;
    unsigned int n = 0;
    for (unsigned int i = 0; i < m_request_num; ++i) {
        unsigned int num = m_requests[i].num;
        cmd->num += num;
        for (unsigned int j = 0; j < num; ++j) {
            cmd->buffers[n++] = m_requests[i].Get(j);
        }
    }
    gedc->PopPriority();
    gedc->ApplyPriority();
}

void DisposableBufferManager::releaseBuffers() {
    if (m_disposable_buffers) {
        for (unsigned int i = 0; i < m_max_buffer_num; ++i) {
            GE::VertexBuffer* buffer = m_disposable_buffers[i];
            if (buffer && buffer->GetResource()) buffer->ReleaseResource();
        }
        XG_SAFE_DELETE_ARRAY(m_disposable_buffers);
    }
    if (m_requests) {
        for (unsigned int i = 0; i < m_request_num; ++i) m_requests[i].Clear();
    }
    XG_SAFE_DELETE_ARRAY(m_requests);
}

void DisposableBufferManager::releaseDisposableBuffers() {
    if (m_disposable_buffers == nullptr) return;
    for (unsigned int i = 0; i < m_max_buffer_num; ++i) {
        GE::VertexBuffer* buffer = m_disposable_buffers[i];
        if (buffer && buffer->Release() == 1) m_disposable_buffers[i] = nullptr;
    }
}

unsigned int DisposableBufferManager::user_RegisterDisposableBuffer(const unsigned __int64* cmd) {
    GE::VertexBuffer* const* buffer = reinterpret_cast<GE::VertexBuffer* const*>(cmd + 2);
    if (buffer) registerBuffer(*buffer);
    return 0;
}

unsigned int DisposableBufferManager::user_RegisterDisposableRequestBuffer(const unsigned __int64* cmd) {
    GE::VertexBuffer* const* buffers = reinterpret_cast<GE::VertexBuffer* const*>(cmd + 2);
    if (buffers && reinterpret_cast<const RequestCommand*>(cmd + 2)->num) {
        unsigned int num = reinterpret_cast<const RequestCommand*>(cmd + 2)->num;
        for (unsigned int i = 0; i < num; ++i) {
            GE::VertexBuffer* buffer = buffers[i];
            if (buffer == nullptr) continue;
            if (m_disposable_buffers[m_disposable_buffer_index] != nullptr) {
                reallocateRegisteredBufferMemory();
            }
            m_disposable_buffers[m_disposable_buffer_index] = buffer;
            increamentDisposableBufferIndex();
        }
    }
    return 0;
}

}  // namespace Common
}  // namespace Game
}  // namespace XG
