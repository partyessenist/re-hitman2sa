#ifndef REH2_CAMERASETUP_INLINE_H
#define REH2_CAMERASETUP_INLINE_H

#include "engine/geomsbase/baseevent.h"
#include "engine/geomsbase/zcamera.h"
#include "engine/zstdlib/ccom.h"
#include "engine/enginedata/scenecom_inline.h"

static inline int CameraBackColor(const int* color)
{
    return (((color[0] << 8) + color[1]) << 8) + color[2];
}

static inline void ReadCameraSettings(float& nearDistance, float& farDistance, int*& color)
{
    nearDistance = ReadSceneCom("CameraNear");
    farDistance = ReadSceneCom("CameraFar");
    color = ReadSceneCom("CameraBackColor");
}

static inline void SetSceneLens(ZCAMERA* camera, float targetLen)
{
    camera->SetTargetLen(targetLen);
    camera->SetFOV(67.4f);
}

// Both camera events assume CameraBackColor exists.
static inline void SetSceneCameraDefaults(ZCAMERA* camera)
{
    float nearDistance, farDistance;
    int* color;
    ReadCameraSettings(nearDistance, farDistance, color);
    float targetLen = ReadSceneCom("CameraTargetLen");
    camera->SetNear(nearDistance);
    camera->SetFar(farDistance);
    camera->SetBackColor(CameraBackColor(color));
    SetSceneLens(camera, targetLen);
}

#endif
