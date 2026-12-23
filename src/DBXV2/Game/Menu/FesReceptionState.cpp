#include "XG/Heap.h"
#include "Game/Menu/FesReceptionState.h"
#include <cstring>

// Original out-of-line public vector destructor visits 0x28-byte records
// through their shared leading-string cleanup provider.
namespace std {
extern template vector<XG::Game::Menu::FesTextureRecord>::~vector();
}

namespace {
struct TextureServiceResult {
    struct Interface { void (*release)(TextureServiceResult* self, int value); };
    const Interface* interface;
};
struct TextureServicePrefix {
    struct Interface {
        void* unknown_slots[17];
        TextureServiceResult* (*lookup)(TextureServicePrefix* self, int id);
    };
    const Interface* interface;
};
}

namespace XG { namespace Game { namespace Menu {
// Ordinary C++ declaration: the original caller's IP map treats this lookup
// as potentially throwing. Its concrete service implementation stays external.
void* sub_140790710();
extern const int g_fes_texture_file_indices[][2];
extern const char* const g_fes_texture_paths[];
// External formatting helper for the observed 256-byte local buffer.
void sub_140032a20(char* output, const char* format, ...);
const char* sub_1402b9940();
const char* sub_1406768b0(int value);
int sub_1402b9920();

FesReceptionState::FesReceptionState()
    : m_files00(2), m_registered20(0), m_service_id24(35), m_kind28(35),
      m_value58(0) {
    std::memset(m_handles30, 0, sizeof(m_handles30));
}

FesReceptionState::~FesReceptionState() {
    if (m_registered20 != 0) {
        auto* service = static_cast<TextureServicePrefix*>(sub_140790710());
        auto* result = service->interface->lookup(service, m_service_id24);
        result->interface->release(result, 0);
    }
    for (auto& entry : m_resources60) {
        auto* cursor = entry.second.data();
        for (std::size_t remaining = 2; remaining != 0; --remaining, ++cursor) {
            auto& resource = *cursor;
            if (resource != nullptr) {
                resource->Release();
                resource = nullptr;
            }
        }
    }
    m_resources60.clear();
    auto* cursor = m_handles30;
    for (std::size_t remaining = 2; remaining != 0; --remaining, ++cursor) {
        auto& handle = *cursor;
        if (handle != nullptr) {
            handle->interface->release(handle);
            handle = nullptr;
        }
    }
    Battle::ReleaseCharacterFiles(&m_files00);
}

void FesReceptionState::RequestTextures(int kind, int first, int second) {
    if ((kind & ~4) == 0 || m_registered20 != 0) return;

    const int* indices = g_fes_texture_file_indices[kind];
    for (int index = 0; index < 2; ++index) {
        int file_index = indices[index];
        if (file_index == -1) continue;
        const char* path = g_fes_texture_paths[file_index];
        if (path == nullptr) continue;

        char formatted[256];
        switch (kind) {
        case 6:
            sub_140032a20(formatted, path, first, sub_1402b9940());
            Battle::SetCharacterFile(&m_files00, index, formatted, 1, 0x80);
            break;
        case 10:
        case 11:
            sub_140032a20(formatted, path, first);
            Battle::SetCharacterFile(&m_files00, index, formatted, 1, 0x80);
            break;
        case 12:
        case 13:
            sub_140032a20(formatted, path, index != 0 ? second : first);
            Battle::SetCharacterFile(&m_files00, index, formatted, 1, 0x80);
            break;
        case 24:
            sub_140032a20(formatted, path, sub_1402b9940());
            Battle::SetCharacterFile(&m_files00, index, formatted, 1, 0x80);
            break;
        case 25:
        case 26:
        case 27:
        case 28:
        case 33:
            sub_140032a20(formatted, path, sub_1406768b0(first));
            Battle::SetCharacterFile(&m_files00, index, formatted, 1, 0x80);
            break;
        case 34:
            if (index != 0) continue;
            sub_140032a20(formatted, path, sub_1402b9920() != 0 ? "en" : "ja");
            Battle::SetCharacterFile(&m_files00, 0, formatted, 1, 0x80);
            break;
        default:
            Battle::SetCharacterFile(&m_files00, index, path, 1, 0x80);
            break;
        }
    }
    Battle::RequestCharacterFiles(&m_files00);
    m_kind28 = kind;
}
}}}  // namespace XG::Game::Menu
