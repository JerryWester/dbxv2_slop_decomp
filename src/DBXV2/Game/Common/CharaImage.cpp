#include "Game/Common/CharaImage.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Common {

CharaImage::CharaImage() : m_files(FILE_NUM) { Clear(); }

void CharaImage::Clear() {
    const CharaImageFile** data = m_data;
    for (int i = 0; i < FILE_NUM; ++i, ++data) *data = nullptr;
    for (int i = 0; i < CACHE_NUM; ++i) m_cache[i].Clear();
}

void CharaImage::Release() {
    const CharaImageFile** data = m_data;
    for (int i = 0; i < FILE_NUM; ++i, ++data) *data = nullptr;
    Battle::ReleaseCharacterFiles(&m_files);
    for (int i = 0; i < CACHE_NUM; ++i) m_cache[i].Clear();
}

void CharaImage::ClearCache() {
    for (int i = 0; i < CACHE_NUM; ++i) m_cache[i].Clear();
}

int CharaImage::Setup() {
    int is_ready = Battle::AreCharacterFilesReady(&m_files);
    if (is_ready) {
        for (int i = 0; i < FILE_NUM; ++i) {
            m_data[i] = static_cast<const CharaImageFile*>(Battle::GetLoadedCharacterFile(&m_files, i));
        }
    }
    return is_ready;
}

int CharaImage::GetImage(int chara, int costume, int form, int use_cache) {
    if (use_cache) {
        for (int i = 0; i < CACHE_NUM; ++i) {
            CacheEntry& entry = m_cache[i];
            if (entry.m_chara == chara && entry.m_costume == costume && entry.m_form == form) {
                ++entry.m_uses;
                return entry.m_image;
            }
        }
    }

    int image = 0;
    for (int i = FILE_NUM - 1; i >= 0; --i) {
        image = FindImage(i, chara, costume, form);
        if (image != 0) break;
    }

    if (use_cache) {
        // A free entry, else the one that was used least.
        int slot = -1;
        int least = -1;
        for (int i = 0; i < CACHE_NUM; ++i) {
            const CacheEntry& entry = m_cache[i];
            if (entry.m_chara < 0) {
                slot = i;
                break;
            }
            if (least == -1 || entry.m_uses < m_cache[least].m_uses) least = i;
        }
        if (slot == -1) {
            if (least == -1) return image;
            m_cache[least].Clear();
            slot = least;
        }
        m_cache[slot].Clear();
        m_cache[slot].m_chara = chara;
        m_cache[slot].m_costume = costume;
        m_cache[slot].m_form = form;
        m_cache[slot].m_image = image;
        m_cache[slot].m_uses = 1;
    }
    return image;
}

}  // namespace Common
}  // namespace Game
}  // namespace XG
