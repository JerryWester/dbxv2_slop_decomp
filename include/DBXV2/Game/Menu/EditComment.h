#pragma once
#include "Game/Menu/OggyBaseSe.h"
#include "Game/Common/Message/File.h"
#include <string>
#include <vector>

namespace XG { namespace Game { namespace Menu {
// Layout views: only string ownership and the observed record strides are
// recovered. The other eight bytes in each record have unknown meaning.
struct EditCommentEntry {
    unsigned char unknown00[8];
    std::wstring text;
};
struct EditCommentTextValue {
    std::wstring text;
    unsigned char unknown20[8];
};
struct EditCommentGroup {
    int value00;
    std::vector<EditCommentTextValue> values;
};
static_assert(sizeof(EditCommentEntry) == 0x28, "observed entry stride");
static_assert(sizeof(EditCommentTextValue) == 0x28, "observed vector stride");
static_assert(sizeof(EditCommentGroup) == 0x20, "observed group stride");

// Only the primary virtual-deletion interface is used by this lifetime scope.
class EditCommentOwned {
public:
    virtual ~EditCommentOwned();
};

// Required lifetime prefix only; construction, complete allocation/alignment,
// concrete children and the update/event interfaces remain unrecovered.
class EditComment : public OggyBaseSe {
public:
    ~EditComment() override;
    void vf09(float elapsed) override;
    void vf11(Eva::EmDrawContext* context) override;
    void vf17(const OggyEventPrefix* event) override;
private:
    unsigned char m_unknown1f0[0x98];
    EditCommentOwned* m_list288;
    EditCommentOwned* m_guide290;
    EditCommentEntry m_entries298[8];
    EditCommentGroup m_groups3d8[2];
    std::wstring m_text418;
    Battle::CharacterFileTable* m_files438;
    Common::Message::File m_message440;
    int m_value450;
    int m_value454;
};
}}}  // namespace XG::Game::Menu
