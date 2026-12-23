// The named values of a map file: readers, and the private copy that a node or
// an object gets when some of its values change while the game runs. Names of
// types and members are GUESSES.
#include "XG/MapProperty.h"

#include <string.h>

#include <vector>

#include "XG/HeapManager.h"
#include "XG/MapNode.h"

namespace XG {

extern const char* dat_1414951f8;  // points to an empty string

namespace {

enum { kChangeable = 0x40000000 };  // the value changes while the game runs

// A value that is only set at run time: an object of the game and the one that takes it back (MapEvent.cpp has
// the same pair as MapPointerSlot and IPointerDeleteFunctor).
struct MapPointerOwner {
    virtual ~MapPointerOwner();
    virtual void Release(void* value);
};
struct MapPointerValue {
    void Clear() {
        MapPointerOwner* owner = m_owner;
        if (owner) {
            if (m_value) owner->Release(m_value);
            delete owner;
            m_owner = nullptr;
        }
        m_value = nullptr;
    }

    void* m_value;
    MapPointerOwner* m_owner;
};
struct MapVectorValue {
    float m_values[4];
};

inline const char* GetName(const MapProperties* properties) {
    const unsigned int offset = properties->m_unknown0;
    return offset ? reinterpret_cast<const char*>(properties) + offset : nullptr;
}
inline const char* GetName(const MapEventData* data) {
    const unsigned int offset = data->m_unknown0;
    const char* name = offset ? reinterpret_cast<const char*>(data) + offset : nullptr;
    if (name) return name;
    return dat_1414951f8;
}
inline const MapProperty* GetProperties(const MapProperties* properties) {
    return properties->m_offset ? reinterpret_cast<const MapProperty*>(reinterpret_cast<const char*>(properties) +
                                                                       properties->m_offset)
                                : nullptr;
}
inline const MapProperties* GetSets(const MapEventData* data) {
    return data->m_offset
               ? reinterpret_cast<const MapProperties*>(reinterpret_cast<const char*>(data) + data->m_offset)
               : nullptr;
}
inline int AlignText(int size) { return (size + 3) & ~3; }
inline unsigned int OffsetFrom(const void* record, const void* target) {
    return static_cast<unsigned int>(static_cast<const char*>(target) - static_cast<const char*>(record));
}

}  // namespace

// Every type has its own case, all with the same result. GUESS: each made its own class of the record.
inline const MapProperty* GetProperty(const MapProperties* properties, int index) {
    if (index >= 0 && index < properties->m_num) {
        const MapProperty* property = GetProperties(properties) + index;
        switch (static_cast<int>(property->m_type & 0x1ff)) {
            case 0: return property;
            case 1: return property;
            case 2: return property;
            case 3: return property;
            case 4: return property;
            case 5: return property;
            case 6: return property;
            case 7: return property;
            case 8: return property;
            case 9: return property;
        }
        return property;
    }
    return nullptr;
}

const MapProperty* sub_14033e1c0(const MapProperties* properties, int index) { return GetProperty(properties, index); }

const MapProperties* sub_14033e340(const MapEventData* data, int index) {
    if (index >= 0 && data->m_num > index) return GetSets(data) + index;
    return nullptr;
}

// Gives a copy of the records with room for the values, or null if no value changes at run time.
MapEventData* sub_14033d830(const void* file) {
    const MapEventData* data = static_cast<const MapEventData*>(file);
    const int num = data->m_num;
    int records_size = (num + 1) * static_cast<int>(sizeof(MapProperties));
    int text_size = static_cast<int>(strlen(GetName(data))) + 1;
    int values_size = 0;
    int changeable = 0;
    std::vector<int> offsets(num);
    for (int i = 0; i < num; ++i) {
        offsets[i] = records_size;
        const MapProperties* action = sub_14033e340(data, i);
        const int property_num = action->m_num;
        text_size += static_cast<int>(strlen(GetName(action))) + 1;
        for (int j = 0; j < property_num; ++j) {
            if (GetProperty(action, j)->m_type & kChangeable) changeable = 1;
            text_size += static_cast<int>(strlen(GetProperty(action, j)->GetName())) + 1;
            switch (static_cast<int>(GetProperty(action, j)->m_type & 0x1ff)) {
                case 0:
                case 1:
                case 2:
                case 7:
                case 8:
                    values_size += 4;
                    break;
                case 3:
                case 4:
                case 5:
                case 9:
                    values_size += 0x10;
                    break;
                case 6: {
                    const char* text = static_cast<const char*>(GetProperty(action, j)->GetData());
                    if (!text) text = g_14148a240;
                    values_size += AlignText(static_cast<int>(strlen(text)) + 1);
                    break;
                }
            }
        }
        records_size += property_num * static_cast<int>(sizeof(MapProperty));
    }
    if (!changeable) return nullptr;

    // The records, the values and the names, one after the other.
    const int size = AlignText(text_size) + values_size + records_size;
    char* memory = reinterpret_cast<char*>(new (nullptr, -1, nullptr) int[size >> 2]);
    MapEventData* copy = reinterpret_cast<MapEventData*>(memory);
    MapProperties* to = reinterpret_cast<MapProperties*>(memory + sizeof(MapEventData));
    char* values = memory + records_size;
    char* text = memory + records_size + values_size;
    memset(memory, 0, size);
    *copy = *data;
    copy->m_unknown0 = OffsetFrom(copy, text);
    strcpy(text, GetName(data));
    text += strlen(GetName(data)) + 1;
    copy->m_offset = OffsetFrom(copy, to);
    for (int i = 0; i < num; ++i, ++to) {
        const MapProperties* action = sub_14033e340(data, i);
        *to = *action;
        const int property_num = action->m_num;
        const int offset = offsets[i];
        if (offset) {
            MapProperty* property = reinterpret_cast<MapProperty*>(memory + offset);
            to->m_unknown0 = OffsetFrom(to, text);
            strcpy(text, GetName(action));
            text += strlen(GetName(action)) + 1;
            if (property_num > 0) to->m_offset = OffsetFrom(to, property);
            for (int j = 0; j < property_num; ++j, ++property) {
                *property = *GetProperty(action, j);
                property->m_name_offset = OffsetFrom(property, text);
                strcpy(text, GetProperty(action, j)->GetName());
                text += strlen(GetProperty(action, j)->GetName()) + 1;
                const void* value = GetProperty(action, j)->GetData();
                switch (static_cast<int>(GetProperty(action, j)->m_type & 0x1ff)) {
                    case 0:
                    case 1:
                    case 2:
                    case 7:
                    case 8:
                        property->m_offset = OffsetFrom(property, values);
                        *reinterpret_cast<int*>(values) = *static_cast<const int*>(value);
                        values += 4;
                        break;
                    case 3:
                    case 4:
                    case 5:
                        property->m_offset = OffsetFrom(property, values);
                        *reinterpret_cast<MapVectorValue*>(values) = *static_cast<const MapVectorValue*>(value);
                        values += 0x10;
                        break;
                    case 6:
                        property->m_offset = OffsetFrom(property, values);
                        strcpy(values, static_cast<const char*>(value));
                        values += (strlen(static_cast<const char*>(value)) + 4) & ~static_cast<size_t>(3);
                        break;
                    case 9:
                        property->m_offset = OffsetFrom(property, values);
                        values += 0x10;
                        break;
                }
            }
        }
    }
    return copy;
}

const MapProperty* sub_14033e240(const MapProperties* properties, const char* name) {
    int i = 0;
    const int num = properties->m_num;
    const MapProperty* property = GetProperties(properties);
    for (; i < num; ++i, ++property) {
        if (strcmp(name, property->GetName()) == 0) return property;
    }
    return nullptr;
}

int sub_14033e2c0(const MapProperties* properties, const char* name) {
    int i = 0;
    const int num = properties->m_num;
    const MapProperty* property = GetProperties(properties);
    for (; i < num; ++i, ++property) {
        if (strcmp(name, property->GetName()) == 0) return i;
    }
    return -1;
}

// The next set with a name, after `last` if that is given.
// Retail moves on by one byte for each set, not by one record, so that only the first one is compared rightly.
const MapProperties* sub_14033e370(const MapEventData* data, const char* name, const MapProperties* last) {
    const int num = data->m_num;
    int i = 0;
    const char* set = reinterpret_cast<const char*>(sub_14033e340(data, 0));
    if (last) {
        i = static_cast<int>((reinterpret_cast<const char*>(last) - set) / sizeof(MapProperties)) + 1;
        if (i < 0 || i >= num) return nullptr;
        set += i;
    }
    for (; i < num; ++i, ++set) {
        if (strcmp(name, GetName(reinterpret_cast<const MapProperties*>(set))) == 0) {
            return reinterpret_cast<const MapProperties*>(set);
        }
    }
    return nullptr;
}

// Gives the values that change at run time what the file has for them, and lets the pointers go.
void sub_14033e420(void* event, const void* file) {
    MapEventData* copy = static_cast<MapEventData*>(event);
    const MapEventData* data = static_cast<const MapEventData*>(file);
    const int num = copy->m_num;
    for (int i = 0; i < num; ++i) {
        const MapProperties* action = sub_14033e340(copy, i);
        const int property_num = action->m_num;
        for (int j = 0; j < property_num; ++j) {
            if (GetProperty(action, j)->m_type & kChangeable) {
                const MapProperty* property = GetProperty(action, j);
                const MapProperty* source = GetProperty(sub_14033e340(data, i), j);
                void* to = const_cast<void*>(property->GetData());
                const void* from = source->GetData();
                switch (static_cast<int>(GetProperty(action, j)->m_type & 0x1ff)) {
                    case 0:
                    case 1:
                    case 2:
                    case 7:
                    case 8:
                        *static_cast<int*>(to) = *static_cast<const int*>(from);
                        break;
                    case 3:
                    case 4:
                    case 5:
                        *static_cast<MapVectorValue*>(to) = *static_cast<const MapVectorValue*>(from);
                        break;
                    case 6:
                        strcpy(static_cast<char*>(to), static_cast<const char*>(from));
                        break;
                    case 9: {
                        MapPointerValue* value =
                            static_cast<MapPointerValue*>(const_cast<void*>(property->GetData()));
                        if (value) value->Clear();
                        break;
                    }
                }
            }
        }
    }
}

}  // namespace XG
