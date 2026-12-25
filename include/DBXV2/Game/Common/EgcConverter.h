#pragma once

namespace XG {
namespace Game {
namespace Common {

struct EgcHeader {
    char magic[4];              // 0x00
    unsigned short endian;      // 0x04
    unsigned short header_size; // 0x06
    unsigned int table_count;   // 0x08
    unsigned int header_extra;  // 0x0c
};

struct EgcTableHeader {
    unsigned int count;         // 0x00
    unsigned int data_offset;   // 0x04
    unsigned int base_index;    // 0x08
    unsigned int id;            // 0x0c
};

class EgcConverter {
public:
    EgcConverter();
    virtual ~EgcConverter();
    virtual void Release();                                       // [1] +0x08
    virtual unsigned int GetTableEntryCount(unsigned int table) const;  // [2] +0x10

    const void* GetData3D(unsigned int stride, unsigned int row, unsigned int group, unsigned int table) const;
    unsigned int GetGroupRowCount(unsigned int group, unsigned int table) const;
    const void* GetData2D(unsigned int stride, unsigned int row, unsigned int table) const;
    const void* GetDataFlat(unsigned int stride, unsigned int index, unsigned int table) const;
    unsigned int GetTotalRowCount(unsigned int table) const;
    unsigned int GetTableCount() const;
    const void* GetRawOffset(unsigned int offset) const;
    int SearchTableById(unsigned int id, unsigned int* out_index) const;
    void SetData(void* data, const char* magic);

    inline unsigned int GetBaseOffset() const {
        return (m_header != nullptr) ? (m_header->header_extra + 0x10) : 0;
    }

    inline const EgcTableHeader* GetTableHeader(unsigned int table) const {
        if (m_header == nullptr || m_header->table_count <= table) {
            return nullptr;
        }
        unsigned int offset = GetBaseOffset();
        const EgcTableHeader* entry = &reinterpret_cast<const EgcTableHeader*>(m_header)[table];
        return reinterpret_cast<const EgcTableHeader*>(reinterpret_cast<const unsigned char*>(entry) + offset);
    }

    inline const EgcTableHeader* GetSubTableHeader(unsigned int table, unsigned int group) const {
        const EgcTableHeader* tbl = GetTableHeader(table);
        if (tbl == nullptr || tbl->count <= group) {
            return nullptr;
        }
        unsigned int off = ((tbl->base_index + group) << 4) + tbl->data_offset + GetBaseOffset();
        return reinterpret_cast<const EgcTableHeader*>(
            reinterpret_cast<const unsigned char*>(m_header) + off);
    }

    EgcHeader* m_header;  // 0x08
};

static_assert(sizeof(EgcConverter) == 0x10, "EgcConverter size");

}  // namespace Common
}  // namespace Game
}  // namespace XG
