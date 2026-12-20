#include "GE/Device.h"
#include "XG/Heap.h"

namespace XG {
namespace GE {

Engine* Engine::s_instance = nullptr;

Engine::Engine() {}

Engine::~Engine() {}

void Finalize() {
    if (Engine::s_instance) {
        Engine::s_instance->Finalize();
        delete Engine::s_instance;
        Engine::s_instance = nullptr;
    }
}

}  // namespace GE
}  // namespace XG
