#pragma once
#include "Game/Menu/CmnDialog.h"
#include <vector>

namespace XG { namespace Game { namespace Menu {
// GUESS: name. One list entry of the server selection; both values go to the
// movie as they are.
struct ServerSelectItem {
    int first;
    int second;
};

// Server selection list (SERVERSELE.iggy). RTTI names OggyBaseSe as the direct base. Own
// virtuals: ??_G, vf09, vf11 and vf14. GUESS: method and member names.
class ServerSelectUI : public OggyBaseSe {
public:
    // current is the server in use, or negative when none is. selected is the
    // initial cursor; a negative value falls back to current.
    ServerSelectUI(std::vector<ServerSelectItem> servers, int current, int selected);  // 0x1405ea600
    ~ServerSelectUI() override;                        // inlined in ??_G 0x1405ea740
    void vf09(float elapsed) override;                 // 0x1405ea970
    void vf11(Eva::EmDrawContext* ctx) override;       // 0x1405ea910
    void vf14(const OggyEventPrefix* event) override;  // 0x1405ea7e0

    int GetSelected() const;                           // 0x1405ea950

private:
    std::vector<ServerSelectItem> m_servers;  // +0x1f0
    int m_current;                            // +0x208
    int m_decided;                            // +0x20c, choice reported by the movie, or -1
    int m_selected;                           // +0x210
    CmnDialog* m_dialog;                      // +0x218, asks before leaving the current server
};
static_assert(sizeof(ServerSelectUI) == 0x220, "server selection layout");
}}}  // namespace XG::Game::Menu
