#include "Game/PhotoData.h"

#include <string>
#include <utility>

#include "Eva/EmTextureContainer.h"
#include "Game/Battle/CharacterFileHandle.h"
#include "Game/Common/FileSystemAccess.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Common {
unsigned int FormatString(char* output, unsigned int count, const char* format, ...);  // 0x1402ab540
}

const char* sub_1402b9940();  // language suffix

namespace {
const char* s_file_paths[PhotoData::kFileCount] = {
    "data/system/Photo/PhotoStampList.psl",
    "data/system/Photo/PhotoFrameList.pfl",
    "data/system/Photo/PhotoFilterPresetList.pfp",
    "data/ui/texture/photo/STAMP_",
    "data/ui/texture/photo/STAMP_s_",
    "data/ui/sprite/photo/STAMP.ems",
    "data/ui/texture/photo/FRAME_s.emb",
    "data/ui/sprite/photo/FRAME.ems",
    "data/system/StreetNameParam.snp",
};
const char* s_frame_path = "data/ui/texture/photo/FRAME%03d.emb";
}  // namespace

PhotoData::PhotoData()
    : m_unk88(nullptr), m_unk90(nullptr), m_unk98(nullptr), m_frame_count(0), m_frame(-1), m_frame_range(0),
      m_is_frame_loaded(0), m_are_frames_loaded(0) {}

const void* PhotoData::GetFileData(int kind) {
    if (static_cast<unsigned int>(kind) < static_cast<unsigned int>(m_files.size()) && m_files.at(kind) != nullptr) {
        return m_files.at(kind)->GetData();
    }
    return nullptr;
}

inline const void* PhotoData::GetTable(unsigned int kind) {
    if (!m_files.empty() && static_cast<unsigned int>(m_files.size()) > kind) {
        Battle::CharacterFileHandle* file = m_files.at(kind);
        if (file != nullptr) {
            const void* data = file->GetData();
            if (data != nullptr) {
                return data;
            }
        }
    }
    return nullptr;
}

const void* PhotoData::GetFrames() { return GetTable(kFrameList); }

const void* PhotoData::GetFilterPresets() { return GetTable(kFilterPresetList); }

const void* PhotoData::GetStamps() { return GetTable(kStampList); }

const void* PhotoData::GetStreetNames() { return GetTable(kStreetNameParam); }

Eva::EmTextureContainer* PhotoData::GetFrameTextures() {
    if (m_frame >= 0) {
        TextureMap::iterator it = m_frame_textures.find(m_frame);
        if (it != m_frame_textures.end()) {
            return it->second;
        }
    }
    return nullptr;
}

Eva::EmTextureContainer* PhotoData::GetUnk90() { return m_unk90; }

Eva::EmTextureContainer* PhotoData::GetUnk98() { return m_unk98; }

int PhotoData::AreFilesLoaded() {
    for (int i = 0; i < static_cast<int>(m_files.size()); ++i) {
        if (m_files[i] != nullptr && !m_files[i]->IsLoaded()) {
            return 0;
        }
    }
    return 1;
}

void PhotoData::RequestFiles() {
    for (int i = 0; i < kFileCount; ++i) {
        std::string path = s_file_paths[i];
        if (i == kStampTextures || i == kSmallStampTextures) {
            path += sub_1402b9940();
            path += ".emb";
        }
        m_files.push_back(Common::RequestFile(path.c_str(), 1, 0x80));
    }
}

