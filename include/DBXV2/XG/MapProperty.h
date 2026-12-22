#pragma once
// The named values that a map file keeps for a node, a light, a joint or an
// action. Names of types and members are GUESSES.
#include "Eva/EmMath.h"

namespace XG {

// The head of a set of named values.
struct MapProperties {
    unsigned int GetKind() const { return m_kind & 0xffff0000; }

    int m_unknown0;
    unsigned int m_kind;  // +0x04, the high half says what the set describes
};

struct MapProperty {
    // The value follows the record at an offset; no value is offset 0.
    const void* GetData() const { return m_offset ? reinterpret_cast<const char*>(this) + m_offset : nullptr; }

    int m_unknown0;
    int m_unknown4;
    unsigned int m_offset;  // +0x08
};

const MapProperty* sub_14033e240(const MapProperties* properties, const char* name);  // finds a value, null if unknown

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

}  // namespace XG
