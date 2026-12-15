#pragma once
#include "XG/Heap.h"
#include <string>

namespace XG { namespace Game { namespace Corn { namespace Match {

// Slot signatures not used by current callers remain bounded placeholders.
class MemberInfo {
public:
    virtual ~MemberInfo();
    virtual void vf01() = 0; virtual void vf02() = 0; virtual void vf03() = 0;
    virtual void vf04() = 0; virtual void vf05() = 0; virtual void vf06() = 0;
    virtual int vf07() = 0; virtual void vf08() = 0; virtual void vf09() = 0;
};

class CMemberInfo : public MemberInfo {
public:
    CMemberInfo();
    CMemberInfo(const CMemberInfo& other);
    ~CMemberInfo() override;
    void vf01() override; void vf02() override; void vf03() override;
    void vf04() override; void vf05() override; void vf06() override;
    int vf07() override; void vf08() override; void vf09() override;
    virtual void vf10();

    // Existing CSession caller contracts retained unchanged; external bodies.
    void* GetKey() const;
    int GetTransIndex();
    int Fn9900();
    int Fn9910();
    int Fn9b70(int value);
    int Fn9b90(int value);

private:
    unsigned int m_value08;
    void* m_key10;
    unsigned int m_value18;
    unsigned int m_value1c;
    struct NamePayload {
        char name[0x81];
        unsigned char opaque[0x92];
    } m_profile20;                       // +0x20..+0x132
    std::string m_cached138;              // +0x138, fresh empty in both ctors
    unsigned __int64 m_value158;
    unsigned int m_value160;
    unsigned int m_value164;
    unsigned int m_value168;
    unsigned __int64 m_value170;
    unsigned int m_value178;
    int m_value17c;
    unsigned int m_value180;
    unsigned int m_value184;
    unsigned int m_value188;
    unsigned int m_value18c;
    unsigned int m_value190;
};

static_assert(sizeof(CMemberInfo) == 0x198, "observed member array stride");

}}}}
