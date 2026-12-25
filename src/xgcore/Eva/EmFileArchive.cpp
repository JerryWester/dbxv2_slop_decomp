#include <algorithm>
#include "XG/Heap.h"
#include "Eva/EmFileArchive.h"

namespace XG {
namespace Eva {

// Copies the text to out with every slash as a backslash.
char* ToBackslashes(char* first, char* last, char* out);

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
        ToBackslashes(&*text.begin(), &*text.begin() + text.size(), &*name.begin());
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
        ToBackslashes(&*text.begin(), &*text.begin() + text.size(), &*name.begin());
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

// Start of an archive; the entries follow it.
struct EmFileArchiveHeader {
    EmFileArchiveHeader() : unk04(0x92c0) {}

    char magic[4];               // 0x00 "#EAF"
    unsigned short unk04;        // 0x04 written but not read here
    unsigned char unk06[0xa];
    unsigned int count;          // 0x10
    int version;                 // 0x14
    unsigned char unk18[0x68];
};
static_assert(sizeof(EmFileArchiveHeader) == 0x80, "EmFileArchiveHeader size");

int EmFileArchive::Open(const char* path, const char* directory) {
    EmScopedLock lock(m_cs);
    if (m_handle && m_handle->IsError() == 0) return 1;
    m_handle.reset();

    std::unique_ptr<IEmFileHandle, void (*)(IEmFileHandle*)> handle(
        IEmFileHandle::Open(path, IEmFileHandle::kMode_Read, 0x4800, m_directory), closeHandle);
    if (!handle || handle->IsError() != 0) return 0;

    EmFileArchiveHeader header;
    unsigned int size = sizeof(header);
    handle->Read(&header, &size);
    if (handle->IsError() != 0) return 0;
    if (memcmp(header.magic, "#EAF", sizeof(header.magic)) != 0 || header.version != 1) return 0;

    if (m_entries) {
        delete m_entries;
        m_entries = nullptr;
    }
    m_entries = XG_NEW_ALIGNED(16) std::vector<EmFileArchiveEntry>();
    if (!m_entries) return 0;
    m_entries->reserve(header.count);

    size = header.count * sizeof(EmFileArchiveEntry);
    std::unique_ptr<char[]> buffer(XG_NEW_ALIGNED(16) char[size]);
    if (!buffer) return 0;
    handle->Read(buffer.get(), &size);
    if (handle->IsError() != 0) return 0;

    for (unsigned int i = 0; i < header.count; ++i) {
        const EmFileArchiveEntry& source = reinterpret_cast<const EmFileArchiveEntry*>(buffer.get())[i];
        const char* name = source.name;
        while (*name == '\\') {
            if (++name > source.name + sizeof(source.name) - 1) return 0;
        }
        std::string path_name;
        {
            std::string text(name);
            path_name = text;
            ToBackslashes(&*text.begin(), &*text.begin() + text.size(), &*path_name.begin());
        }
        EmFileArchiveEntry entry;
        strncpy(entry.name, path_name.c_str(), sizeof(entry.name));
        entry.name[sizeof(entry.name) - 1] = '\0';
        entry.size = source.size;
        entry.offset = source.offset;
        m_entries->push_back(entry);
    }
    std::sort(m_entries->begin(), m_entries->end());
    m_handle = std::move(handle);
    buffer.reset();

    memset(m_path, 0, sizeof(m_path));
    strncpy(m_path, path, sizeof(m_path) - 1);
    if (directory) {
        memset(m_directory, 0, sizeof(m_directory));
        strncpy(m_directory, directory, sizeof(m_directory) - 2);
        size_t length = strlen(m_directory);
        if (m_directory[length - 1] == '\\') m_directory[length - 1] = '\0';
    } else {
        // The place of the archive: its path without the name.
        for (__int64 i = static_cast<__int64>(strlen(m_directory)) - 1; i >= 0; --i) {
            if (m_directory[i] == '\\' || i == 0) {
                m_directory[i] = '\0';
                break;
            }
        }
    }
    return 1;
}

void EmFileArchive::Close() {
    EmScopedLock lock(m_cs);
    m_handle.reset();
    if (m_entries) {
        delete m_entries;
        m_entries = nullptr;
    }
    m_id = (m_use_count + 1) << 16 | m_index;
}

}  // namespace Eva
}  // namespace XG
