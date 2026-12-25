#pragma once

namespace XG {
namespace Eva {
struct EMB_HEADER;
}

namespace Game {

// Three files that UserApp loads once and keeps for the menus. GUESS: that all
// three are archives; only the third is known to be one (Menu/RecordTop).
const Eva::EMB_HEADER* sub_1402cf5e0();
const Eva::EMB_HEADER* sub_1402cf5f0();
const Eva::EMB_HEADER* sub_1402cf600();  // the images of the marks

// Each keeps a copy of the data, or nothing when data is null.
void sub_1402cf610(const void* data, unsigned int size);  // for sub_1402cf5e0
void sub_1402cf690(const void* data, unsigned int size);  // for sub_1402cf5f0
void sub_1402cf710(const void* data, unsigned int size);  // for sub_1402cf600

void sub_1402cf590();  // frees the second and the third, not the first

}  // namespace Game
}  // namespace XG
