#pragma once
#include "XG/Api.h"
#include "XG/ErrorCode.h"

namespace XG {
namespace Eva {

struct EmMovieCreateParameter;

class XGCORE_API IEmMovie {
public:
    IEmMovie();
    virtual ~IEmMovie();                                                   // [0] +0x00
    virtual void vf08() = 0;                                               // [1] +0x08
    virtual void vf10() = 0;                                               // [2] +0x10
    virtual void* vf18() { return nullptr; }                               // [3] +0x18
    virtual unsigned int GetPlayerNum() const;                             // [4] +0x20
    virtual ErrorCode Create(const EmMovieCreateParameter& param);         // [5] +0x28

    static IEmMovie* GetInstance();
};

}  // namespace Eva
}  // namespace XG
