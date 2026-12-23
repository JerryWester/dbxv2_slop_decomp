#pragma once
// The named values that a map file keeps for a node, a light, a joint or an
// action. Names of types and members are GUESSES.
#include "Eva/EmMath.h"

namespace XG {

struct MapEventData;  // XG/MapNode.h

// A set of named values. The high half of `m_kind` says what it describes.
struct MapProperties {
    unsigned int GetKind() const { return m_kind & 0xffff0000; }

    int m_unknown0;
    unsigned int m_kind;    // +0x04
    int m_num;              // +0x08
    unsigned int m_offset;  // +0x0c, of the values
};
static_assert(sizeof(MapProperties) == 0x10, "MapProperties");

struct MapProperty {
    // The value follows the record at an offset; no value is offset 0.
    const void* GetData() const { return m_offset ? reinterpret_cast<const char*>(this) + m_offset : nullptr; }

    const char* GetName() const { return m_name_offset ? reinterpret_cast<const char*>(this) + m_name_offset : nullptr; }
    int IsString() const { return (m_type & 0x1ff) == 6; }

    unsigned int m_name_offset;  // +0x00, from the start of the record
    unsigned int m_type;         // +0x04
    unsigned int m_offset;       // +0x08
};

const MapProperty* sub_14033e240(const MapProperties* properties, const char* name);  // finds a value, null if unknown

const MapProperty* sub_14033e1c0(const MapProperties* properties, int index);           // a value by its place
int sub_14033e2c0(const MapProperties* properties, const char* name);                   // the place of a value
const MapProperties* sub_14033e370(const MapEventData* data, const char* name, const MapProperties* last);  // finds a set

extern const char* g_14148a240;  // points to an empty string

inline float GetMapFloat(const MapProperties* properties, const char* name, float fallback) {
    const MapProperty* property = sub_14033e240(properties, name);
    return property ? *static_cast<const float*>(property->GetData()) : fallback;
}

inline int GetMapInt(const MapProperties* properties, const char* name, int fallback) {
    const MapProperty* property = sub_14033e240(properties, name);
    return property ? *static_cast<const int*>(property->GetData()) : fallback;
}

inline const char* GetMapString(const MapProperties* properties, const char* name, const char* fallback) {
    const MapProperty* property = sub_14033e240(properties, name);
    if (property) {
        const char* text = static_cast<const char*>(property->GetData());
        if (text) return text;
        return g_14148a240;
    }
    return fallback;
}

inline Eva::EmVector GetMapVector(const MapProperties* properties, const char* name, const Eva::EmVector& fallback) {
    const MapProperty* property = sub_14033e240(properties, name);
    const float* value = property ? static_cast<const float*>(property->GetData()) : nullptr;
    return property ? Eva::EmVector(value[0], value[1], value[2], value[3]) : fallback;
}

inline int GetMapInt(const MapProperties* properties, int index) {
    return *static_cast<const int*>(sub_14033e1c0(properties, index)->GetData());
}

inline float GetMapFloat(const MapProperties* properties, int index) {
    return *static_cast<const float*>(sub_14033e1c0(properties, index)->GetData());
}

inline const char* GetMapString(const MapProperties* properties, int index) {
    const char* text = static_cast<const char*>(sub_14033e1c0(properties, index)->GetData());
    if (text) return text;
    return g_14148a240;
}

inline Eva::EmVector GetMapVector(const MapProperties* properties, int index) {
    const float* value = static_cast<const float*>(sub_14033e1c0(properties, index)->GetData());
    return Eva::EmVector(value[0], value[1], value[2], value[3]);
}

}  // namespace XG
