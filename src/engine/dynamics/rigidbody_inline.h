#ifndef REH2_RIGIDBODY_INLINE_H
#define REH2_RIGIDBODY_INLINE_H

#include "engine/geomsbase/baseevent.h"
#include "engine/enginedata/enginedatabase.h"

// Runtime QRigidBody events bypass the normal scene initialization passes.
// The message registration uses the source path and line of each caller.
// An inline function here costs two vector expansions in PerformDrop.
#define REH2_ACTIVATE_RIGID_BODY(body, line) \
    do { \
        (body)->Call(EventType::Init, 0, 0); \
        (body)->Call(EventType::Init2, 0, 0); \
        (body)->Call(EventType::Command, 0, REH2_REGISTER_MESSAGE("Activate", line)); \
    } while (0)

#define REH2_ACTIVATE_ITEM_BODY(body, material, line) \
    do { \
        REH2_ACTIVATE_RIGID_BODY(body, line); \
        (body)->Call(EventType::Command, &(material), REH2_REGISTER_MESSAGE("SetMaterial", (line) + 1)); \
    } while (0)

#endif
