#pragma once

#include <cstdint>

namespace XG {
namespace Game {
namespace Battle {

class BattleCharacterFiles;

struct FpfHeader {
    char magic[4];
    std::uint16_t byteOrder;
    std::uint16_t version;
    std::int32_t character;
    std::int32_t costume;
    unsigned char unknown10[8];
    float eyeParameters[4];
    std::int32_t variant;
};

constexpr int kFpfSectionCount = 34;

struct FpfOffsets {
    std::uint64_t basePose;
    std::uint64_t primary[kFpfSectionCount];
    std::uint64_t secondary[kFpfSectionCount];
};

struct FpfTransform {
    unsigned char data[0x140];
};

struct FpfTransformList {
    std::int32_t baseNode;
    std::uint32_t count;
    unsigned char unknown08[8];
    // The count transform records follow this header.
};

const FpfHeader* GetLoadedFpf(const BattleCharacterFiles* files);
void NormalizeFpfMagic(FpfHeader* header, unsigned int size);
char* FormatFpfPath(int character, int costume, int index, char* path, std::uint64_t capacity);

const FpfTransformList* GetFpfPrimary(const FpfOffsets* offsets, const unsigned char* file, int index);
const unsigned char* GetFpfBasePose(const FpfOffsets* offsets, const unsigned char* file);
const FpfTransform* GetFpfTransform(const FpfTransformList* list, unsigned int index);
const FpfTransformList* GetFpfSecondary(const FpfOffsets* offsets, const unsigned char* file, int index);
int MatchesFpf(const FpfHeader* header, int character, int costume, int variant, int reserved = 0);

}  // namespace Battle
}  // namespace Game
}  // namespace XG
