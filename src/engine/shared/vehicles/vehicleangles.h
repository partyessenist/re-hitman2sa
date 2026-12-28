#ifndef REH2_VEHICLEANGLES_H
#define REH2_VEHICLEANGLES_H

#include "engine/zstdlib/trigonometry.h"
#include "engine/zstdlib/zmath.h"
#include "engine/system/sysinterface.h"

// Pass a simple variable. VC6 reloads the second target in
// CalcRollAndTilt if the last arm is parenthesized or passed by reference.
#define REH2_LIMIT_VEHICLE_ANGLE(angle) \
    ((angle) = (angle) < -REH2_RADIANS(45.0f) ? -REH2_RADIANS(45.0f) : \
        ((angle) > REH2_RADIANS(45.0f) ? REH2_RADIANS(45.0f) : angle))

static inline bool PullVehicleAngle(float& angle, const float& target)
{
    return PullToValue(angle, angle, target, g_pSysInterface->m_frameDelta * REH2_RADIANS(60.0f));
}

// The two undercarriages and ZMoveOnSpline share this sequence on SLUS.
static inline void BuildVehicleMatrix(float (&matrix)[9], float (&direction)[3], float roll, float tilt)
{
    direction[1] = 0.0f;
    createmat(matrix, direction, 0);
    float rollMat[9], tiltMat[9];
    LoadRotationAxisAngle(rollMat, matrix, roll);
    LoadRotationAxisAngle(tiltMat, matrix + 6, tilt);
    mmmul(matrix, rollMat);
    mmmul(matrix, tiltMat);
}

#endif
