#ifndef REH2_VEHICLEEVENTS_H
#define REH2_VEHICLEEVENTS_H

#include "engine/ref.h"
#include "engine/zstdlib/zmath_types.h"

// Provisional names for the payloads shared by ZVehicle and the HM2
// script translator. The translator receives the event name separately.
typedef V3 VehicleEventVectors[2];

struct VehicleNearArgs
{
    VehicleEventVectors vectors;
    REF ref;
};

struct VehicleLastCallArgs
{
    float distance;
    int unknown;
    REF ref;
};

struct VehicleHitArgs
{
    VehicleEventVectors vectors;
    float speed;
    REF ref;
};

#endif
