#pragma once
#include "XG/Api.h"

namespace XG {
namespace Eva {

// Linear congruential generator (Numerical Recipes constants) with the
// halves of the result swapped.
class XGCORE_API EmRandom {
public:
    EmRandom();
    explicit EmRandom(unsigned int seed);
    virtual ~EmRandom();

    virtual void SetSeed(unsigned int seed);
    virtual unsigned int GetSeed() const;
    virtual unsigned int GetInt() const;
    virtual float GetFlt() const;

    mutable unsigned int m_seed;  // 0x08
};

#ifdef XGCORE_EXPORTS
// Link-time inlining puts these into every user inside xgcore; the game imports them.
inline EmRandom::EmRandom() : m_seed(0) {}
inline EmRandom::~EmRandom() {}
#endif

}  // namespace Eva
}  // namespace XG
