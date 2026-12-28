#ifndef REH2_DISPLAY_FRAME_H
#define REH2_DISPLAY_FRAME_H

#include "engine/zwindows/zpanel.h"
#include "engine/zwindows/zwinpic.h"

// Recovery view of the adjacent Border and Backlight pointers.
template<class T>
struct DisplayPair
{
    T* border;
    T* backlight;

    void Resolve(REF borderRef, REF backlightRef)
    {
        border = static_cast<T*>(g_pSysInterface->m_engine->GeomRefToPtr(borderRef));
        backlight = static_cast<T*>(g_pSysInterface->m_engine->GeomRefToPtr(backlightRef));
    }

    void Draw(ZRender* render, ZCAMERA* camera, const float* matrix, const float* pos)
    {
        border->Draw(render, camera, matrix, pos);
        backlight->Draw(render, camera, matrix, pos);
    }

    void SetModified(bool modified)
    {
        border->m_positionChanged = modified;
        backlight->m_positionChanged = modified;
    }
};

static inline float DisplayBarHeight(float halfHeight)
{
    return (halfHeight * 2.0f - 12.0f) * 0.25f;
}

typedef DisplayPair<ZFRAME> DisplayFrame;

#endif
