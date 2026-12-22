#pragma once

namespace XG {
namespace Game {
namespace Common {
namespace Message {

struct MsgNameEntry {
    unsigned int offset;
    unsigned int length;
    unsigned int unk08;
    unsigned int unk0c;
};

struct MsgTextEntry {
    unsigned int offset;
    unsigned int unk04;
    unsigned int unk08;
    unsigned int unk0c;
};

struct MsgTextList {
    unsigned int count;
    unsigned int offset;
};

struct MsgData {
    unsigned short magic;              // +0x00
    unsigned short version;            // +0x02
    unsigned short header_size;        // +0x04
    unsigned char is_utf16;            // +0x06
    unsigned char pad07;               // +0x07
    unsigned int count;                // +0x08
    unsigned int name_table_offset;    // +0x0c
    unsigned int unk10;                // +0x10
    unsigned int text_table_offset;    // +0x14

    // Static accessors taking the table explicitly: the leaf bodies zero-extend
    // the index in place (mov edx, edx), which v141 only emits when the table
    // pointer is an ordinary parameter rather than an implicit `this`.
    static int IsValid(const MsgData* data, unsigned int size);  // GUESS, folded with 0x14001fa10: always 1
    static unsigned int GetCount(const MsgData* data);          // folded with 0x140043140
    static const void* GetName(const MsgData* data, unsigned int index);
    static int IsUtf16(const MsgData* data);
    static const wchar_t* GetTextW(const MsgData* data, const wchar_t* name, unsigned int sub_index);
    static const void* GetText(const MsgData* data, unsigned int index, unsigned int sub_index);
    static const char* GetTextA(const MsgData* data, const char* name, unsigned int sub_index);
    static unsigned int GetTextCount(const MsgData* data, unsigned int index);
    static unsigned int GetTextCountW(const MsgData* data, const wchar_t* name);
    static const char* ResolveTextA(const MsgData* data, const char* name, unsigned int sub_index);
    static const wchar_t* ResolveTextW(const MsgData* data, const wchar_t* name, unsigned int sub_index);
    static unsigned int FindPrefixA(const MsgData* data, const char* prefix);
    static unsigned int FindEntryA(const MsgData* data, const char* name);
    static unsigned int FindEntryW(const MsgData* data, const wchar_t* name);
};

class File {
public:
    File();
    virtual ~File();

    void Finalize();
    unsigned int GetCount() const;
    unsigned int GetTextCount(unsigned int index) const;
    unsigned int GetTextUnk0c(unsigned int index, unsigned int sub_index) const;
    unsigned int GetTextUnk0cA(const char* name, unsigned int sub_index) const;
    const void* GetText(unsigned int index, unsigned int sub_index) const;
    const char* ResolveTextA(const char* name, unsigned int sub_index) const;
    const wchar_t* ResolveTextW(const wchar_t* name, unsigned int sub_index) const;
    int IsLoaded() const;  // ICF 0x14024b8d0
    // The body ignores the size. Every call in the game sets it: to zero or to
    // the result of an earlier call (in Menu::EditComment the size of the loaded file).
    int Load(const void* data, unsigned int size);
    unsigned int FindEntryA(const char* name) const;
    unsigned int FindEntryW(const wchar_t* name) const;

private:
    const MsgData* m_data;  // +0x08
};

}  // namespace Message
}  // namespace Common
}  // namespace Game
}  // namespace XG
