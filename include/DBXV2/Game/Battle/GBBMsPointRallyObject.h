#pragma once
#include "Game/Battle/GBBMsObject.h"

namespace XG { namespace Game { namespace Battle {

// Only the observed virtual deleting-lifetime slot is declared. The concrete
// resource type, other methods and provider implementation remain unknown.
class PointRallyOwnedResource {
public:
    virtual ~PointRallyOwnedResource();
};

// Minimum constructor/destructor view, not a recovered allocation contract.
// Field names record offsets; their gameplay meaning remains unknown.
class GBBMsPointRallyObject : public GBBMsObject {
    friend class GBBMissionPointRally; // #1233 caller ABI access view; original visibility unknown
public:
    explicit GBBMsPointRallyObject(void* context);
    ~GBBMsPointRallyObject() override;
private:
    void* m_context30;
    unsigned __int64 m_opaque38[4];
    short m_word58;
    signed char m_byte5a;
    unsigned char m_padding5b;
    unsigned int m_word5c;
    int m_word60;
    unsigned int m_word64;
    int m_word68;
    signed char m_byte6c;
    unsigned char m_padding6d[3];
    unsigned int m_word70;
    unsigned int m_padding74;
    PointRallyOwnedResource* m_owned78;
};

static_assert(sizeof(GBBMsPointRallyObject) == 0x80, "minimum observed lifetime view");

}}}
