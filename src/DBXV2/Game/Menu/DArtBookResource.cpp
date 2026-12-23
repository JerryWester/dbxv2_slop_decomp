#include "XG/Heap.h"
#include "Game/Menu/DArtBookResource.h"
#include <cstddef>

namespace XG {
namespace Job {
// Retail expands the helper's destructor here, as in LightContainer.
inline Helper::~Helper() {
    Clear();
}
}  // namespace Job

namespace Game {

const char* sub_1402b9940();  // language suffix
int sub_1402ab540(char* destination, std::size_t capacity, const char* format, ...);

namespace Menu {
namespace {

const char* const g_data_paths[DArtBookResource::kDataFileCount] = {
    "data/system/DegitalArtBookSortChara.dss",
    "data/system/DegitalArtBookSortGroup.dss",
    "data/system/DegitalArtBookIllustDefine.did",
    "data/system/DegitalArtBookIllustGroup.dig",
    "data/system/DegitalArtBookIllustSetting.dis",
    "data/system/DegitalArtBookMovieDefine.did",
    "data/system/DegitalArtBookMovieGroup.dig",
    "data/system/DegitalArtBookMovieSetting.dms",
    "data/system/DegitalArtBookBGM.dbm",
    "data/system/DegitalArtBookBGMRandom.dbr",
};

// %s: the language.
const char* const g_message_paths[DArtBookResource::kMessageFileCount] = {
    "data/msg/da_book_text_%s.msg",
    "data/msg/option_text_%s.msg",
    "data/msg/menu_quest_reception_%s.msg",
};

}  // namespace

DArtBookResource::DArtBookResource()
    : m_data_files20(nullptr),
      m_data_indices28({}),
      m_message_files50(nullptr),
      m_message_indices58({}),
      m_messages68({}) {
    Release();
}

DArtBookResource::~DArtBookResource() {
    Clear();
    Release();
}

void DArtBookResource::Release() {
    for (Common::Message::File*& message : m_messages68) {
        if (message != nullptr) {
            delete message;
            message = nullptr;
        }
    }
    if (m_data_files20 != nullptr) {
        delete m_data_files20;
        m_data_files20 = nullptr;
    }
    if (m_message_files50 != nullptr) {
        delete m_message_files50;
        m_message_files50 = nullptr;
    }
    for (int& index : m_data_indices28) {
        index = -1;
    }
    for (int& index : m_message_indices58) {
        index = -1;
    }
}

void DArtBookResource::Load() {
    if (m_data_files20 != nullptr) {
        delete m_data_files20;
        m_data_files20 = nullptr;
    }
    m_data_files20 = new (nullptr, -1, nullptr) Battle::CharacterFileTable(kDataFileCount);
    for (unsigned int i = 0; i < kDataFileCount; ++i) {
        m_data_indices28[i] = Battle::AppendCharacterFile(m_data_files20, g_data_paths[i], 1, 0x80);
    }
    Battle::RequestCharacterFiles(m_data_files20);

    if (m_message_files50 != nullptr) {
        delete m_message_files50;
        m_message_files50 = nullptr;
    }
    m_message_files50 = new (nullptr, -1, nullptr) Battle::CharacterFileTable(kMessageFileCount);
    const char* language = sub_1402b9940();
    for (unsigned int i = 0; i < kMessageFileCount; ++i) {
        char path[0x100];
        sub_1402ab540(path, sizeof(path), g_message_paths[i], language);
        m_message_indices58[i] = Battle::AppendCharacterFile(m_message_files50, path, 1, 0x80);
    }
    Battle::RequestCharacterFiles(m_message_files50);
}

int DArtBookResource::IsReady() const {
    return m_data_files20 != nullptr && Battle::AreCharacterFilesReady(m_data_files20) &&
           m_message_files50 != nullptr && Battle::AreCharacterFilesReady(m_message_files50);
}

void DArtBookResource::SetupMessages() {
    for (unsigned int i = 0; i < kMessageFileCount; ++i) {
        m_messages68[i] = new (nullptr, -1, nullptr) Common::Message::File;
        const void* data = m_message_files50 != nullptr && Battle::AreCharacterFilesReady(m_message_files50)
                               ? Battle::GetLoadedCharacterFile(m_message_files50, m_message_indices58[i])
                               : nullptr;
        m_messages68[i]->Load(data, 0);
    }
}

const void* DArtBookResource::GetData(unsigned int file) const {
    if (m_data_files20 != nullptr) {
        return Battle::GetLoadedCharacterFile(m_data_files20, m_data_indices28[file]);
    }
    return nullptr;
}

const Common::Message::File* DArtBookResource::GetMessage(unsigned int file) const {
    if (m_messages68[file] != nullptr && m_messages68[file]->IsLoaded()) {
        return m_messages68[file];
    }
    return nullptr;
}

}  // namespace Menu
}  // namespace Game
}  // namespace XG
