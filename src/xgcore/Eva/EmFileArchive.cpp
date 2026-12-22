#include <algorithm>
#include "XG/Heap.h"
#include "Eva/EmFileArchive.h"

namespace XG {
namespace Eva {

// Writes the text in lower case to out. sub_1800280d0
char* ToLowerCase(char* first, char* last, char* out);

static void closeHandle(IEmFileHandle* handle) {
    handle->Close();
    delete handle;
}

void IEmFileArchiveList::Destroy(IEmFileArchiveList* list) { delete list; }

void EmFileArchiveList::Add(const char* path, const char* directory) {
    std::string name;
    {
        std::string text(path);
        name = text;
        ToLowerCase(&*text.begin(), &*text.begin() + text.size(), &*name.begin());
    }
    m_cs.Enter();
    for (EmFileArchive* it = m_first; it; it = it->m_next) {
        if (_stricmp(name.c_str(), it->m_path) == 0) goto done;
    }
    if (m_count < m_capacity) {
        EmFileArchive* archive = m_free[m_count++];
        m_cs.Leave();
        if (!archive->Open(name.c_str(), directory)) {
            m_cs.Enter();
            m_free[--m_count] = archive;
        } else {
            m_cs.Enter();
            if (!m_last) {
                m_last = archive;
                m_first = archive;
                archive->m_next = nullptr;
                archive->m_previous = nullptr;
            } else {
                m_last->m_next = archive;
                archive->m_previous = m_last;
                archive->m_next = nullptr;
                m_last = archive;
            }
        }
    }
done:
    m_cs.Leave();
}

void EmFileArchiveList::Remove(const char* path) {
    std::string name;
    {
        std::string text(path);
        name = text;
        ToLowerCase(&*text.begin(), &*text.begin() + text.size(), &*name.begin());
    }
    m_cs.Enter();
    for (EmFileArchive* it = m_first; it; it = it->m_next) {
        if (_stricmp(name.c_str(), it->m_path) != 0) continue;
        it->Close();
        if (it->m_previous) {
            it->m_previous->m_next = it->m_next;
        } else {
            m_first = it->m_next;
        }
        if (it->m_next) {
            it->m_next->m_previous = it->m_previous;
        } else {
            m_last = it->m_previous;
        }
        it->m_next = nullptr;
        it->m_previous = nullptr;
        m_free[--m_count] = it;
        break;
    }
    m_cs.Leave();
}

int EmFileArchiveList::Find(const char* path, EmFileArchivePlace* place) {
    EmScopedLock lock(m_cs);
    for (EmFileArchive* it = m_first; it; it = it->m_next) {
        const EmFileArchiveEntry* entry = it->Find(path);
        if (entry) {
            place->offset = entry->offset;
            place->size = entry->size;
            place->archive = it->m_id;
            return 1;
        }
    }
    place->archive = -1;
    place->offset = 0;
    place->size = 0;
    return 0;
}

// Keeps the list locked too, also when there is no such archive.
IEmFileHandle* EmFileArchiveList::Lock(int id) {
    m_cs.Enter();
    for (EmFileArchive* it = m_first; it; it = it->m_next) {
        if (it->m_id == id) {
            it->m_cs.Enter();
            return it->m_handle.get();
        }
    }
    return nullptr;
}

void EmFileArchiveList::Unlock(int id) {
    for (EmFileArchive* it = m_first; it; it = it->m_next) {
        if (it->m_id == id) {
            it->m_cs.Leave();
            break;
        }
    }
    m_cs.Leave();
}

void EmFileArchiveList::GetInfo(std::vector<EmArchiveInfo>& info) {
    EmScopedLock lock(m_cs);
    EmFileArchive* it = m_first;
    info.clear();
    info.reserve(m_count);
    while (it) {
        it->m_cs.Enter();
        EmArchiveInfo archive;
        archive.m_directory = it->m_directory;
        archive.m_path = it->m_path;
        archive.m_file_count = it->m_entries ? it->m_entries->size() : 0;
        info.push_back(archive);
        it->m_cs.Leave();
        it = it->m_next;
    }
}

EmFileArchive::EmFileArchive()
    : m_cs(0), m_id(-1), m_handle(nullptr, closeHandle), m_entries(nullptr) {
    memset(m_path, 0, sizeof(m_path) + sizeof(m_directory));
    m_previous = nullptr;
    m_next = nullptr;
}

EmFileArchive::~EmFileArchive() { Close(); }

__declspec(noinline) const EmFileArchiveEntry* EmFileArchive::Find(const char* path) {
    EmScopedLock lock(m_cs);
    size_t length = strlen(m_directory);
    if (length != 0 && _strnicmp(m_directory, path, length) != 0) return nullptr;
    if (path[length] == '\\') ++length;
    EmFileArchiveEntry key;
    strncpy(key.name, path + length, sizeof(key.name) - 1);
    std::vector<EmFileArchiveEntry>::iterator entry = std::lower_bound(m_entries->begin(), m_entries->end(), key);
    if (entry == m_entries->end() || _stricmp(key.name, entry->name) != 0) return nullptr;
    return &*entry;
}

}  // namespace Eva
}  // namespace XG
