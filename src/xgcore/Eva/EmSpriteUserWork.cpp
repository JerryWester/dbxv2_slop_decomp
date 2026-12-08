#include "Eva/EmSpriteUserWork.h"

#include <cstring>

namespace XG {
namespace Eva {

const int EmSpriteUserWork::BUFFER_SIZE;

EmSpriteUserWork::EmSpriteUserWork() {
    m_function.id = 0;
}

void EmSpriteUserWork::Initialize() {
    SetFunc(-1, 0, 0, 0);
    std::memset(m_buffer, 0, sizeof(m_buffer));
}

void EmSpriteUserWork::SetFunc(int id, int parameter0, int parameter1, int parameter2) {
    m_function.id = id;
    m_function.parameters[0] = parameter0;
    m_function.parameters[1] = parameter1;
    m_function.parameters[2] = parameter2;
}

void EmSpriteUserWork::SetFunc(const EMS_FUNCTION* function) {
    SetFunc(function->id, function->parameters[0], function->parameters[1], function->parameters[2]);
}

int EmSpriteUserWork::GetFuncParameter(unsigned int index) const {
    return m_function.parameters[index];
}

}  // namespace Eva
}  // namespace XG
