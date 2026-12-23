// The event actions of a stage map.
#include "XG/MapEvent.h"

#include <string.h>

#include <algorithm>
#include <string>
#include <vector>

#include "XG/Heap.h"
#include "XG/MapAction.h"
#include "XG/MapConstraint.h"
#include "XG/MapLight.h"
#include "XG/MapObject.h"
#include "XG/MapWorld.h"

__declspec(dllimport) void* operator new(size_t size, const char* name, int line, const char* file);
#define MAP_NEW new (nullptr, -1, nullptr)

// The names are built through shared out-of-line std::string members.
namespace std {
extern template basic_string<char>& basic_string<char>::assign(const char*);  // 0x1400bcc50
extern template void basic_string<char>::reserve(size_t);                      // 0x1402aec60
}

namespace XG {

using Eva::EmMatrix;
using Eva::EmVector;

MapObject* sub_14033a370(MapObjectList* list, int index, MapWorld* world);  // an object of a list
void sub_14030fb20(const char* path, char** name, const char** world_name);  // splits "world/name"
// Draws `target` with the model as its mirror image, and prepares the plane.
void sub_140319440(MapObjectModel* model, MapObject* target, int arg3);
void sub_14031b570(MapObjectModel* model, MapObject* object);

// The record behind an attachment, and the box it holds. Offsets are from the
// start of each record.
struct MapAttachmentBox {
    int kind;  // +0x00, 1 for a box
    unsigned char unknown04[0x18];
    float x, y, z;  // +0x1c
};
struct MapAttachmentPart {
    const MapAttachmentBox* GetBox() const {
        return offset ? reinterpret_cast<const MapAttachmentBox*>(reinterpret_cast<const char*>(this) + offset)
                      : nullptr;
    }

    int unknown00;
    unsigned int offset;  // +0x04
};
struct MapAttachmentData {
    const MapAttachmentPart* GetPart() const {
        return offset ? reinterpret_cast<const MapAttachmentPart*>(reinterpret_cast<const char*>(this) + offset)
                      : nullptr;
    }