// Not exact: in the two searches at the end the game copies the end of the map once more.
int PhotoData::RequestFrame(int frame) {
    int is_wrapped = 0;
    if (m_is_frame_loaded && m_frame == frame) {
        return 0;
    }
    m_are_frames_loaded = 0;
    m_frame = frame;

    int first;
    int last;
    int count;
    if (m_frame_range == -1) {
        count = m_frame_count;
        if (m_frame_files.size() >= static_cast<std::size_t>(count)) {
            return 0;
        }
        first = 0;
        last = count - 1;
    } else {
        first = frame - m_frame_range;
        last = m_frame_range + frame;
        count = m_frame_range * 2 + 1;
        if (first == -1) {
            first = 0;
            --count;
        } else if (first < -1) {
            first += m_frame_count + 1;
            is_wrapped = 1;
            --count;
        }
        if (last == m_frame_count) {
            last = m_frame_count - 1;
            --count;
        } else if (last > m_frame_count) {
            last += -1 - m_frame_count;
            is_wrapped = 1;
            --count;
        }
    }

    // Drop the frames that are too far away.
    for (FileMap::iterator it = m_frame_files.begin(); it != m_frame_files.end();) {
        int is_outside = 0;
        if (is_wrapped) {
            if (last < it->first && it->first < first) {
                is_outside = 1;
            }
        } else if (it->first < first || it->first > last) {
            is_outside = 1;
        }
        if (is_outside) {
            TextureMap::iterator textures = m_frame_textures.find(it->first);
            if (textures != m_frame_textures.end()) {
                if (textures->second != nullptr) {
                    textures->second->Uninstantiate();
                    textures->second = nullptr;
                }
                m_frame_textures.erase(textures);
            }
            if (it->second != nullptr) {
                Common::ReleaseFile(it->second);
                it->second = nullptr;
            }
            it = m_frame_files.erase(it);
        } else {
            ++it;
        }
    }

    for (int i = 0; i < count; ++i, ++first) {
        int index = first;
        if (first >= m_frame_count) {
            index -= m_frame_count;
        }
        FileMap::iterator it = m_frame_files.find(index);
        if (it == m_frame_files.end()) {
            char path[0x40];
            Common::FormatString(path, sizeof(path), s_frame_path, index);
            m_frame_files.insert(std::make_pair(index, Common::RequestFile(path, 1, 0x80)));
        }
    }

    if (m_frame != -1 && m_frame_textures.find(m_frame) == m_frame_textures.end()) {
        m_is_frame_loaded = 0;
    } else {
        m_is_frame_loaded = 1;
    }
    return 1;
}

void PhotoData::UpdateFrames() {
    if (!m_is_frame_loaded) {
        FileMap::iterator it = m_frame_files.find(m_frame);
        if (it != m_frame_files.end() && it->second->IsLoaded()) {
            const void* data = it->second->GetData();
            if (data != nullptr) {
                Eva::EmTextureContainer* textures =
                    Eva::EmTextureContainer::Instantiate(nullptr, -1, nullptr, nullptr);
                textures->Create(data, 3, 0);
                m_frame_textures.insert(std::make_pair(it->first, textures));
                m_is_frame_loaded = 1;
            }
        }
    }
    for (FileMap::iterator it = m_frame_files.begin(); it != m_frame_files.end(); ++it) {
        if (!it->second->IsLoaded()) {
            m_are_frames_loaded = 0;
            return;
        }
    }
    for (FileMap::iterator it = m_frame_files.begin(); it != m_frame_files.end(); ++it) {
        if (m_frame_textures.find(it->first) == m_frame_textures.end()) {
            const void* data = it->second->GetData();
            if (data != nullptr) {
                Eva::EmTextureContainer* textures =
                    Eva::EmTextureContainer::Instantiate(nullptr, -1, nullptr, nullptr);
                textures->Create(data, 3, 0);
                m_frame_textures.insert(std::make_pair(it->first, textures));
            }
        }
    }
    m_are_frames_loaded = 1;
}

void PhotoData::Release() {
    for (TextureMap::iterator it = m_frame_textures.begin(); it != m_frame_textures.end(); ++it) {
        if (it->second != nullptr) {
            it->second->Uninstantiate();
            it->second = nullptr;
        }
    }
    m_frame_textures.clear();
    if (m_unk88 != nullptr) {
        m_unk88->Uninstantiate();
        m_unk88 = nullptr;
    }
    if (m_unk90 != nullptr) {
        m_unk90->Uninstantiate();
        m_unk90 = nullptr;
    }
    if (m_unk98 != nullptr) {
        m_unk98->Uninstantiate();
        m_unk98 = nullptr;
    }
    for (unsigned int i = 0; i < m_files.size(); ++i) {
        if (m_files[i] != nullptr) {
            Common::ReleaseFile(m_files[i]);
            m_files[i] = nullptr;
        }
    }
    m_files.clear();
    for (FileMap::iterator it = m_frame_files.begin(); it != m_frame_files.end(); ++it) {
        if (it->second != nullptr) {
            Common::ReleaseFile(it->second);
            it->second = nullptr;
        }
    }
    m_frame_files.clear();
}

}  // namespace Game
}  // namespace XG
