#include "XG/Heap.h"
#include "Game/Common/BindPathInfoList.h"

#include <cstring>
#include <string>

extern "C" {
int sub_1402b9970();
void sub_1402b9ad0();
const char* sub_1402b9b10();
}

namespace XG {
namespace Game {
namespace Common {

namespace {

const char* s_cpkNames[11] = {
    "data.cpk",
    "data1.cpk",
    "data2.cpk",
    "movie0.cpk",
    "movie.cpk",
    "data0.cpk",
    "movie_p2.cpk",
    "movie_p4.cpk",
    "movie_d6_dlc.cpk",
    "movie2.cpk",
    "movie3.cpk",
};

}  // namespace

BindPathInfoList::BindPathInfoList() {
    std::memset(m_infos, 0, sizeof(m_infos));
    m_count = 0;
}

inline BindPathInfoList::~BindPathInfoList() {
    std::memset(m_infos, 0, sizeof(m_infos));
    m_count = 0;
}

void BindPathInfoList::Clear() {
    std::memset(m_infos, 0, sizeof(m_infos));
    m_count = 0;
}

const BindPathInfo* BindPathInfoList::GetInfo(int index) const {
    return &m_infos[index];
}

int BindPathInfoList::GetCount() const {
    return m_count;
}

void BindPathInfoList::Setup() {
    std::memset(m_infos, 0, sizeof(m_infos));
    m_count = 0;

    const char* prefix = "cpk/";
    std::string buf;

    // Retail builds the CPK path via a local lambda (0x1402dab70) that inlines
    // basic_string::assign (calling allocator::allocate(this, count)). v141 15.9
    // /Ob1 keeps assign out of line, so we mark operator() noinline here to match
    // Setup() (0x1402dadd0) byte-for-byte.
    struct MakePath {
        std::string& buf;
        const char*& prefix;
        __declspec(noinline) const char* operator()(unsigned int idx) const {
            buf = sub_1402b9b10();
            buf += prefix;
            buf += s_cpkNames[idx];
            return buf.c_str();
        }
    } makePath = {buf, prefix};

    Add(makePath(0), 0, 0, 0, 0);
    Add(makePath(5), 0, 6, 1, 0);
    Add(makePath(1), 0, 1, 2, 0);
    Add(makePath(2), 0, 2, 3, 0);
    Add(makePath(3), 0, 3, 5, 0);
    Add(makePath(4), 0, 4, 6, 0);

    sub_1402b9ad0();
    int dlc = sub_1402b9970();

    if (dlc >= 21) {
        Add(makePath(9), 0, 18, 7, 0);
    }
    if (dlc >= 3) {
        Add(makePath(6), 0, 10, 8, 0);
    }
    if (dlc >= 5) {
        Add(makePath(7), 0, 11, 9, 0);
    }
    if (dlc >= 9) {
        Add(makePath(8), 0, 15, 10, 0);
    }
    if (dlc >= 37) {
        Add(makePath(10), 0, 27, 9, 0);
    }
}

void BindPathInfoList::Add(const char* path, int priority, int bindId, int flag, int isOptional) {
    if (m_count < 29) {
        std::strcpy(m_infos[m_count].path, path);
        m_infos[m_count].priority = priority;
        m_infos[m_count].bindId = bindId;
        m_infos[m_count].flag = flag;
        m_infos[m_count].isOptional = isOptional;
        ++m_count;
    }
}

}  // namespace Common
}  // namespace Game
}  // namespace XG
