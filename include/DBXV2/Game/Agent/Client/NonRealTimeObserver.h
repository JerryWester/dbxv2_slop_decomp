#pragma once
#include "XG/Heap.h"

#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <string>
#include <vector>

namespace XG {
namespace Game {
namespace Agent {
namespace Client {

// An int pair seeded from its own address and a value.
struct NrtSeededInt {
    explicit NrtSeededInt(int value) {
        m_value = m_check = static_cast<int>(reinterpret_cast<std::intptr_t>(this)) ^ value;
    }
    int Get() const {
        if (m_value != m_check) std::abort();
        return m_value ^ static_cast<int>(reinterpret_cast<std::intptr_t>(this));
    }
    int m_value;
    int m_check;
};

// GUESS names; these are observed member and update-record prefixes only.
struct NrtSeeded64 {
    NrtSeeded64() = default;
    explicit NrtSeeded64(std::uint64_t value) { Set(value); }
    std::uint64_t Get() const {
        if (m_value != m_check) std::abort();
        return m_value ^ reinterpret_cast<std::uintptr_t>(this);
    }
    void Set(std::uint64_t value) {
        m_value = m_check = value ^ reinterpret_cast<std::uintptr_t>(this);
    }
    std::uint64_t m_value;
    std::uint64_t m_check;
};
struct NrtRowE0 {
    unsigned char m_unknown00[0x90];
    NrtSeeded64 m_key90;
    unsigned char m_unknowna0[0x20];
    int m_idc0;
    unsigned char m_unknownc4[4];
    int m_valuec8;
    unsigned char m_unknowncc[0x14];
};
struct NrtUpdate32 { NrtSeededInt m_id; NrtSeededInt m_value; };
struct NrtUpdate64 {
    NrtSeededInt m_id;
    NrtSeeded64 m_value;
    unsigned char m_unknown18[0x10];
};
// Only observed storage groups are named; their application meanings are unknown.
struct NrtChoicePayload {
    void Initialize();
    void Assign(const NrtChoicePayload& other);
    unsigned char m_head00[0x18];
    std::uint32_t m_word18;
    std::uint16_t m_word1c;
    unsigned char m_data1e[0x30];
    std::uint16_t m_word4e;
    std::uint32_t m_word50;
    std::uint16_t m_word54;
    // +0x56..0x57 are padding, untouched by construction and assignment.
    std::uint32_t m_word58;
};
// Construction clears the whole word; the prefix copy transfers its halves.
union NrtChoiceWordsC0 {
    std::uint64_t m_whole;
    struct { std::uint32_t m_first, m_second; } m_words;
};
// The0xc8-byte prefix also exists independently in slot tables. A nonvirtual
// base shares its storage/operations with the larger record; original source
// inheritance versus composition is not established.
struct NrtChoicePrefix {
    NrtChoicePrefix() = default;  // shared storage; concrete records set defaults
    // A nonempty label must provide16 readable bytes; no strlen is performed.
    NrtChoicePrefix(std::uint64_t identity, const char* label);
    NrtChoicePrefix& AssignPrefix(const NrtChoicePrefix& other);
    void ClearDataAndIncrementCounter();
    unsigned char m_unknown00[0x11];
    unsigned char m_data11[0x82];
    unsigned char m_flag93;
    unsigned char m_unknown94[4];
    NrtSeeded64 m_key98;
    std::uint64_t m_ida8;
    std::uint64_t m_wordb0;
    std::uint64_t m_wordb8;
    NrtChoiceWordsC0 m_wordc0;
};
// The independently default-constructed table entry shares the prefix layout.
// Its ordinary constructor remains separate; full records initialize their
// shared prefix directly. Original class hierarchy/names remain unproven.
struct NrtSlotRecord : NrtChoicePrefix {
    NrtSlotRecord();  // 0x14071e830
};
static_assert(sizeof(NrtSlotRecord) == 0xc8, "observed table-entry stride");
struct NrtChoiceRecord : NrtChoicePrefix {
    NrtChoiceRecord();  // 0x14071a9a0; initializes only the observed fields
    NrtChoiceRecord& Assign(const NrtChoiceRecord& other);  // 0x14071fd40
    int IsUnavailableA() const;  // 0x140725eb0: unsigned status range10..14
    int IsUnavailableB() const;  // 0x140725cd0: status99
    NrtChoicePayload m_payloadc8;
    int m_status124;
};
struct NrtModeTarget { void SetMode(int mode); };  // sub_1407280f0
union NrtModeSlot {
    std::uint64_t m_whole;
    struct { int m_value; unsigned int m_reserved; } m_words;
};
static_assert(sizeof(NrtRowE0) == 0xe0, "observed row stride");
static_assert(sizeof(NrtUpdate32) == 0x10, "observed checked pair");
static_assert(sizeof(NrtUpdate64) == 0x28, "observed update stride");
static_assert(sizeof(NrtChoicePrefix) == 0xc8, "observed standalone prefix stride");
static_assert(offsetof(NrtChoicePrefix, m_ida8) == 0xa8, "prefix identity");
static_assert(sizeof(NrtChoiceRecord) == 0x128, "observed choice stride");
static_assert(sizeof(NrtChoicePayload) == 0x5c, "observed payload extent");
static_assert(offsetof(NrtChoicePayload, m_word58) == 0x58, "payload padding");
static_assert(offsetof(NrtChoiceRecord, m_key98) == 0x98, "checked record key");
static_assert(offsetof(NrtChoiceRecord, m_data11) == 0x11, "fixed byte block");
static_assert(offsetof(NrtChoiceRecord, m_wordc0) == 0xc0, "mixed-width word");
static_assert(sizeof(NrtChoiceWordsC0) == 8, "whole-word initialization");
static_assert(offsetof(NrtChoiceRecord, m_payloadc8) == 0xc8, "record payload");
static_assert(offsetof(NrtChoiceRecord, m_status124) == 0x124, "record status");
static_assert(offsetof(NrtRowE0, m_key90) == 0x90, "checked row key");
static_assert(offsetof(NrtRowE0, m_idc0) == 0xc0, "row id");
static_assert(offsetof(NrtRowE0, m_valuec8) == 0xc8, "row value");
static_assert(offsetof(NrtChoiceRecord, m_ida8) == 0xa8, "choice identity");
static_assert(offsetof(NrtUpdate64, m_value) == 8, "checked update value");

class NrtClient {
public:
    virtual ~NrtClient() {}
    virtual void vf01() = 0;
    virtual void Stop() = 0;  // [2] +0x10
};

// Member boundaries follow the constructor (0x1406fc4a0): each out-of-line
// member constructor call and each EH unwind state marks one member. Member
// types whose unwind action differs from the cleanup the destructor inlines
// are modelled as composites (NrtBox*) or as containers whose inline
// destructor calls an out-of-line release (NrtVec*). Contents are opaque.

struct NrtSub0008 {
    NrtSub0008();  // sub_14071cf40
    void Reset();  // sub_140722ef0
    NrtModeTarget* ResolveModeTarget(void* context);  // sub_140723a70
    unsigned char m_data[0x2b0];
    int m_count2b0;
    unsigned char m_unknown2b4[0x14];
    int m_kind2c8;
    unsigned char m_unknown2cc[4];
};

struct NrtSub02D8 {
    NrtSub02D8();  // sub_14071cae0
    void Reset();  // sub_140722ea0
    unsigned char m_data[0x568];
};

// Three instances; Finalize reinitializes the order table and count inline.
struct NrtSlotTable {
    NrtSlotTable();  // sub_1406fc430
    NrtSlotRecord m_records[20];
    unsigned char m_order[0x14];  // +0xfa0
    unsigned char m_count;        // +0xfb4
    unsigned char m_pad[3];
};

// Observed prefix of the global table reached through owner+0x72c0; its full
// containing class, lifetime and application meanings remain unreviewed.
struct NrtGlobalSlotTable {
    NrtSlotRecord m_records[128];
    unsigned char m_order[128];
    unsigned char m_count;
};
static_assert(sizeof(NrtSlotTable) == 0xfb8, "local slot-table extent");
static_assert(offsetof(NrtSlotTable, m_order) == 0xfa0, "local order");
static_assert(offsetof(NrtSlotTable, m_count) == 0xfb4, "local count");
static_assert(offsetof(NrtGlobalSlotTable, m_order) == 0x6400, "global order");
static_assert(offsetof(NrtGlobalSlotTable, m_count) == 0x6480, "global count");

struct NrtSub3768 {
    NrtSub3768();       // sub_1406e4ee0
    void Reset();       // sub_1406f2ac0
    ~NrtSub3768();      // sub_1406e5350
    void Flush();       // sub_1406eb5b0
    unsigned char m_data[0x18];
};

struct NrtSub3780 {
    NrtSub3780();       // sub_14071b630
    void Reset();       // sub_140722b70
    ~NrtSub3780();      // sub_1406c0550
    unsigned char m_data[0x20];
};

struct NrtSub37A0 {
    NrtSub37A0() : m_begin(nullptr), m_end(nullptr), m_cap(nullptr) {}
    ~NrtSub37A0();      // sub_1403c7000
    void Clear() { m_end = m_begin; }
    NrtRowE0* m_begin;
    NrtRowE0* m_end;
    NrtRowE0* m_cap;
};

// Containers whose destructor is inline around an out-of-line release.
#define XG_NRT_VEC(Name, release)                                          \
    struct Name {                                                          \
        Name() : m_begin(nullptr), m_end(nullptr), m_cap(nullptr) {}       \
        ~Name() { Release(); }                                             \
        void Release(); /* release */                                      \
        void* m_begin;                                                     \
        void* m_end;                                                       \
        void* m_cap;                                                       \
    };
XG_NRT_VEC(NrtVec6CE580, sub_1406ce580)
XG_NRT_VEC(NrtVecF3920, sub_1400f3920)
XG_NRT_VEC(NrtVec6CE600, sub_1406ce600)
XG_NRT_VEC(NrtVec6CE720, sub_1406ce720)
#undef XG_NRT_VEC

struct NrtSub3E8B0 {
    NrtSub3E8B0();   // sub_14071b360
    ~NrtSub3E8B0();  // 0x14003e8b0
    unsigned char m_data[0x70];
};
struct NrtSub6BD060 {
    ~NrtSub6BD060() { Release(); }
    void Release();  // sub_1406bd060
    unsigned char m_data[0x28];
};
struct NrtSub6C0890 {
    NrtSub6C0890();   // sub_14071ec50
    ~NrtSub6C0890();  // sub_1406c0890
    unsigned char m_data[0x28];
};
struct NrtSub6C06E0 {
    NrtSub6C06E0();   // sub_14071c410
    ~NrtSub6C06E0();  // sub_1406c06e0
    unsigned char m_data[0x20];
};
struct NrtSub6CE4C0 {
    ~NrtSub6CE4C0() { Release(); }
    void Release();  // sub_1406ce4c0
    unsigned char m_data[0x20];
};
struct NrtSub577F0 {
    ~NrtSub577F0() { Release(); }
    void Release();  // 0x1400577f0
    unsigned char m_data[0x18];
};
struct NrtSub6CE830 {
    ~NrtSub6CE830() { Release(); }
    void Release();  // sub_1406ce830
    unsigned char m_data[0x20];
};
struct NrtSub51CCB0 {
    ~NrtSub51CCB0() { Release(); }
    void Release();  // sub_14051ccb0
    unsigned char m_data[0x58];
};
struct NrtSub390DA0 {
    ~NrtSub390DA0() { Release(); }
    void Release();  // sub_140390da0
    unsigned char m_data[0x60];
};
struct NrtSub6CE7A0 {
    ~NrtSub6CE7A0() { Release(); }
    void Release();  // sub_1406ce7a0
    unsigned char m_data[0x18];
};
struct NrtSub5EAFC0 {
    NrtSub5EAFC0();   // sub_14071b800
    ~NrtSub5EAFC0();  // sub_1405eafc0
    unsigned char m_data[0x78];
};
struct NrtSub6C0860 {
    NrtSub6C0860();   // sub_14071e490
    ~NrtSub6C0860();  // sub_1406c0860
    unsigned __int64 m_data[0x68 / 8];
};

// Trivially destructible members with out-of-line constructors.
struct NrtPod3858 { NrtPod3858(); unsigned char m_data[0x28]; };  // sub_14071f040
struct NrtPod3C6C { NrtPod3C6C(); unsigned char m_data[0x14]; };  // sub_14071bd80
struct NrtPod3E60 { NrtPod3E60(); unsigned char m_data[0x28]; };  // sub_14071b730
struct NrtPod3FE8 { NrtPod3FE8(); unsigned char m_data[0x10]; };  // sub_14071bec0
struct NrtPod4018 { NrtPod4018(); unsigned char m_data[0x20]; };  // sub_14071dfb0
struct NrtPod4128 { NrtPod4128(); unsigned char m_data[0x08]; };  // sub_14071df60

struct NrtBox3828 {  // unwind 0x1406c0120
    NrtBox3828();  // sub_14071aa10
    std::vector<NrtChoiceRecord> m_vec;
    NrtSeeded64 m_key18;
    NrtSeededInt m_selected28;
    NrtBox3828& Replace(const void* source);  // 0x14071fde0; source is another NrtBox3828
    void SetSelected(int index);      // sub_140727f60
};
struct NrtBox38D0 {  // unwind 0x1406c0a30
    NrtBox38D0();  // sub_14071f110
    void* m_unk00;
    NrtSub6BD060 m_sub08;
};
struct NrtBox3928 {  // unwind 0x14062cd40
    NrtBox3928();  // sub_14071eb00
    std::string m_text00;
    std::string m_text20;
    std::string m_text40;
    unsigned char m_data60[0x80];
};
struct NrtBox3A08 {  // unwind 0x140401b20
    NrtBox3A08();  // sub_14071aa90
    void* m_unk00;
    std::string m_text08;
    std::string m_text28;
    unsigned char m_data48[0x10];
};
struct NrtBox3AF8 {  // unwind 0x1406c0510
    NrtBox3AF8();  // sub_14071b590
    unsigned char m_data00[0x10];
    NrtVecF3920 m_vec10;
    unsigned char m_data28[0x18];
    std::string m_text40;
    unsigned char m_data60[0x50];
    NrtSub6CE4C0 m_subb0;
    unsigned char m_datad0[0x18];
};
struct NrtTaggedText {  // unwind 0x140263260
    NrtTaggedText() {
        m_kind = 3;
        m_text.clear();
    }
    int m_kind;
    std::string m_text;
};
struct NrtText {  // unwind 0x140049450
    NrtText() { m_text.clear(); }
    std::string m_text;
};
struct NrtBox3C80 {  // unwind 0x1406c05d0
    NrtBox3C80();  // sub_14071b9c0
    unsigned char m_data00[0x68];
    NrtSub577F0 m_sub68;
    NrtSub6CE830 m_sub80;
};
struct NrtBox3D40 {  // unwind 0x1400ed930
    NrtBox3D40();  // sub_14071baa0
    void* m_unk00;
    NrtSub577F0 m_sub08;
    unsigned char m_data20[0x18];
};
struct NrtBox3D90 {  // unwind 0x1406c0600
    NrtBox3D90();  // sub_14071bb50
    NrtSub51CCB0 m_sub;
};
struct NrtBox3DE8 {  // unwind 0x1406c0620
    NrtBox3DE8();  // sub_14071bc70
    NrtSub390DA0 m_sub;
};
struct NrtBox3FF8 {  // unwind 0x1406c06b0
    NrtBox3FF8();  // sub_14071b630 (identical-code folded with NrtSub3780's)
    void* m_unk00;
    NrtSub6CE7A0 m_sub08;
};
struct NrtTextPair {  // unwind 0x1402ad010
    std::string m_first;
    std::string m_second;
};

struct NrtListNode {
    NrtListNode() { Reset(); }
    void Reset() {
        m_prev = this;
        m_next = this;
    }
    NrtListNode* m_next;
    NrtListNode* m_prev;
};

struct NrtRecord84 {
    unsigned char m_data[0x84];
};

class NonRealTimeObserver {
public:
    NonRealTimeObserver(void* owner, void* context);
    virtual ~NonRealTimeObserver();
    void Finalize();
    // GUESS names; the payload and service meanings remain partly opaque.
    void ReplaceChoices(const void* source, int shuffle);
    void SetMode(int mode);
    void UpdateValue(const NrtUpdate32* update);
    void UpdateKeys(const std::vector<NrtUpdate64>& updates);
    void RefreshCategory(int category, const std::vector<std::uint64_t>& ids);
    void FlushPending();
    std::uint64_t ReadContextValue() const;  // 0x1406fe0c0; validated address-encoded value

private:
    void ApplySlots(NrtSlotTable* table, const std::vector<std::uint64_t>& ids);  // sub_140704800
    NrtSub0008 m_sub0008;                 // +0x0008
    NrtSub02D8 m_sub02d8;                 // +0x02d8
    NrtSlotTable m_slots0840;             // +0x0840
    NrtSlotTable m_slots17f8;             // +0x17f8
    NrtSlotTable m_slots27b0;             // +0x27b0
    NrtSub3768 m_sub3768;                 // +0x3768
    NrtSub3780 m_sub3780;                 // +0x3780
    NrtSub37A0 m_sub37a0;                 // +0x37a0
    NrtSub3E8B0 m_sub37b8;                // +0x37b8
    NrtBox3828 m_box3828;                 // +0x3828
    NrtPod3858 m_pod3858;                 // +0x3858
    NrtPod3858 m_pod3880;                 // +0x3880
    NrtPod3858 m_pod38a8;                 // +0x38a8
    NrtBox38D0 m_box38d0;                 // +0x38d0
    NrtSub6C0890 m_sub3900;               // +0x3900
    NrtBox3928 m_box3928;                 // +0x3928
    NrtBox3A08 m_box3a08;                 // +0x3a08
    NrtBox3A08 m_box3a60;                 // +0x3a60
    NrtSub6C06E0 m_sub3ab8;               // +0x3ab8
    NrtSub6C06E0 m_sub3ad8;               // +0x3ad8
    NrtBox3AF8 m_box3af8;                 // +0x3af8
    void* m_unk3be0;                      // +0x3be0
    int m_unk3be8;                        // +0x3be8
    NrtTaggedText m_tagged3bf0;           // +0x3bf0
    NrtText m_text3c18;                   // +0x3c18
    void* m_ref3c38;                      // +0x3c38
    NrtText m_text3c40;                   // +0x3c40
    void* m_ref3c60;                      // +0x3c60
    int m_unk3c68;                        // +0x3c68
    NrtPod3C6C m_pod3c6c;                 // +0x3c6c
    NrtBox3C80 m_box3c80;                 // +0x3c80
    int m_unk3d20;                        // +0x3d20
    NrtVec6CE580 m_vec3d28;               // +0x3d28
    NrtBox3D40 m_box3d40;                 // +0x3d40
    NrtVecF3920 m_vec3d78;                // +0x3d78
    NrtBox3D90 m_box3d90;                 // +0x3d90
    NrtBox3DE8 m_box3de8;                 // +0x3de8
    NrtVec6CE600 m_vec3e48;               // +0x3e48
    NrtPod3E60 m_pod3e60;                 // +0x3e60
    NrtVec6CE720 m_vec3e88;               // +0x3e88
    NrtBox3D90 m_box3ea0;                 // +0x3ea0
    NrtSub5EAFC0 m_sub3ef8;               // +0x3ef8
    NrtSub5EAFC0 m_sub3f70;               // +0x3f70
    NrtPod3FE8 m_pod3fe8;                 // +0x3fe8
    NrtBox3FF8 m_box3ff8;                 // +0x3ff8
    NrtPod4018 m_pod4018;                 // +0x4018
    int m_unk4038;                        // +0x4038
    NrtSub6C0860 m_sub4040;               // +0x4040
    NrtTextPair m_texts40a8;              // +0x40a8
    void* m_owner40e8;                    // +0x40e8
    void* m_context40f0;                  // +0x40f0
    NrtClient* m_client40f8;              // +0x40f8
    NrtSeededInt m_seed4100;              // +0x4100
    int m_unk4108;                        // +0x4108
    int m_unk410c;                        // +0x410c
    std::vector<NrtRecord84> m_records4110;  // +0x4110
    NrtPod4128 m_pod4128;                 // +0x4128
    NrtSeeded64 m_context4130;            // +0x4130, checked64-bit value
    NrtListNode m_list4140;               // +0x4140; self-paired storage, role unreviewed
    void* m_unk4150;                      // +0x4150
    NrtSeededInt m_seed4158;              // +0x4158
    NrtModeSlot m_unk4160;                      // +0x4160
    int m_unk4168;                        // +0x4168
};

}  // namespace Client
}  // namespace Agent
}  // namespace Game
}  // namespace XG

#ifdef _MSC_VER
// The observed SDK providers stay out of line. Their implementations remain
// external; this does not recover the record's implicit-copy API.
extern template void std::vector<XG::Game::Agent::Client::NrtChoiceRecord>::_Tidy();
extern template void std::vector<XG::Game::Agent::Client::NrtChoiceRecord>::_Reallocate_exactly(std::size_t);
extern template void std::vector<XG::Game::Agent::Client::NrtChoiceRecord>::_Assign_range<XG::Game::Agent::Client::NrtChoiceRecord*>(
    XG::Game::Agent::Client::NrtChoiceRecord*, XG::Game::Agent::Client::NrtChoiceRecord*, std::forward_iterator_tag);
#endif
