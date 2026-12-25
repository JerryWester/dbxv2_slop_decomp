#include "Eva/IEmMovie.h"
#include "Eva/EmMoviePlayer.h"

namespace XG {
namespace Eva {

IEmMovie::IEmMovie() {}

IEmMovie::~IEmMovie() {}

unsigned int IEmMovie::GetPlayerNum() const {
    return 1;
}

ErrorCode IEmMovie::Create(const EmMovieCreateParameter& param) {
    (void)param;
    return static_cast<ErrorCode>(-2);
}

// NON_MATCHING: same stores and calls; the order of the checks of the static
// object differs in all functions of this kind in the DLL.
IEmMovie* IEmMovie::GetInstance() {
    static EmMoviePlayer s_instance;
    return &s_instance;
}

}  // namespace Eva
}  // namespace XG
