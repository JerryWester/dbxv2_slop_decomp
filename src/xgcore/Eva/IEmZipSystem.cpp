#include "Eva/IEmZipSystem.h"
#include "XG/Heap.h"

namespace XG {
namespace Eva {

namespace {
struct EmZipSystemImpl {
    void ReleaseJob(IEmZip* job);  // sub_18009f400

    unsigned char unk00[0x28];
    int process_size;   // 0x28
    int progress_size;  // 0x2c
};
}  // namespace

extern "C" EmZipSystemImpl* sub_18009f280();
extern "C" IEmZip* sub_18009f110();
extern "C" void sub_18009f4d0(EmZipSystemImpl* sys);

IEmZipSystem::IEmZipSystem() {}

IEmZipSystem::~IEmZipSystem() {}

EmResult IEmZipSystem::Initialize() {
    sub_18009f280();
    return static_cast<EmResult>(0);
}

IEmZip* IEmZipSystem::CreateJob() {
    sub_18009f280();
    return sub_18009f110();
}

void IEmZipSystem::ReleaseJob(IEmZip* job) {
    sub_18009f280()->ReleaseJob(job);
}

void IEmZipSystem::Execute() {
    EmZipSystemImpl* sys = sub_18009f280();
    sub_18009f4d0(sys);
}

int IEmZipSystem::GetProcessSize() {
    return sub_18009f280()->process_size;
}

int IEmZipSystem::GetProgressSize() {
    return sub_18009f280()->progress_size;
}

void IEmZipSystem::ResetProgress() {
    sub_18009f280();
}

}  // namespace Eva
}  // namespace XG
