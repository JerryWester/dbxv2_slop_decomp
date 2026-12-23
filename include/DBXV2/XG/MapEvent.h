#pragma once
// The event actions of a stage map: what a node or an object of a map does
// when it is hit, broken, entered and so on. The map file lists the actions;
// game code can add functors for its own kinds. There is no RTTI name for this
// part; the file, function and member names are GUESSES.
#include "XG/MapNode.h"
#include "XG/MapProperty.h"

namespace XG {

class MapObject;
class MapWorld;

// An action of the game itself (kinds above 0). Returning 0 ends the event.
class IMapEventFunctor {
public:
    virtual ~IMapEventFunctor() {}
    virtual int Invoke(MapWorld* world, const MapProperties* action, unsigned int event, MapObject* object, void* node,
                       void* other, int index) = 0;
};

void ClearMapEventFunctors();  // 0x140326340

// Runs one action if it listens to `event`. Returns 0 to end the event.
int RunMapEventAction(MapWorld* world, const MapProperties* action, unsigned int event, MapObject* object, void* node,
                      void* other, int index);  // 0x1403263f0
// Runs all actions of an event record, or those with the id `id` only.
void sub_140326590(MapWorld* world, void* data, int event, MapObject* object, void* node, void* other, int index);
void sub_140326690(MapWorld* world, void* data, int event, MapObject* object, void* node, void* other, int index,
                   int id);

// Lends out one attachment by name, at the place of its node or of `node`.
void sub_140326190(const char* name, const MapNode::Attachment* attachment, int follow, MapNode* node);

}  // namespace XG
