#ifndef REH2_HM2OVERLAY_INLINE_H
#define REH2_HM2OVERLAY_INLINE_H

#include "engine/geomsbase/zroom.h"
#include "engine/geomsbase/zsndobj.h"

// Both overlay cameras keep the reference when the lookup fails.
static inline void StopOverlaySound(SREF& ref)
{
    ZSoundObject* sound = REH2_RESOLVE_SOUND(ref);
    if (sound)
    {
        delete sound;
        ref = 0;
    }
}

static inline SREF PlayOverlaySound(int wave)
{
    return g_pSysInterface->m_engine->m_pRoot->AddSound2d(wave);
}

static inline void FullViewport(float* viewport)
{
    viewport[0] = 0.0f;
    viewport[1] = 0.0f;
    viewport[2] = 1.0f;
    viewport[3] = 1.0f;
}

static inline void HideOverlayGeom(const unsigned int& ref, bool hide)
{
    ZGEOM* overlay = g_pSysInterface->m_engine->GeomRefToPtr(ref);
    if (overlay)
    {
        overlay->Hide(hide);
        if (hide)
            overlay->MakeInactive();
        else
            overlay->MakeActive();
    }
}

static inline void HideCameraOverlay(ZCAMERA* camera, const unsigned int& ref, bool hide)
{
    HideOverlayGeom(ref, hide);
    if (!hide)
        camera->SetCameraRoot(ref);
}

static inline void PositionCameraOverlay(ZCAMERA* camera, const unsigned int& ref, const float& distance)
{
    float forward[3], origin[3], matrix[9];
    vset(forward, 0.0f, 0.0f, 1.0f);
    createmat(matrix, forward, 0);
    vset(origin, 0.0f, 0.0f, 0.0f);
    camera->SetMatPos(matrix, origin);
    ZGEOM* overlay = g_pSysInterface->m_engine->GeomRefToPtr(ref);
    if (overlay)
    {
        float position[3], overlayMatrix[9];
        vset(forward, 0.0f, 0.0f, 1.0f);
        createmat(overlayMatrix, forward, 0);
        vset(position, 0.0f, 0.0f, distance);
        overlay->SetMatPos(overlayMatrix, position);
    }
}

#endif
