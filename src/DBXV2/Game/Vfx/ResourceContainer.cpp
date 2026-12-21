#include "XG/Heap.h"
#include "Game/Vfx/LightContainer.h"
#include "Game/Battle/CharacterFileHandle.h"

namespace XG {
namespace Game {
namespace Vfx {

static_assert(offsetof(ResourceContainer, m_file) == 0x40, "ResourceContainer file offset");
static_assert(offsetof(ResourceContainer, m_objects) == 0x48, "ResourceContainer objects offset");
static_assert(offsetof(ResourceContainer, m_pool_count_a) == 0x108, "ResourceContainer pool count offset");
static_assert(sizeof(ResourceContainer) == 0x110, "ResourceContainer caller-view size unchanged");

namespace {
// GUESS names: borrowed file-data views used only by the two queries.
// No file allocation, ownership or other header fields are established here.
struct PoolRecord {
    ParticlePoolConfig config;  // 0x00
    unsigned char type;        // 0x10
    unsigned char unknown11[0x1f];
};

struct PoolFilePrefix {
    unsigned char unknown00[0x0c];
    unsigned short count;         // 0x0c
    unsigned char unknown0e[2];
    unsigned int records_offset;  // 0x10; relative to the file data

    const PoolRecord* GetRecord(unsigned short index) const {
        if (records_offset && index < count) {
            unsigned int offset = records_offset + index * sizeof(PoolRecord);
            if (offset) {
                return reinterpret_cast<const PoolRecord*>(
                    reinterpret_cast<const unsigned char*>(this) + offset);
            }
        }
        return nullptr;
    }
};

static_assert(sizeof(PoolRecord) == 0x30, "Pool record stride");
static_assert(offsetof(PoolRecord, type) == 0x10, "Pool record type offset");
static_assert(offsetof(PoolFilePrefix, count) == 0x0c, "Pool file count offset");
static_assert(offsetof(PoolFilePrefix, records_offset) == 0x10, "Pool file records offset");
}  // namespace

const ParticlePoolConfig* ResourceContainer::GetParticlePoolConfig(bool flag) {
    const ParticlePoolConfig* result = nullptr;
    const PoolFilePrefix* data = static_cast<const PoolFilePrefix*>(m_file->GetData());
    if (data) {
        for (unsigned short i = 0; i < data->count; ++i) {
            const PoolRecord* record = data->GetRecord(i);
            if (record->type == static_cast<unsigned char>(flag)) {
                result = &record->config;
                break;
            }
        }
    }
    return result;
}

unsigned int ResourceContainer::GetPoolSize(unsigned char type) {
    unsigned int size = 8;
    const PoolFilePrefix* data = static_cast<const PoolFilePrefix*>(m_file->GetData());
    if (data) {
        for (unsigned short i = 0; i < data->count; ++i) {
            const PoolRecord* record = data->GetRecord(i);
            if (record->type == type) {
                if (record->config.m_count0 > 0) {
                    size = record->config.m_count0;
                }
                break;
            }
        }
    }
    return size;
}

}  // namespace Vfx
}  // namespace Game
}  // namespace XG
