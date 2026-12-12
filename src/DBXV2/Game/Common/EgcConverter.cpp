// XG::Game::Common::EgcConverter
#include "XG/Heap.h"
#include "Game/Common/EgcConverter.h"
#include <cstring>

namespace XG {
namespace Game {
namespace Common {

EgcConverter::EgcConverter() : m_header(nullptr) {}

inline EgcConverter::~EgcConverter() {
    m_header = nullptr;
}

void EgcConverter::Release() {
    m_header = nullptr;
}

const void* EgcConverter::GetData3D(unsigned int stride, unsigned int row, unsigned int group,
                                    unsigned int table) const {
    const EgcTableHeader* sub = GetSubTableHeader(table, group);
    if (sub == nullptr || sub->count <= row) {
        return nullptr;
    }
    unsigned int off = (sub->base_index + row) * stride + sub->data_offset + GetBaseOffset();
    return reinterpret_cast<const unsigned char*>(m_header) + off;
}

unsigned int EgcConverter::GetGroupRowCount(unsigned int group, unsigned int table) const {
    const EgcTableHeader* sub = GetSubTableHeader(table, group);
    if (sub == nullptr) {
        return 0;
    }
    return sub->count;
}

const void* EgcConverter::GetData2D(unsigned int stride, unsigned int row, unsigned int table) const {
    const EgcTableHeader* tbl = GetTableHeader(table);
    if (tbl == nullptr || tbl->count <= row) {
        return nullptr;
    }
    unsigned int off = (tbl->base_index + row) * stride + tbl->data_offset + GetBaseOffset();
    return reinterpret_cast<const unsigned char*>(m_header) + off;
}

const void* EgcConverter::GetDataFlat(unsigned int stride, unsigned int index, unsigned int table) const {
    if (m_header == nullptr) {
        return nullptr;
    }
    const EgcTableHeader* tbl = GetTableHeader(table);
    unsigned int group_count = (tbl != nullptr) ? tbl->count : 0;
    unsigned int rem = index;
    for (unsigned int i = 0; i < group_count; ++i) {
        const EgcTableHeader* sub = GetSubTableHeader(table, i);
        if (sub != nullptr) {
            unsigned int count = sub->count;
            unsigned int take = (rem < count) ? rem : count;
            rem -= take;
        }
    }
    if (rem != 0) {
        return nullptr;
    }
    const EgcTableHeader* first = GetSubTableHeader(table, 0);
    if (first == nullptr) {
        return nullptr;
    }
    unsigned int off = (first->base_index + index) * stride + first->data_offset + GetBaseOffset();
    return reinterpret_cast<const unsigned char*>(m_header) + off;
}

unsigned int EgcConverter::GetTotalRowCount(unsigned int table) const {
    if (m_header == nullptr) {
        return 0;
    }
    const EgcTableHeader* tbl = GetTableHeader(table);
    unsigned int group_count = (tbl != nullptr) ? tbl->count : 0;
    unsigned int total = 0;
    for (unsigned int i = 0; i < group_count; ++i) {
        const EgcTableHeader* sub = GetSubTableHeader(table, i);
        if (sub != nullptr) {
            total += sub->count;
        }
    }
    return total;
}

unsigned int EgcConverter::GetTableEntryCount(unsigned int table) const {
    const EgcTableHeader* tbl = GetTableHeader(table);
    if (tbl == nullptr) {
        return 0;
    }
    return tbl->count;
}

unsigned int EgcConverter::GetTableCount() const {
    if (m_header == nullptr) {
        return 0;
    }
    return m_header->table_count;
}

const void* EgcConverter::GetRawOffset(unsigned int offset) const {
    if (m_header == nullptr) {
        return nullptr;
    }
    return reinterpret_cast<const unsigned char*>(m_header) + offset + 0x10;
}

int EgcConverter::SearchTableById(unsigned int id, unsigned int* out_index) const {
    unsigned int i = 0;
    unsigned int count = GetTableCount();
    for (; i < count; ++i) {
        const EgcTableHeader* tbl = GetTableHeader(i);
        unsigned int tbl_id = (tbl != nullptr) ? tbl->id : 0xffffffffu;
        if (tbl_id == id) {
            *out_index = i;
            return 1;
        }
    }
    return 0;
}

void EgcConverter::SetData(void* data, const char* magic) {
    Release();
    if (data != nullptr && magic != nullptr) {
        char* p = static_cast<char*>(data);
        if (p[0] != '!' && std::strncmp(p + 1, magic, 3) == 0 &&
            0xfffe == *reinterpret_cast<unsigned short*>(p + 4)) {
            p[0] = '!';
        }
    }
    m_header = static_cast<EgcHeader*>(data);
}

}  // namespace Common
}  // namespace Game
}  // namespace XG
