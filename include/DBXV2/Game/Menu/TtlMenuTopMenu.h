#pragma once
#include "Game/Menu/OggyBaseSe.h"
#include "Game/Menu/CmnDialog.h"
#include <vector>

namespace XG { namespace Game { namespace Menu {
// Borrowed dispatch representation: function address and signed receiver delta.
// This preserves the observed 16-byte callback ABI without claiming the original
// nominal member-pointer type or initializing its unreviewed trailing word.
struct TopMenuCallbackPrefix {
    int (*call)(void* self, float elapsed);
    int receiver_delta;
    unsigned int opaque0c;
};
static_assert(sizeof(TopMenuCallbackPrefix) == 16, "observed callback stride");

// BaseSe0 and the accessed working prefix are reviewed. Complete construction,
// allocation/alignment, child APIs and callback-state semantics remain partial.
class TtlMenuTopMenu : public OggyBaseSe {
public:
    TtlMenuTopMenu(); // Unimplemented: child/service construction prerequisites.
    ~TtlMenuTopMenu() override;
    void vf09(float elapsed) override;
    void vf11(Eva::EmDrawContext* context) override;
    void vf14(const OggyEventPrefix* event) override;
    void vf15(const OggyEventPrefix* event) override;
    void vf17(const OggyEventPrefix* event) override;
private:
    int m_state1f0;
    int m_selection1f4;
    OggyBase* m_child1f8;
    OggyBase* m_child200;
    OggyBase* m_child208;
    OggyBase* m_child210;
    int m_value218;
    CmnDialog* m_dialog220;
    OggyBase* m_child228;
    OggyBase* m_child230;
    OggyBase* m_child238;
    OggyBase* m_child240;
    OggyBase* m_child248;
    int m_value250;
    OggyBase* m_child258;
    OggyBase* m_child260; // Not deleted by this destructor; ownership unresolved.
    int m_value268;
    // Observed trivial element strides only; nominal element types are guesses.
    std::vector<unsigned short> m_values270;
    int m_value288;
    std::vector<unsigned int> m_values290;
    int m_value2a8;
    int m_value2ac;
    OggyBase* m_child2b0;
    Battle::CharacterFileTable m_files2b8;
    OggyBase* m_child2d8;
    TopMenuCallbackPrefix m_callbacks2e0[28];
    OggyBase* m_child4a0; // Ownership unresolved; not deleted here.
    void* m_unknown4a8;
};
}}}
