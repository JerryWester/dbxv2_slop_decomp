#pragma once

namespace XG { namespace Game { namespace Battle {

class CharacterFileHandle;
class GBBItemMapOwnedResource;

// Minimum caller/lifetime view from seven bounded roots and self-only RTTI.
// The stores reach +0x28..0x2b; sizeof includes C++ alignment padding and is
// not evidence for the original allocation extent or the complete class API.
class GBBItemMap {
public:
    GBBItemMap();
    virtual ~GBBItemMap();
    virtual void vf01();
    virtual void vf02();
    virtual void vf03();
    virtual void vf04(float value);

private:
    int m_word08;
    unsigned int m_padding0c;
    CharacterFileHandle* m_file10;
    void* m_resource18;
    GBBItemMapOwnedResource* m_owned20;
    int m_word28;
};

static_assert(sizeof(GBBItemMap) == 0x30, "minimum aligned caller view only");

}}}
