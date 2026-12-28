#ifndef REH2_MENU_POSITION_INLINE_H
#define REH2_MENU_POSITION_INLINE_H

#include "engine/zstdlib/zmath.h"
#include "engine/zwindows/window_position_inline.h"

// The main window uses arithmetic shifts. Other menus divide signed
// differences by two and apply their own clamping.
struct MenuLayout
{
    enum { Width = 640, Height = 480 };

    static int OffsetX() { return (g_pSysInterface->m_displayWidth - Width) / 2; }
    static int OffsetY() { return (g_pSysInterface->m_displayHeight - Height) / 2; }

    static int MainOffsetX()
    {
        return g_pSysInterface->m_displayWidth > Width ?
            (g_pSysInterface->m_displayWidth - Width) >> 1 : 0;
    }
    static int MainOffsetY() { return (g_pSysInterface->m_displayHeight - Height) >> 1; }
};

// Preserve Z from the measured center. The caller may still adjust Y.
static inline void CenterMenuBounds(float (&center)[3], const float (&size)[3])
{
    center[0] = float_floor((g_pSysInterface->m_displayWidth >> 1) - size[0]);
    center[1] = float_floor((g_pSysInterface->m_displayHeight >> 1) - size[1]);
}

static inline void CenterMenuPosition(ZWINGROUP* window, float (&pos)[3])
{
    pos[0] = g_pSysInterface->m_displayWidth >> 1;
    pos[1] = g_pSysInterface->m_displayHeight >> 1;
    float center[3], size[3];
    window->CalcRealCenSize(center, size);
    size[0] = (int)size[0];
    size[1] = (int)size[1];
    // VC6 subtracts all three components before overwriting Z.
    vsub(pos, size);
    pos[2] = 0.0f;
}

// Keep m_geom by reference. Both menu methods reload it before RecurGetNext.
template<class T>
static inline void ScaleMenuSubpositions(T* const& group, float aspect)
{
    for (const ZBaseGeom* geom = group->m_pBaseGeom; geom; group->RecurGetNext(&geom))
    {
        float position[3];
        geom->GetPos(position);
        position[0] = float_ceil(position[0] * aspect);
        const_cast<ZBaseGeom*>(geom)->SetPos(position);
    }
}

#endif