    int kind;             // +0x00
    unsigned int offset;  // +0x04
};

// What the game keeps by name for an attachment.
struct MapNamedBox {
    unsigned char unknown00[0x48];
    MapNode* node;       // +0x48, followed when set
    EmMatrix local;      // +0x50
    EmMatrix world;      // +0x90
};
MapNamedBox* sub_14033a940(const char* name, const EmVector& position);  // finds or adds one

// Frees what an action made, together with the map file. RTTI names.
class IPointerDeleteFunctor {
public:
    virtual ~IPointerDeleteFunctor() {}
    virtual void Invoke(void* pointer) = 0;
};
template <class T> class PointerDeleteFunctor : public IPointerDeleteFunctor {
public:
    typedef void (*Callback)(void* pointer, T* value);

    PointerDeleteFunctor(T* value, Callback callback) : m_value(value), m_callback(callback) {}
    virtual void Invoke(void* pointer) { m_callback(pointer, m_value); }

private:
    T* m_value;           // +0x08
    Callback m_callback;  // +0x10
};
template <> class PointerDeleteFunctor<void> : public IPointerDeleteFunctor {
public:
    typedef void (*Callback)(void* pointer);

    explicit PointerDeleteFunctor(Callback callback) : m_callback(callback) {}
    virtual void Invoke(void* pointer) { m_callback(pointer); }

private:
    Callback m_callback;  // +0x08
};

// The place in the map file that keeps what an action made.
struct MapPointerSlot {
    void* pointer;                   // +0x00
    IPointerDeleteFunctor* deleter;  // +0x08
};

static void DeleteConstraint(void*, MapConstraint* constraint) { delete constraint; }  // 0x140316980
template <class T> static void DeletePointer(void* pointer) { delete static_cast<T*>(pointer); }  // 0x140326100

typedef int (*MapEventHandler)(MapWorld* world, const MapProperties* action, unsigned int event, MapObject* object,
                               void* node, void* other, int index);
extern const MapEventHandler g_141495000[61];            // by the negative kind
extern std::vector<IMapEventFunctor*> g_141587868;  // for kinds above 0

// Wakes an object or the objects of a list.
int WakeAction(MapWorld* world, const MapProperties* action, unsigned int, MapObject*, void*, void*, int) {
    MapObjectList* list = nullptr;
    MapObject* target = MapWorld::FindObjectByPath(GetMapString(action, 0), &world, &list);
    if (!target) return 0;
    target->Wake(1, 0);
    if (list) {
        int i = 1;
        while (MapObject* object = sub_14033a370(list, i, world)) {
            object->Wake(1, 0);
            ++i;
        }
    }
    return 1;
}

// Stops an object or the objects of a list.
int SleepAction(MapWorld* world, const MapProperties* action, unsigned int, MapObject*, void*, void*, int) {
    MapObjectList* list = nullptr;
    MapObject* target = MapWorld::FindObjectByPath(GetMapString(action, 0), &world, &list);
    if (!target) return 0;
    target->sub_140337650(0, 1, 0);
    if (list) {
        int i = 1;
        while (MapObject* object = sub_14033a370(list, i, world)) {
            object->sub_140337650(0, 1, 0);
            ++i;
        }
    }
    return 1;
}

// Remembers which objects are awake and may stop them all.
int PauseAction(MapWorld* world, const MapProperties* action, unsigned int, MapObject*, void*, void*, int) {
    int stop = GetMapInt(action, 0);
    int i = 0;
    while (MapObject* object = world->GetObject(i)) {
        if (object->m_unknown020) {
            object->SetFlag20000(1);
            if (stop) object->sub_140337650(0, 1, 0);
        } else {
            object->SetFlag20000(0);
        }
        ++i;
    }
    ++world->m_unknown1f0;
    return 1;
}

// Goes back to what PauseAction remembered.
int ResumeAction(MapWorld* world, const MapProperties* action, unsigned int, MapObject*, void*, void*, int) {
    if (world->m_unknown1f0 > 0) {
        int stop = GetMapInt(action, 0);
        int i = 0;
        while (MapObject* object = world->GetObject(i)) {
            if (object->m_flags & 0x20000) {
                if (!object->m_unknown020) object->Wake(1, 0);
            } else if (stop && object->m_unknown020) {
                object->sub_140337650(0, 1, 0);
            }
            ++i;
        }
        if (world->m_unknown1f0 > 0) --world->m_unknown1f0;
    }
    return 1;
}

// Runs the event of another object or node for the present object.
int ForwardAction(MapWorld* world, const MapProperties* action, unsigned int event, MapObject* object, void* node,
                  void* other, int index) {
    const char* path = GetMapString(action, 0);
    char* name = nullptr;
    const char* world_name = nullptr;
    sub_14030fb20(path, &name, &world_name);
    if (world_name) {
        world = MapWorld::Find(world_name, 0);
        if (!world) {
            operator delete(name);
            return 1;
        }
    }
    MapObject* target;
    if (strcmp(name, "@self") == 0) {
        target = object;
        if (world_name) target = world->FindObject(object->m_name.c_str());
    } else {
        target = world->FindObject(name);
    }
    operator delete(name);
    if (!target) return 1;

    const char* node_name = nullptr;
    if (action->m_num > 1) node_name = GetMapString(action, 1);
    if (node_name && *node_name) {
        MapNode* target_node;
        if (strcmp(node_name, "@self") == 0) {
            target_node = static_cast<MapNode*>(node);
            if (world_name) target_node = target->sub_1403373b0(static_cast<MapNode*>(node)->m_name->c_str());
        } else {
            target_node = target->sub_1403373b0(node_name);
        }
        if (!target_node) target_node = target->sub_140337380(0);
        if (target_node) sub_140326590(world, target_node->m_event, event, object, node, other, index);
    } else {
        void* data = target->GetUnknown7490();
        sub_140326590(world, data, event, object, node, other, index);
    }
    return 1;
}

// Runs the event of another object or node as if it had happened there.
int RedirectAction(MapWorld* world, const MapProperties* action, unsigned int event, MapObject* object, void* node,
                   void* other, int index) {
    const char* path = GetMapString(action, 0);
    char* name = nullptr;
    const char* world_name = nullptr;
    sub_14030fb20(path, &name, &world_name);
    if (world_name) {
        world = MapWorld::Find(world_name, 0);
        if (!world) {
            operator delete(name);
            return 1;
        }
    }
    if (strcmp(name, "@self") == 0) {
        if (world_name) object = world->FindObject(object->m_name.c_str());
    } else {
        object = world->FindObject(name);
    }
    operator delete(name);
    if (!object) return 1;

    const char* node_name = nullptr;
    if (action->m_num > 1) node_name = GetMapString(action, 1);
    if (node_name && *node_name) {
        MapNode* target_node;
        if (strcmp(node_name, "@self") == 0) {
            target_node = static_cast<MapNode*>(node);
            if (world_name) target_node = object->sub_1403373b0(static_cast<MapNode*>(node)->m_name->c_str());
        } else {
            target_node = object->sub_1403373b0(node_name);
        }
        if (!target_node) target_node = object->sub_140337380(0);
        if (target_node) sub_140326590(world, target_node->m_event, event, object, target_node, other, index);
    } else {
        void* data = object->GetUnknown7490();
        sub_140326590(world, data, event, object, nullptr, other, index);
    }
    return 1;
}

// Chooses the motion of an object or of the objects of a list.
int MotionAction(MapWorld* world, const MapProperties* action, unsigned int, MapObject* object, void*, void*, int) {
    MapObjectList* list = nullptr;
    int next = 0;
    int motion = -1;
    if (sub_14033e1c0(action, 0)->IsString()) {
        const char* path = GetMapString(action, 0);
        next = 1;
        if (path && strcmp(path, "@self") != 0) object = MapWorld::FindObjectByPath(path, &world, &list);
    }
    if (!object) return 1;
    if (strcmp(sub_14033e1c0(action, next)->GetName(), "Motion Index") == 0) {
        motion = GetMapInt(action, next);
        ++next;
    }
    int arg1 = GetMapInt(action, next);
    int arg2 = GetMapInt(action, next + 1);
    object->SetAnimationArgs(motion, arg1, arg2);
    if (list) {
        int num = list->m_count;
        for (int i = 1; i < num; ++i) {
            MapObject* target = sub_14033a370(list, i, world);
            target->SetAnimationArgs(motion, arg1, arg2);
        }
    }
    return 1;
}

// Plays a motion on an object or on the objects of a list. A start frame of
// -100 and below stands for the value of a timer of the map.
int PlayAction(MapWorld* world, const MapProperties* action, unsigned int, MapObject* object, void*, void*, int) {
    MapObjectList* list = nullptr;
    int next = 0;
    int motion = -1;
    float lerp_time = 0.0f;
    if (sub_14033e1c0(action, 0)->IsString()) {
        const char* path = GetMapString(action, 0);
        next = 1;
        if (path && strcmp(path, "@self") != 0) object = MapWorld::FindObjectByPath(path, &world, &list);
    }
    if (!object) return 1;
    if (strcmp(sub_14033e1c0(action, next)->GetName(), "Motion Index") == 0) {
        motion = GetMapInt(action, next);
        ++next;
    }
    int arg2 = GetMapInt(action, next);
    ++next;
    float frame = GetMapFloat(action, next);
    float arg4 = GetMapFloat(action, next + 1);
    next += 2;
    int arg5 = GetMapInt(action, next);
    if (strcmp(sub_14033e1c0(action, next + 1)->GetName(), "Lerp Time") == 0) {
        float time = GetMapFloat(action, next + 1);
        lerp_time = time > lerp_time ? time : lerp_time;
    }
    if (frame <= -100.0f) {
        MapTimer* timer = world->GetTimer(-100 - static_cast<int>(frame));
        if (timer) frame = timer->value;
    }
    object->sub_140337fd0(motion, arg2, frame, arg4, arg5, lerp_time);
    if (list) {
        int num = list->m_count;
        for (int i = 1; i < num; ++i) {
            MapObject* target = sub_14033a370(list, i, world);
            target->sub_140337fd0(motion, arg2, frame, arg4, arg5, lerp_time);
        }
    }
    return 1;
}

// Makes the joint an action describes, once.
int ConstraintAction(MapWorld* world, const MapProperties* action, unsigned int, MapObject*, void* node, void*, int) {
    const MapProperty* property = sub_14033e1c0(action, 5);
    const MapPointerSlot* old = static_cast<const MapPointerSlot*>(property->GetData());
    if (old && old->pointer) {
        static_cast<MapConstraint*>(old->pointer)->QueueDelete();
        return 1;
    }
    MapConstraint* constraint = MAP_NEW MapConstraint(world->m_physics, static_cast<MapNode*>(node), action);
    MapPointerSlot* slot = static_cast<MapPointerSlot*>(const_cast<void*>(property->GetData()));
    slot->pointer = constraint;
    if (slot->deleter) delete slot->deleter;
    PointerDeleteFunctor<MapConstraint> deleter(constraint, &DeleteConstraint);
    slot->deleter = MAP_NEW PointerDeleteFunctor<MapConstraint>(deleter);
    return 1;
}

// Shows an object as the mirror image of another one.
int MirrorAction(MapWorld* world, const MapProperties* action, unsigned int, MapObject* object, void*, void*, int) {
    MapObject* target = MapWorld::FindObjectByPath(GetMapString(action, 0), &world);
    if (!target) return 1;
    int num = object->m_model_num;
    EmVector plane = GetMapVector(action, 1);
    int mode = GetMapInt(action, 2) << 1;
    plane.w = -(plane.x * object->m_matrix.m[3][0] + plane.y * object->m_matrix.m[3][1] +
                plane.z * object->m_matrix.m[3][2]);
    for (int i = 0; i < num; ++i) {
        MapObjectModel* model = object->GetShownModel(i);
        sub_140319440(model, target, 0);
        model->m_mirror_plane = plane;
        model->m_mirror_flags = (model->m_mirror_flags & ~6) | (mode & 6) | 1;
        sub_14031b570(model, object);
    }
    return 1;
}

// Takes a node with its fragments off the map.
int RemoveNodeAction(MapWorld* world, const MapProperties* action, unsigned int, MapObject* object, void* node, void*,
                     int) {
    const char* path = GetMapString(action, 0);
    char* name = nullptr;
    const char* world_name = nullptr;
    sub_14030fb20(path, &name, &world_name);
    if (world_name) {
        world = MapWorld::Find(world_name, 0);
        if (!world) {
            operator delete(name);
            return 1;
        }
    }
    MapObjectList* list = nullptr;
    if (strcmp(name, "@self") == 0) {
        if (world_name) object = world->FindObject(object->m_name.c_str());
    } else {
        object = world->FindObjectOrList(name, &list);
    }
    operator delete(name);
    if (!object) return 0;

    const char* node_name = GetMapString(action, 1);
    MapNode* target = static_cast<MapNode*>(node);
    if (strcmp(node_name, "@self") == 0) {
        if (world_name) target = object->sub_1403373b0(target->m_name->c_str());
    } else {
        target = object->sub_1403373b0(node_name);
    }
    if (!target) return 0;
    target->RemoveUnbroken(0);
    target->SetFlag40000(0);
    target->SetFlag10000Unbroken(0);
    return 1;
}

// Lends out a light, named after its object and node when it has no name.
int AddLightAction(MapWorld* world, const MapProperties* action, unsigned int, MapObject* object, void* node, void*,
                   int) {
    const char* path = GetMapString(action, 1);
    char* object_name = nullptr;
    const char* world_name = nullptr;
    sub_14030fb20(path, &object_name, &world_name);
    if (world_name) {
        world = MapWorld::Find(world_name, 0);
        if (!world) {
            operator delete(object_name);
            return 1;
        }
    }
    if (strcmp(object_name, "@self") == 0) {
        if (world_name) object = world->FindObject(object->m_name.c_str());
    } else {
        object = world->FindObject(object_name);
    }
    operator delete(object_name);
    if (!object) return 1;

    const char* node_name = GetMapString(action, 2);
    MapNode* target = static_cast<MapNode*>(node);
    if (strcmp(node_name, "@parent") == 0) {
        if (target) target = target->m_parent;
    } else if (strcmp(node_name, "@self") != 0) {
        target = object->sub_1403373b0(node_name);
    }

    const char* text = GetMapString(action, 0);
    std::string name = text ? text : "";
    if (name.empty()) {
        name = object->m_name.c_str();
        if (target) {
            name += ":";
            name += target->m_name->c_str();
        }
    } else if (name == "@object") {
        name = object->m_name.c_str();
    } else if (name == "@node") {
        if (target) name = target->m_name->c_str();
    }

    MapLightParam param;
    if (target) {
        param.position = target->m_matrix.Row(3);
    } else {
        param.position = object->m_matrix.Row(3);
    }
    param.color.v = GetMapVector(action, 4).v;
    param.color.a *= GetMapFloat(action, "Intensity", 1.0f);
    param.attenuation_start = GetMapFloat(action, "Near", 0.0f);
    param.attenuation_end = GetMapFloat(action, "Far", 1.0f);
    param.clip_start = GetMapFloat(action, "Attenuation Near", 0.0f);
    param.clip_end = GetMapFloat(action, "Attenuation Far", 0.0f);
    param.name = name.c_str();
    param.unknown30 = GetMapInt(action, "Type", 0);
    param.unknown60 = const_cast<MapProperties*>(action);
    int follow = GetMapInt(action, 3);
    world->m_light->Add(param, follow ? object : nullptr, follow ? target : nullptr);
    return 1;
}

// Takes back a light; the name is found as in AddLightAction.
int RemoveLightAction(MapWorld* world, const MapProperties* action, unsigned int, MapObject* object, void* node, void*,
                      int) {
    const MapNode* target = static_cast<const MapNode*>(node);
    const char* text = GetMapString(action, 0);
    std::string name = text ? text : "";
    if (name.empty()) {
        name = object->m_name.c_str();
        if (target) {
            name += ":";
            name += target->m_name->c_str();
        }
    } else if (name == "@object") {
        name = object->m_name.c_str();
    } else if (name == "@node") {
        name = target->m_name->c_str();
    }
    world->m_light->Remove(name.c_str());
    return 1;
}

// Raises the last two digits of a "_00" text.
static inline void CountUp(char* text) {
    if (++text[2] > '9') {
        ++text[1];
        text[2] = '0';
    }
}

// Lends out the attachments of a node or of all nodes of an object by name:
// "name_00", or "name_00_00" when the nodes are numbered too. "@self" stands
// for the names of the object and the node.
int AddAttachmentAction(MapWorld* world, const MapProperties* action, unsigned int, MapObject* object, void* node_arg,
                        void*, int) {
    MapNode* node = static_cast<MapNode*>(node_arg);
    std::string prefix = GetMapString(action, 0);
    std::string name = prefix;
    char number[4] = "_00";
    char number2[4] = "_00";
    if (action->m_num > 1) {
        if (!sub_14033e1c0(action, 1)->IsString()) return 1;
        MapObject* target = object;
        const char* path = GetMapString(action, 1);
        char* object_name = nullptr;
        const char* world_name = nullptr;
        sub_14030fb20(path, &object_name, &world_name);
        if (world_name) {
            world = MapWorld::Find(world_name, 0);
            if (!world) {
                operator delete(object_name);
                return 1;
            }
        }
        if (strcmp(object_name, "@self") == 0) {
            if (world_name) target = world->FindObject(object->m_name.c_str());
        } else {
            target = world->FindObject(object_name);
        }
        operator delete(object_name);
        if (!target) return 1;
        if (name == "@self") prefix = target->m_name.c_str();

        const char* node_name = GetMapString(action, 2);
        MapNode* target_node = node;
        if (strcmp(node_name, "@self") == 0) {
            if (world_name) target_node = target->sub_1403373b0(node->m_name->c_str());
        } else {
            target_node = target->sub_1403373b0(node_name);
        }
        if (!target_node) return 1;
        if (name == "@self") {
            prefix += "_";
            prefix += target_node->m_name->c_str();
        }

        if (action->m_num > 3 && GetMapInt(action, 3)) {
            if (node) {
                for (int i = 0; i < node->m_attachment_num; ++i) {
                    MapNode::Attachment* attachment = node->GetAttachment(i);
                    name = prefix + number;
                    CountUp(number);
                    sub_140326190(name.c_str(), attachment, 1, target_node);
                }
            } else {
                for (int j = 0; j < object->m_part_num; ++j) {
                    MapNode* part = object->sub_140337380(j);
                    for (int i = 0; i < part->m_attachment_num; ++i) {
                        MapNode::Attachment* attachment = part->GetAttachment(i);
                        name = prefix + number + number2;
                        CountUp(number2);
                        sub_140326190(name.c_str(), attachment, 1, target_node);
                    }
                    if (++number[2] == '9') {
                        ++number[1];
                        number[2] = '0';
                    }
                }
            }
        } else {
            for (int i = 0; i < target_node->m_attachment_num; ++i) {
                MapNode::Attachment* attachment = target_node->GetAttachment(i);
                name = prefix + number;
                CountUp(number);
                sub_140326190(name.c_str(), attachment, 1, nullptr);
            }
        }
    } else {
        if (prefix == "@self") prefix = object->m_name.c_str();
        if (node) {
            for (int i = 0; i < node->m_attachment_num; ++i) {
                MapNode::Attachment* attachment = node->GetAttachment(i);
                name = prefix + number;
                CountUp(number);
                sub_140326190(name.c_str(), attachment, 1, nullptr);
            }
        } else {
            for (int j = 0; j < object->m_part_num; ++j) {
                MapNode* part = object->sub_140337380(j);
                for (int i = 0; i < part->m_attachment_num; ++i) {
                    MapNode::Attachment* attachment = part->GetAttachment(i);
                    name = prefix + number + number2;
                    CountUp(number2);
                    sub_140326190(name.c_str(), attachment, 0, nullptr);
                }
                if (++number[2] == '9') {
                    ++number[1];
                    number[2] = '0';
                }
            }
        }
    }
    return 1;
}

// Chooses the model an object shows; a negative index is the default one.
int ShowModelAction(MapWorld* world, const MapProperties* action, unsigned int, MapObject*, void*, void*, int) {
    MapObjectList* list = nullptr;
    MapObject* target = MapWorld::FindObjectByPath(GetMapString(action, 0), &world, &list);
    if (!target) return 0;
    int model = GetMapInt(action, 1);
    if (model >= 0) {
        if (target->m_model_num > model) target->m_shown_model = static_cast<short>(model);
        if (list) {
            int i = 1;
            while (MapObject* object = sub_14033a370(list, i, world)) {
                if (object->m_model_num > model) object->m_shown_model = static_cast<short>(model);
                ++i;
            }
        }
    } else {
        target->m_shown_model = target->m_unknown04a;
        if (list) {
            int i = 1;
            while (MapObject* object = sub_14033a370(list, i, world)) {
                object->m_shown_model = object->m_unknown04a;
                ++i;
            }
        }
    }
    return 1;
}

// Sets a timer of the map.
int TimerAction(MapWorld* world, const MapProperties* action, unsigned int, MapObject*, void*, void*, int) {
    int timer = GetMapInt(action, "TimerID", 0);
    float value = GetMapFloat(action, "Value", 0.0f);
    float limit = GetMapFloat(action, "Loop Value", 0.0f);
    float speed = GetMapFloat(action, "Speed", 1.0f);
    world->SetTimer(timer, value, speed, limit);
    return 1;
}

// Makes the joint of a "__Constraint" record, once.
int NamedConstraintAction(MapWorld* world, const MapProperties* action, unsigned int, MapObject*, void* node, void*,
                          int) {
    int place = sub_14033e2c0(action, "__Constraint");
    const MapPointerSlot* old = static_cast<const MapPointerSlot*>(sub_14033e1c0(action, place)->GetData());
    if (old && old->pointer) {
        static_cast<MapConstraint*>(old->pointer)->QueueDelete();
        return 1;
    }
    MapConstraint* constraint = MAP_NEW MapConstraint(world->m_physics, static_cast<MapNode*>(node), action);
    const MapProperty* property = sub_14033e1c0(action, place);
    if (property) {
        MapPointerSlot* slot = static_cast<MapPointerSlot*>(const_cast<void*>(property->GetData()));
        slot->pointer = constraint;
        if (slot->deleter) delete slot->deleter;
        PointerDeleteFunctor<void> deleter(&DeletePointer<MapConstraint>);
        slot->deleter = MAP_NEW PointerDeleteFunctor<void>(deleter);
    }
    return 1;
}

void sub_140326190(const char* name, const MapNode::Attachment* attachment, int follow, MapNode* node) {
    EmMatrix local = Eva::EmMathConst::mIdentity;
    EmMatrix world = attachment->m_node->m_matrix;
    if (node) world = node->m_matrix;
    const MapAttachmentData* data = reinterpret_cast<const MapAttachmentData*>(attachment->m_resource->m_data);
    if (data->kind == 1) {
        const MapAttachmentBox* box = data->GetPart()->GetBox();
        if (box && box->kind == 1) {
            MapNamedBox* named = sub_14033a940(name, EmVector(box->x, box->y, box->z, 1.0f));
            if (named) {
                named->local = local;
                named->world = world;
                if (follow) {
                    if (node) {
                        named->node = node;
                    } else {
                        named->node = attachment->m_node;
                    }
                }
            }
        }
    }
}

// Makes the spring of an "__Action" record, once.
int SpringAction(MapWorld*, const MapProperties* action, unsigned int, MapObject*, void* node, void*, int) {
    int place = sub_14033e2c0(action, "__Action");
    const MapPointerSlot* old = static_cast<const MapPointerSlot*>(sub_14033e1c0(action, place)->GetData());
    if (old && old->pointer) {
        static_cast<MapAction*>(old->pointer)->Create();
        return 1;
    }
    MapAction* spring = MAP_NEW MapAction(static_cast<MapNode*>(node), action);
    const MapProperty* property = sub_14033e1c0(action, place);
    if (property) {
        MapPointerSlot* slot = static_cast<MapPointerSlot*>(const_cast<void*>(property->GetData()));
        slot->pointer = spring;
        if (slot->deleter) delete slot->deleter;
        PointerDeleteFunctor<void> deleter(&DeletePointer<MapAction>);
        slot->deleter = MAP_NEW PointerDeleteFunctor<void>(deleter);
    }
    return 1;
}

void ClearMapEventFunctors() {
    std::for_each(g_141587868.begin(), g_141587868.end(), [](IMapEventFunctor*& functor) { delete functor; });
    g_141587868 = std::vector<IMapEventFunctor*>();
}

int RunMapEventAction(MapWorld* world, const MapProperties* action, unsigned int event, MapObject* object, void* node,
                      void* other, int index) {
    if (action && (action->m_kind & event & 0xff7f)) {
        int kind = static_cast<int>(action->m_kind) >> 16;
        if (kind > 0) {
            std::vector<IMapEventFunctor*>::iterator end = g_141587868.end();
            for (std::vector<IMapEventFunctor*>::iterator it = g_141587868.begin(); it != end; ++it) {
                IMapEventFunctor* functor = *it;
                if (functor && !functor->Invoke(world, action, event, object, node, other, index)) return 0;
            }
        } else if (kind != 0) {
            if (kind > -61) {
                MapEventHandler handler = g_141495000[-kind];
                if (handler) handler(world, action, event, object, node, other, index);
            }
        }
    }
    return 1;
}

void sub_140326590(MapWorld* world, void* data, int event, MapObject* object, void* node, void* other, int index) {
    const MapEventData* events = static_cast<const MapEventData*>(data);
    if (events && (events->m_flags & ((event & 0xff7f) << 12))) {
        int num = events->m_num;
        for (int i = 0; i < num; ++i) {
            if (!RunMapEventAction(world, events->GetAction(i), event, object, node, other, index)) break;
        }
    }
}

void sub_140326690(MapWorld* world, void* data, int event, MapObject* object, void* node, void* other, int index,
                   int id) {
    const MapEventData* events = static_cast<const MapEventData*>(data);
    if (events && (events->m_flags & ((event & 0xff7f) << 12))) {
        int num = events->m_num;
        for (int i = 0; i < num; ++i) {
            const MapProperties* action = events->GetAction(i);
            if (action && static_cast<int>(action->m_kind) >> 16 == id) {
                if (!RunMapEventAction(world, action, event, object, node, other, index)) break;
            }
        }
    }
}

// The phantom callback of an object the game gave none.
void DefaultPhantomCallback(MapObject* object, int arg2, void* arg3, int arg4) {
    MapWorld* world = object->m_world;
    sub_140326590(world, object->GetUnknown7490(), arg2, object, nullptr, arg3, arg4);
}

}  // namespace XG
