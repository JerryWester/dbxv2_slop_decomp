#include "Game/Common/OggyLibraryBase.h"
#include "Game/Common/FileSystemAccess.h"
#include "Game/Common/IFileHandle.h"
#include "XG/OggyManager.h"

// Adds the language to the name of a texture file; defined in OggyBase.cpp.
extern "C" void sub_1402c7f60(const char* path, char* output, int capacity);

namespace XG { namespace Game { namespace Common {

void ClearString(std::string& value);  // 0x1402c6ea0

inline void OggyLibraryBase::vf01() {
    Release();
}

OggyLibraryBase::OggyLibraryBase() : m_files08(2), m_library28(nullptr), m_flags50(0), m_file58(nullptr) {
    vf01();
}

void OggyLibraryBase::Release() {
    if (m_library28 != nullptr) {
        sub_140790710()->ReleaseLibrary(m_library28);
        m_library28 = nullptr;
    }
    Battle::ReleaseCharacterFiles(&m_files08);
    ClearString(m_name30);
    m_flags50 = 0;
    if (m_file58 != nullptr) {
        ReleaseFile(m_file58);
        m_file58 = nullptr;
    }
}

inline OggyLibraryBase::~OggyLibraryBase() {
    if (m_library28 != nullptr) {
        sub_140790710()->ReleaseLibrary(m_library28);
        m_library28 = nullptr;
    }
    Battle::ReleaseCharacterFiles(&m_files08);
    ClearString(m_name30);
    m_flags50 = 0;
    if (m_file58 != nullptr) {
        ReleaseFile(m_file58);
        m_file58 = nullptr;
    }
}

void OggyLibraryBase::Register(const char* import_name) {
    if (m_library28 != nullptr) return;
    const void* movie = Battle::GetLoadedCharacterFile(&m_files08, 0);
    if (movie == nullptr) return;
    const unsigned int movie_size = Battle::GetLoadedCharacterFileSize(&m_files08, 0);
    const void* textures = Battle::GetLoadedCharacterFile(&m_files08, 1);
    if (textures == nullptr) return;
    const unsigned int textures_size = Battle::GetLoadedCharacterFileSize(&m_files08, 1);
    const void* names = nullptr;
    unsigned int names_size = 0;
    if (m_file58 != nullptr) {
        names = reinterpret_cast<const IFileHandle*>(m_file58)->GetData();
        if (names != nullptr) names_size = reinterpret_cast<const IFileHandle*>(m_file58)->GetSize();
    }
    m_library28 = sub_140790710()->CreateNamedLibrary(import_name, movie, movie_size, textures, textures_size, names,
                                                      names_size);
    ReleaseFiles();
}

int OggyLibraryBase::IsLoaded() {
    if (m_file58 != nullptr && !reinterpret_cast<const IFileHandle*>(m_file58)->IsReady()) return 0;
    return Battle::AreCharacterFilesReady(&m_files08);
}

void OggyLibraryBase::SetFiles(const char* movie, const char* textures, int flags, int resolve) {
    Battle::SetCharacterFile(&m_files08, 0, movie, flags, 0x80);
    char resolved_path[0x104];
    if (resolve) {
        sub_1402c7f60(textures, resolved_path, sizeof(resolved_path));
        textures = resolved_path;
    }
    Battle::SetCharacterFile(&m_files08, 1, textures, flags, 0x80);
}

void OggyLibraryBase::ReleaseFiles() {
    Battle::ReleaseCharacterFiles(&m_files08);
    ClearString(m_name30);
    m_flags50 = 0;
    if (m_file58 != nullptr) {
        ReleaseFile(m_file58);
        m_file58 = nullptr;
    }
}

void OggyLibraryBase::RequestFiles() {
    Battle::RequestCharacterFiles(&m_files08);
    if (m_file58 != nullptr) {
        ReleaseFile(m_file58);
        m_file58 = nullptr;
    }
    if (m_name30.length() > 0) {
        m_file58 = RequestFile(m_name30.c_str(), m_flags50, 0x80);
    }
}

}}}  // namespace XG::Game::Common
