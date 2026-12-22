#include "XG/COggyLibrary.h"
#include "XG/Heap.h"
#include "XG/OggyManager.h"

// Movie library entry points this wrapper calls. GUESS: parameter names.
extern "C" {
__declspec(dllimport) int IggyLibraryCreateFromMemory(const void* name, const void* data, unsigned int size,
                                                      const void* config);
__declspec(dllimport) void* IggyLibraryGetGeneric(int library);
__declspec(dllimport) void IggyLibraryDestroy(int library);
}

namespace XG {

COggyLibrary::COggyLibrary(COggyManager* manager, const void* name, const void* movie, unsigned int movie_size,
                           const void* textures, unsigned int textures_size, const void* names,
                           unsigned int names_size)
    : m_manager(manager) {
    m_library = IggyLibraryCreateFromMemory(name, movie, movie_size, nullptr);
    if (m_library != -1 && textures && textures_size) {
        if (names && names_size) {
            m_texture.Load(textures, textures_size, names, names_size, IggyLibraryGetGeneric(m_library));
        } else {
            m_texture.Load(textures, textures_size, IggyLibraryGetGeneric(m_library));
        }
    }
    m_release_requested = 0;
    m_draw_countdown = 0;
}

COggyLibrary::COggyLibrary(COggyManager* manager, const void* name, const void* movie, unsigned int movie_size)
    : m_manager(manager) {
    m_library = IggyLibraryCreateFromMemory(name, movie, movie_size, nullptr);
    m_release_requested = 0;
    m_draw_countdown = 0;
}

inline COggyLibrary::~COggyLibrary() {
    if (m_library != -1) {
        IggyLibraryDestroy(m_library);
        m_library = -1;
    }
    if (m_texture.IsLoaded()) m_texture.Release();
}

void COggyLibrary::Release() { m_manager->ReleaseLibrary(this); }

void COggyLibrary::vf01() {}

void COggyLibrary::vf02() {}

int COggyLibrary::IsReleasable() const { return m_release_requested && !m_draw_countdown; }

void COggyLibrary::RequestRelease() {
    m_release_requested = 1;
    m_draw_countdown = 4;
}

void COggyLibrary::CountDown() {
    if (m_draw_countdown) --m_draw_countdown;
}

}  // namespace XG
