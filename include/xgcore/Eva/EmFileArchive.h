#pragma once
#include <string.h>
#include <memory>
#include <string>
#include <vector>
#include "Eva/EmCriticalSection.h"
#include "Eva/IEmFile.h"

// Archives of the file system: one file with many others in it. GUESS: every
// name in this file except EmArchiveInfo.
namespace XG {
namespace Eva {

struct EmArchiveInfo {
    EmArchiveInfo() {}

    std::string m_directory;      // 0x00
    std::string m_path;           // 0x20
    unsigned __int64 m_file_count;  // 0x40
};
static_assert(sizeof(EmArchiveInfo) == 0x48, "EmArchiveInfo size");

// File in an archive, by its name with backslashes.
struct EmFileArchiveEntry {
    EmFileArchiveEntry() { memset(this, 0, sizeof(*this)); }

    bool operator<(const EmFileArchiveEntry& other) const { return _stricmp(name, other.name) < 0; }

    char name[0x100];         // 0x000
    unsigned __int64 offset;  // 0x100
    int size;                 // 0x108
    int unk10c[5];            // 0x10c
};
static_assert(sizeof(EmFileArchiveEntry) == 0x120, "EmFileArchiveEntry size");

// Where a file lies.
struct EmFileArchivePlace {
    unsigned __int64 offset;  // 0x00
    int archive;              // 0x08 id for EmFileArchiveList::Lock, -1 without one
    int size;                 // 0x0c
};

class EmFileArchive {
public:
    EmFileArchive();
    virtual ~EmFileArchive();

    // Reads the names in the archive. Files are found below directory, or below
    // the place of the archive without one. sub_180022480
    int Open(const char* path, const char* directory);
    void Close();  // sub_180022a20
    const EmFileArchiveEntry* Find(const char* path);

    EmCriticalSection m_cs;                                             // 0x008
    union {
        int m_id;                                                       // 0x030
        struct {
            unsigned short m_index;                                     // 0x030
            unsigned short m_use_count;                                 // 0x032
        };
    };
    std::unique_ptr<IEmFileHandle, void (*)(IEmFileHandle*)> m_handle;  // 0x038
    std::vector<EmFileArchiveEntry>* m_entries;                         // 0x048 sorted
    char m_path[0x100];                                                 // 0x050
    char m_directory[0x100];                                            // 0x150
    EmFileArchive* m_previous;                                          // 0x250
    EmFileArchive* m_next;                                              // 0x258
};
static_assert(sizeof(EmFileArchive) == 0x260, "EmFileArchive size");

class IEmFileArchiveList {
public:
    virtual void Add(const char* path, const char* directory) = 0;           // [0]
    virtual void Remove(const char* path) = 0;                               // [1]
    virtual int Find(const char* path, EmFileArchivePlace* place) = 0;       // [2]
    virtual int GetCount() const = 0;                                        // [3]
    // The handle of an archive, for one user until Unlock.
    virtual IEmFileHandle* Lock(int id) = 0;                                 // [4]
    virtual void Unlock(int id) = 0;                                         // [5]
    virtual ~IEmFileArchiveList() {}                                         // [6]

    static void Destroy(IEmFileArchiveList* list);
};

// Open archives in the order of their opening.
class EmFileArchiveList : public IEmFileArchiveList {
public:
    explicit EmFileArchiveList(const int* capacity);  // sub_1800216a0
    ~EmFileArchiveList() override;                    // sub_180021950

    void Add(const char* path, const char* directory) override;
    void Remove(const char* path) override;
    int Find(const char* path, EmFileArchivePlace* place) override;
    int GetCount() const override;
    IEmFileHandle* Lock(int id) override;
    void Unlock(int id) override;

    void GetInfo(std::vector<EmArchiveInfo>& info);

private:
    EmCriticalSection m_cs;     // 0x08
    int m_count;                // 0x30
    int m_capacity;             // 0x34
    EmFileArchive* m_archives;  // 0x38
    EmFileArchive** m_free;     // 0x40
    EmFileArchive* m_first;     // 0x48
    EmFileArchive* m_last;      // 0x50
};
static_assert(sizeof(EmFileArchiveList) == 0x58, "EmFileArchiveList size");

}  // namespace Eva
}  // namespace XG
