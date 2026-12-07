#pragma once
#pragma push_macro("max")
#undef max
#include <string.h>
#include "XG/Api.h"
#include "XG/ErrorCode.h"
#include "GE/Device.h"

namespace XG {
namespace GE { class VertexBuffer; }
namespace Eva { class EmDrawContext; }
namespace Game {
namespace Common {

// Vertex buffers that must stay alive until the GPU is done with them. They
// are handed to the render thread through engine user commands and released
// on sync. Layout from the functions in DisposableBufferManager.cpp.
class RENDERPASS_API DisposableBufferManager {
public:
    struct InitializeDesc {
        unsigned int request_num;               // number of request slots
    };

    DisposableBufferManager();
    ~DisposableBufferManager();

    ErrorCode Initialize(const InitializeDesc& desc);
    void Finalize();
    void OnSync();
    void BeginRegisteringRequest();
    void EndRegisteringRequest(Eva::EmDrawContext* context);
    void RegisterAsDisposableBuffer(Eva::EmDrawContext* context, GE::VertexBuffer* buffer);
    void RegisterAsDisposableBufferRequest(unsigned int index, GE::VertexBuffer* buffer);

private:
    enum { kRequestBufferNum = 256 };
    static const unsigned int kInvalidUserCommand = 0xffffffff;

    // GUESS name. 0x810 bytes.
    struct RequestBuffer {
        GE::VertexBuffer* buffers[kRequestBufferNum];
        unsigned int num;                       // 0x800
        unsigned int max;                       // 0x804
        unsigned int registering;               // 0x808

        RequestBuffer() : num(0), max(0), registering(0) { memset(buffers, 0, sizeof(buffers)); }
        ~RequestBuffer() { Clear(); }
        void Clear() {
            for (int i = 0; i < kRequestBufferNum; ++i) buffers[i] = nullptr;
            num = 0;
            max = 0;
            registering = 0;
        }
        void Initialize() {
            for (int i = 0; i < kRequestBufferNum; ++i) buffers[i] = nullptr;
            max = kRequestBufferNum;
            registering = 0;
            num = 0;
        }
        GE::VertexBuffer* Get(unsigned int i) const { return i >= max ? nullptr : buffers[i]; }
    };

    // Payload of the request user command. 0x808 bytes.
    struct RequestCommand {
        GE::VertexBuffer* buffers[kRequestBufferNum];
        unsigned int num;
    };

    ErrorCode createBuffers(const InitializeDesc& desc);
    void releaseBuffers();
    void initializeUserCommand();
    void finalizeUserCommand() {
        GE::Engine* engine = GE::Engine::GetInstance();
        if (m_user_command != kInvalidUserCommand) {
            engine->UnregisterUserCommand(m_user_command);
            m_user_command = kInvalidUserCommand;
        }
        if (m_request_user_command != kInvalidUserCommand) {
            engine->UnregisterUserCommand(m_request_user_command);
            m_request_user_command = kInvalidUserCommand;
        }
    }
    void registerRequestedBuffers(Eva::EmDrawContext* context);
    void releaseDisposableBuffers();
    static void registerBuffer(GE::VertexBuffer* buffer);
    static void increamentDisposableBufferIndex() {
        unsigned int next = m_disposable_buffer_index + 1;
        m_disposable_buffer_index = next >= m_max_buffer_num ? 0 : next;
    }
    static void reallocateRegisteredBufferMemory();
    static unsigned int user_RegisterDisposableBuffer(const unsigned __int64* cmd);
    static unsigned int user_RegisterDisposableRequestBuffer(const unsigned __int64* cmd);

    unsigned int m_user_command;                // 0x00
    unsigned int m_request_num;                 // 0x04
    unsigned int m_request_user_command;        // 0x08
    RequestBuffer* m_requests;                  // 0x10

    static unsigned int m_max_buffer_num;
    static unsigned int m_disposable_buffer_index;
    static GE::VertexBuffer** m_disposable_buffers;
};

}  // namespace Common
}  // namespace Game
}  // namespace XG

#pragma pop_macro("max")
