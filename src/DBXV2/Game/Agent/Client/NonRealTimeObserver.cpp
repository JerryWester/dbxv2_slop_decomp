#include "Game/Agent/Client/NonRealTimeObserver.h"

#include <cstddef>
#include <cstring>
#include <utility>

// The target keeps these standard-library members as separate instantiations.
namespace std {
extern template void basic_string<char>::_Tidy_deallocate();
}
extern template std::vector<XG::Game::Agent::Client::NrtRecord84>::~vector();
extern template void std::vector<XG::Game::Agent::Client::NrtRecord84>::_Reallocate_exactly(size_t);

extern template void std::vector<std::uint64_t>::_Reallocate_exactly(size_t);
extern template std::uint64_t* std::vector<std::uint64_t>::_Emplace_reallocate<const std::uint64_t&>(
    std::uint64_t* const, const std::uint64_t&);

namespace XG {
namespace Game {
namespace Agent {
namespace Client {

static_assert(sizeof(NrtRecord84) == 0x84, "record stride");

// Only the result's unsigned use is established; this provider stays external.
unsigned int sub_1407367a0();
namespace {
inline void shuffleChoiceIndices(std::vector<int>& indices) {
    int count = static_cast<int>(indices.size());
    if (count > 2) {
        for (int last = count - 1; last > 0; --last) {
            unsigned int pick = sub_1407367a0() % (last + 1);
            std::swap(indices[pick], indices[last]);
        }
    } else if (count == 2 && (sub_1407367a0() & 1) != 0) {
        std::swap(indices[0], indices[1]);
    }
}
}

NonRealTimeObserver::NonRealTimeObserver(void* owner, void* context)
    : m_unk3be0(nullptr),
      m_unk3be8(0),
      m_ref3c38(nullptr),
      m_ref3c60(nullptr),
      m_unk3c68(2),
      m_unk3d20(0),
      m_unk4038(0),
      m_owner40e8(owner),
      m_context40f0(context),
      m_client40f8(nullptr),
      m_seed4100(4),
      m_unk4108(0),
      m_unk410c(10),
      m_context4130(0),
      m_unk4150(nullptr),
      m_seed4158(0),
      m_unk4160{0},
      m_unk4168(0) {
    m_records4110.reserve(0x20);
    static_assert(offsetof(NonRealTimeObserver, m_sub3768) == 0x3768, "slot tables");
    static_assert(offsetof(NonRealTimeObserver, m_box3af8) == 0x3af8, "box 3af8");
    static_assert(offsetof(NonRealTimeObserver, m_box3c80) == 0x3c80, "box 3c80");
    static_assert(offsetof(NonRealTimeObserver, m_texts40a8) == 0x40a8, "texts");
    static_assert(offsetof(NonRealTimeObserver, m_records4110) == 0x4110, "records");
    static_assert(sizeof(NonRealTimeObserver) == 0x4170, "observer size");
}

inline void NonRealTimeObserver::Finalize() {
    if (m_client40f8 != nullptr) {
        m_client40f8->Stop();
        if (m_client40f8 != nullptr) {
            delete m_client40f8;
        }
        m_client40f8 = nullptr;

        m_sub0008.Reset();
        m_sub02d8.Reset();
        m_unk4108 = 0;
        m_sub3768.Reset();

        m_slots0840.m_count = 0;
        for (unsigned char i = 0; i < 0x14; ++i) {
            m_slots0840.m_order[i] = i;
        }
        m_slots17f8.m_count = 0;
        for (unsigned char i = 0; i < 0x14; ++i) {
            m_slots17f8.m_order[i] = i;
        }
        m_slots27b0.m_count = 0;
        for (unsigned char i = 0; i < 0x14; ++i) {
            m_slots27b0.m_order[i] = i;
        }

        m_sub3780.Reset();
        m_sub37a0.Clear();
        m_unk4168 = 0;
        m_context4130.Set(0);
        m_unk4160.m_whole = 0;
        m_records4110.clear();
    }
}

NonRealTimeObserver::~NonRealTimeObserver() {
    Finalize();
}

void NonRealTimeObserver::ReplaceChoices(const void* source, int shuffle) {
    NrtChoiceRecord previous;
    int selected = m_box3828.m_selected28.Get();
    std::vector<NrtChoiceRecord>::iterator begin = m_box3828.m_vec.begin();
    std::vector<NrtChoiceRecord>::iterator end = m_box3828.m_vec.end();
    if (selected != -1 && selected < static_cast<int>(end - begin)) {
        previous.Assign(begin[selected]);
    }
    m_box3828.Replace(source);
    if (shuffle == 0) {
        m_box3828.SetSelected(selected);
        return;
    }
    std::vector<int> candidates;
    begin = m_box3828.m_vec.begin();
    end = m_box3828.m_vec.end();
    candidates.reserve(end - begin);
    int index = 0;
    for (std::vector<NrtChoiceRecord>::iterator row = begin; row != m_box3828.m_vec.end(); ++row, ++index) {
        if (!row->IsUnavailableA() && !row->IsUnavailableB() && row->m_ida8 != previous.m_ida8) candidates.push_back(index);
    }
    if (candidates.empty()) {
        index = 0;
        for (std::vector<NrtChoiceRecord>::iterator row = m_box3828.m_vec.begin();
             row != m_box3828.m_vec.end(); ++row, ++index) {
            if (row->m_ida8 != previous.m_ida8) candidates.push_back(index);
        }
    }
    int next = -1;
    if (!candidates.empty()) {
        shuffleChoiceIndices(candidates);
        next = candidates[0];
    }
    m_box3828.SetSelected(next);
}

void NonRealTimeObserver::SetMode(int mode) {
    if (m_unk4108 != 2 || m_unk4160.m_words.m_value == mode) return;
    m_unk4160.m_words.m_value = mode;
    if (m_sub0008.m_kind2c8 == 1) {
        void* context = *reinterpret_cast<void**>(static_cast<char*>(m_owner40e8) + 0x6530);
        m_sub0008.ResolveModeTarget(context)->SetMode(mode);
    }
    if (m_sub0008.m_count2b0 > 1) {
        typedef void (__fastcall* Notify)(NrtClient*);
        void** table = *reinterpret_cast<void***>(m_client40f8);
        reinterpret_cast<Notify>(table[51])(m_client40f8);
    }
}

void NonRealTimeObserver::UpdateValue(const NrtUpdate32* update) {
    for (NrtRowE0* row = m_sub37a0.m_begin; row != m_sub37a0.m_end; ++row) {
        if (row->m_idc0 == update->m_id.Get()) {
            row->m_valuec8 = update->m_value.Get();
            return;
        }
    }
}

void NonRealTimeObserver::UpdateKeys(const std::vector<NrtUpdate64>& updates) {
    if (m_sub37a0.m_begin == m_sub37a0.m_end) return;
    for (std::vector<NrtUpdate64>::const_iterator it = updates.begin(); it != updates.end(); ++it) {
        const NrtUpdate64& update = *it;
        for (NrtRowE0* row = m_sub37a0.m_begin; row != m_sub37a0.m_end; ++row) {
            if (row->m_idc0 == update.m_id.Get()) {
                row->m_key90.Set(update.m_value.Get());
                break;
            }
        }
    }
}

void NonRealTimeObserver::RefreshCategory(int category, const std::vector<std::uint64_t>& ids) {
    switch (category) {
    case 0: ApplySlots(&m_slots0840, ids); break;
    case 1: ApplySlots(&m_slots17f8, ids); break;
    case 2: ApplySlots(&m_slots27b0, ids); break;
    }
}

std::uint64_t NonRealTimeObserver::ReadContextValue() const {
    const NrtSeeded64& value = m_context4130;
    if (value.m_value == value.m_check) {
        return value.m_value ^ reinterpret_cast<std::uintptr_t>(&value);
    }
    std::abort();
}

void NonRealTimeObserver::FlushPending() {
    if (m_unk4108 == 2) m_sub3768.Flush();
}

// Slot lookup promotes a hit to the newest order position. The native move
// includes one extra byte: at full capacity that byte is the adjacent count.
// Use the complete table's byte representation for that observed footprint.
std::uintptr_t sub_14072fd40(void* owner);  // opaque pointer-width context bits
int sub_14001fa10(NrtChoicePrefix* record, std::uintptr_t context);  // shared return-1 target; caller ABI only
namespace {
template<class Table>
inline NrtChoicePrefix* findSlot(Table& table, std::uint64_t identity) {
    int count = table.m_count;
    if (!count) return nullptr;
    NrtChoicePrefix* result = &table.m_records[table.m_order[count - 1]];
    if (result->m_ida8 == identity) return result;
    result = nullptr;
    for (int index = count - 2; index >= 0; --index) {
        if (table.m_records[table.m_order[index]].m_ida8 == identity) {
            unsigned char slot = table.m_order[index];
            result = &table.m_records[slot];
            unsigned char* order = reinterpret_cast<unsigned char*>(&table) + offsetof(Table, m_order);
            std::memmove(order + index, order + index + 1, count - index);
            table.m_order[table.m_count - 1] = slot;
            break;
        }
    }
    return result;
}
inline void appendSlot(NrtSlotTable& table, const NrtChoicePrefix& record) {
    if (table.m_count == 20) {
        unsigned char slot = table.m_order[0];
        table.m_count = 19;
        std::memmove(table.m_order, table.m_order + 1, 19);
        table.m_order[table.m_count] = slot;
    }
    table.m_records[table.m_order[table.m_count]].AssignPrefix(record);
    ++table.m_count;
}
inline void notifySlot(NrtClient* client, std::uint64_t identity) {
    typedef void (__fastcall* Notify)(NrtClient*, std::uint64_t);
    void** table = *reinterpret_cast<void***>(client);
    reinterpret_cast<Notify>(table[20])(client, identity);
}
inline void notifyNewSlots(NrtClient* client, const std::vector<std::uint64_t>& identities) {
    typedef void (__fastcall* Notify)(NrtClient*, const std::vector<std::uint64_t>&);
    void** table = *reinterpret_cast<void***>(client);
    reinterpret_cast<Notify>(table[19])(client, identities);
}
}

void NonRealTimeObserver::ApplySlots(NrtSlotTable* table, const std::vector<std::uint64_t>& ids) {
    std::vector<std::uint64_t> created;
    created.reserve(ids.size());
    for (std::vector<std::uint64_t>::const_iterator it = ids.begin(); it != ids.end(); ++it) {
        NrtChoicePrefix* record = findSlot(*table, *it);
        if (record) {
            if (!sub_14001fa10(record, sub_14072fd40(m_owner40e8))) {
                record->ClearDataAndIncrementCounter();
                if (m_unk4108 == 2) notifySlot(m_client40f8, *it);
            }
            continue;
        }
        NrtGlobalSlotTable* global = *reinterpret_cast<NrtGlobalSlotTable**>(
            static_cast<char*>(m_owner40e8) + 0x72c0);
        record = findSlot(*global, *it);
        if (record) {
            if (!sub_14001fa10(record, sub_14072fd40(m_owner40e8))) {
                record->ClearDataAndIncrementCounter();
                if (m_unk4108 == 2) notifySlot(m_client40f8, *it);
            }
            appendSlot(*table, *record);
        } else {
            NrtChoicePrefix fresh(*it, nullptr);
            appendSlot(*table, fresh);
            if (m_unk4108 == 2) notifySlot(m_client40f8, *it);
            created.push_back(*it);
        }
    }
    if (!created.empty() && m_unk4108 == 2) notifyNewSlots(m_client40f8, created);
}

}  // namespace Client
}  // namespace Agent
}  // namespace Game
}  // namespace XG
