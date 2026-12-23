#include "Game/Battle/FpfFile.h"

#include <cstddef>
#include <cstring>

namespace XG {
namespace Game {
const char* GetCharacterCode(int character);
int FormatString(char* destination, std::uint64_t capacity, const char* format, ...);

namespace Battle {

class CharacterFileTable;
const void* GetLoadedCharacterFile(const CharacterFileTable* table, unsigned int slot);

static_assert(offsetof(FpfHeader, variant) == 0x28, "FPF header layout");
static_assert(offsetof(FpfOffsets, secondary) == 0x118, "FPF offset table layout");
static_assert(sizeof(FpfTransformList) == 0x10, "FPF transform list layout");

const FpfHeader* GetLoadedFpf(const BattleCharacterFiles* files) {
    const auto* table = reinterpret_cast<const CharacterFileTable*>(
        reinterpret_cast<const unsigned char*>(files) + 8);
    const auto* header = static_cast<const FpfHeader*>(GetLoadedCharacterFile(table, 0x52));
    if (header && header->magic[0] == '!')
        return header;
    return nullptr;
}

void NormalizeFpfMagic(FpfHeader* header, unsigned int /*size*/) {
    if (header->magic[0] != '!' && std::strncmp(header->magic + 1, "FPF", 3) == 0 &&
        0xfffe == header->byteOrder) {
        header->magic[0] = '!';
    }
}

char* FormatFpfPath(int character, int costume, int index, char* path, std::uint64_t capacity) {
    char relativePath[128];
    char filename[128];
    std::memset(relativePath, 0, sizeof(relativePath));
    std::memset(filename, 0, sizeof(filename));
    if (index < 0)
        return nullptr;

    const char* code = GetCharacterCode(character);
    if (!code)
        return nullptr;
    FormatString(filename, sizeof(filename), "%s_%03d_%04d.fpf", code, costume, index);

    code = GetCharacterCode(character);
    if (!code)
        return nullptr;
    FormatString(relativePath, sizeof(relativePath), "chara/%s/%s", code, filename);
    FormatString(path, capacity, "data/%s", relativePath);
    return path;
}

const FpfTransformList* GetFpfPrimary(const FpfOffsets* offsets, const unsigned char* file, int index) {
    if (!file || index < 0 || static_cast<unsigned int>(index) >= kFpfSectionCount)
        return nullptr;

    const auto offset = offsets->primary[index];
    return reinterpret_cast<const FpfTransformList*>(offset ? file + offset : nullptr);
}

const unsigned char* GetFpfBasePose(const FpfOffsets* offsets, const unsigned char* file) {
    if (!file)
        return nullptr;
    const auto offset = offsets->basePose;
    return offset ? file + offset : nullptr;
}

const FpfTransform* GetFpfTransform(const FpfTransformList* list, unsigned int index) {
    if (index < list->count)
        return reinterpret_cast<const FpfTransform*>(list + 1) + index;
    return nullptr;
}

const FpfTransformList* GetFpfSecondary(const FpfOffsets* offsets, const unsigned char* file, int index) {
    if (!file || index < 0 || static_cast<unsigned int>(index) >= kFpfSectionCount)
        return nullptr;

    const auto offset = offsets->secondary[index];
    return reinterpret_cast<const FpfTransformList*>(offset ? file + offset : nullptr);
}

int MatchesFpf(const FpfHeader* header, int character, int costume, int variant, int) {
    if (header->magic[0] == '!' && header->magic[1] == 'F' &&
        header->magic[2] == 'P' && header->magic[3] == 'F' &&
        header->version == 1 && header->character == character &&
        header->costume == costume && header->variant == variant) {
        return 1;
    }
    return 0;
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
