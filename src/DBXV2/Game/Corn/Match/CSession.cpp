#include "Game/Corn/Match/CSession.h"

namespace XG {
namespace Game {
namespace Corn {
namespace Match {

extern void sub_140761020(CSession* self);
extern void sub_140758390(void* manager, CSession* self);

CSession::~CSession() {
    sub_140761020(this);
    sub_140758390(m_manager728, this);
}

}  // namespace Match
}  // namespace Corn
}  // namespace Game
}  // namespace XG
