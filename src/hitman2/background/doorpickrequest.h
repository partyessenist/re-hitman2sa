#ifndef REH2_DOORPICKREQUEST_H
#define REH2_DOORPICKREQUEST_H

#include "engine/ref.h"
#include <stddef.h>

// Provisional extent from SendPickLockRequest. Command reads the first six bytes.
struct DoorPickRequest
{
    DoorPickRequest() : complete(false) {}

    REF actorRef;
    bool complete;
    bool advance;
    unsigned char m_unknown_0006[12];
};

#endif
