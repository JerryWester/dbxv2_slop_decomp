#include "Eva/EmSemaphore.h"
#include <windows.h>

namespace XG {
namespace Eva {

EmSemaphore::EmSemaphore(int initial_count, int maximum_count) {
    m_handle = CreateSemaphoreW(nullptr, initial_count, maximum_count, nullptr);
}

void EmSemaphore::Wait() { WaitForSingleObject(m_handle, INFINITE); }
void EmSemaphore::Wait(unsigned int milliseconds) { WaitForSingleObject(m_handle, milliseconds); }

}  // namespace Eva
}  // namespace XG
