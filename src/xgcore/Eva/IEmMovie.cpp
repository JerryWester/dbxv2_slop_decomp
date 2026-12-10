#include "Eva/IEmMovie.h"
#include "XG/Heap.h"
#include <string.h>

namespace XG {
namespace Eva {

namespace {
class EmMovieImpl : public IEmMovie {
public:
    EmMovieImpl() { memset(m_data, 0, sizeof(m_data)); }
    virtual void vf08() override {}
    virtual void vf10() override {}
    unsigned char m_data[0x198];
};
}  // namespace

IEmMovie::IEmMovie() {}

IEmMovie::~IEmMovie() {}

unsigned int IEmMovie::GetPlayerNum() const {
    return 1;
}

ErrorCode IEmMovie::Create(const EmMovieCreateParameter& param) {
    (void)param;
    return static_cast<ErrorCode>(-2);
}

// NON_MATCHING: magic-static singleton uses TLS _Init_thread_epoch (SECREL gap)
// and opaque EmMovieImpl concrete layout/dtor.
IEmMovie* IEmMovie::GetInstance() {
    static EmMovieImpl s_instance;
    return &s_instance;
}

}  // namespace Eva
}  // namespace XG
