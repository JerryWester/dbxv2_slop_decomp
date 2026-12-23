#pragma once

namespace XG {
class MapObject;
namespace Game {
namespace Battle {

// GUESS: names. One warp gate of the loaded stage: its map object and the
// state that it shows. 0x20 bytes.
struct StageGateMark {
    int m_state00;  // StageGateTable::State
    unsigned char m_unknown04[4];
    int m_changed08;
    unsigned char m_unknown0c[4];
    int m_unknown10;  // from StageGate +0x0c
    int m_unknown14;  // from StageGate +0x10
    MapObject* m_object18;
};
static_assert(sizeof(StageGateMark) == 0x20, "a gate of the stage");

// GUESS: names. The gate part of the battle's stage (battle system +0x4a68),
// a class whose other members are not known here.
class StageGateMarks {
public:
    // Closes or opens a gate, also on the map when it is in the loaded stage.
    void SetGate(int stage, int target, int state);      // 0x140266f40
    void SetState(const MapObject* object, int state);   // 0x14026d080

private:
    enum { kMarkCount = 9 };

    StageGateMark* FindMark(const MapObject* object) {
        for (int i = 0; i < sizeof(m_marks930) / sizeof(m_marks930[0]); ++i) {
            StageGateMark* mark = &m_marks930[i];
            if (GetObject(i) != nullptr && GetObject(i) == object) return mark;
        }
        return nullptr;
    }
    MapObject* GetObject(int index) {
        return index >= 0 && static_cast<unsigned int>(index) < kMarkCount ? m_marks930[index].m_object18 : nullptr;
    }

    unsigned char m_unknown000[0x930];
    StageGateMark m_marks930[kMarkCount];
};

}  // namespace Battle
}  // namespace Game
}  // namespace XG
