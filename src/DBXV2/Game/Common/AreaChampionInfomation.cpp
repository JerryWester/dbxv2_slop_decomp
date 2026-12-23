// XG::Game::Common::AreaChampionInfomation: the results that the area champion event shows.
#include "XG/Heap.h"

#include "Game/Common/AreaChampionInfomation.h"

namespace XG {
namespace Game {
namespace Common {

struct AreaChampionInfomation::Instance {
    AreaChampionInfomation infomation;
};

AreaChampionInfomation::Instance* AreaChampionInfomation::s_instance;

AreaChampionInfomation::AreaChampionInfomation() {
    ReleaseVector(m_entries);  // as the game does, although it is empty here
    m_unk20 = -1;
    m_unk24 = 0.0f;
    m_unk28 = -1;
    m_unk2c = -1;
}

AreaChampionInfomation::~AreaChampionInfomation() {}

AreaChampionInfomation::AreaChampionInfomation(const AreaChampionInfomation& other) {
    SetInfomation(other);
}

void AreaChampionInfomation::SetInfomation(const AreaChampionInfomation& other) {
    m_entries = other.m_entries;
    m_unk20 = other.m_unk20;
    m_unk24 = other.m_unk24;
    m_unk28 = other.m_unk28;
    m_unk2c = other.m_unk2c;
}

void AreaChampionInfomation::Create() {
    Destroy();
    s_instance = new (nullptr, -1, nullptr) Instance();
}

void AreaChampionInfomation::Destroy() {
    if (s_instance) {
        delete s_instance;
        s_instance = nullptr;
    }
}

AreaChampionInfomation* AreaChampionInfomation::GetInstance() {
    return &s_instance->infomation;
}

void AreaChampionInfomation::SetEntryNum(unsigned int num) {
    std::vector<Entry> old(m_entries);
    ReleaseVector(m_entries);
    m_entries.resize(num);
    for (unsigned int i = 0; i < num; ++i) {
        if (i < static_cast<unsigned int>(old.size())) {
            m_entries[i] = old[i];
        } else {
            m_entries[i].kind = 0;
            m_entries[i].full.unk00 = 0;
            m_entries[i].full.unk04 = 0;
            m_entries[i].full.unk08 = 0;
            m_entries[i].full.unk0c = 1;
            m_entries[i].full.unk10 = 0;
            m_entries[i].full.unk14 = 0;
        }
    }
}

void AreaChampionInfomation::AddShort(int unk00, int unk04, int unk08) {
    SetEntryNum(GetEntryNum() + 1);
    const unsigned int index = GetEntryNum() - 1;
    Entry::Short value = {unk00, unk04, unk08};
    m_entries[index].kind = Entry::KIND_SHORT;
    m_entries[index].brief = value;
}

void AreaChampionInfomation::AddFull(int unk00, int unk04, int unk08, int unk0c, int unk10, int unk14) {
    SetEntryNum(GetEntryNum() + 1);
    const unsigned int index = GetEntryNum() - 1;
    Entry::Full value = {unk00, unk04, unk08, unk0c, unk10, unk14};
    m_entries[index].kind = Entry::KIND_FULL;
    m_entries[index].full = value;
}

AreaChampionInfomation::Entry* AreaChampionInfomation::GetEntry(unsigned int index) {
    return &m_entries[index];
}

int AreaChampionInfomation::GetEntryNum() const {
    return static_cast<int>(m_entries.size());
}

float AreaChampionInfomation::GetUnk24() const {
    return m_unk24;
}

void AreaChampionInfomation::SetUnk24(float value) {
    m_unk24 = value;
}

}  // namespace Common
}  // namespace Game
}  // namespace XG
