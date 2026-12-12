#pragma once
#include "Game/Menu/OggyBase.h"
#include "Job/Helper.h"

namespace XG { namespace Game { namespace Menu {
// RTTI identifies Menu::OggyBase directly. Derived LoadVsGBB places its first
// member at1f0, bounding this working view. The common parent supplies the
// reviewed multiple-inheritance shape; its Helper mirror and the full original
// allocation/alignment and nominal APIs remain partial.
class Load : public OggyBase {
public:
    Load(int file_count, int slot_count);
    ~Load() override;  // 0x140667930; retail calls it from every derived destructor
    void vf11(Eva::EmDrawContext* context) override; // Shared external entry.
    void vf13(const OggyEventPrefix* event) override; // Shared external entry; nominal contract partial.
    void vf16(const OggyEventPrefix* event) override; // Folded external no-op.
    void vf17(const OggyEventPrefix* event) override; // Folded external no-op.
    virtual void vf18(); // External no-op, called once by vf21.
    virtual void vf19(Job::HandlePrefix* job);
    virtual void vf20(Eva::EmDrawContext* context);
    virtual void vf21();
    virtual int vf22();

    int TestFlags(int mask) const; // GUESS: name.
    void SetFlags(int mask, int enabled); // GUESS: name.
    // GUESS: name. Borrowed Job::QueuePrefix; the full queue API is unknown.
    void SubmitDraw(void* queue);
private:
    struct FieldView {
        unsigned char unknown00[8];
        int flags;
        unsigned char unknown0c[0x0c];
    } m_load_fields;
};
}}}
