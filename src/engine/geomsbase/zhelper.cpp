#include "engine/classinfo.h"
#include "engine/geomsbase/zhelper.h"
#include "engine/zstdlib/zbasegeom.h"
#include "engine/drawing/renderbase.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zmath_inline.h"
#include "engine/zstdlib/bounds_inline.h"
#include <string.h>

__declspec(dllexport) ZGEOMCLASSINFO ZHELPER_ClassInfo("ZHELPER", sizeof(ZHELPER), "ZSTDOBJ", 0x200005, 0, 0,
    ZGEOMAllocator<ZHELPER>::AllocOne);

ZHELPER::ZHELPER(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZSTDOBJ(info, name, base)
{
    m_text = 0;
    m_flags = 0;
    m_length = 0;
    vset(m_box, 1, 1, 1);
    vset(m_sphere, 1, 1, 1);
    m_sphereColor = 0xe53333;
    m_textColor = 0xe5e5e5;
    m_pBaseGeom->SetControl(BaseGeomControl::Dynamic, 0);
}

void ZHELPER::ModifyLine(const float* start, const float* end, int color)
{
    if (m_flags & ShowLine)
    {
        float dir[3], matrix[9];
        vsub(dir, end, start);
        m_length = vlen(dir);
        createmat(matrix, dir, 0);
        vadd(dir, start, end);
        vscalar(dir, 0.5f);
        SetMatPos(matrix, dir);
        m_lineColor = color;
        m_pBaseGeom->CalcMaxMin();
    }
}

void ZHELPER::ModifySphere(const float* matrix, const float* position, const float* size, int color)
{
    if (m_flags & ShowSphere)
    {
        SetMatPos(matrix, position);
        vcpy(m_sphere, size);
        m_sphereColor = color;
        m_pBaseGeom->CalcMaxMin();
    }
}

void ZHELPER::ModifyBox(const float* matrix, const float* position, const float* size, int)
{
    if (m_flags & ShowBox)
    {
        SetMatPos(matrix, position);
        vcpy(m_box, size);
        m_pBaseGeom->CalcMaxMin();
    }
}

void ZHELPER::ModifyText(const float* position, const char* text, int color)
{
    m_textColor = color;
    if (m_text)
        delete[] m_text;
    m_text = new char[strlen(text) + 1];
    strcpy(m_text, text);
    float matrix[9];
    mreset(matrix);
    SetMatPos(matrix, position);
    m_pBaseGeom->CalcMaxMin();
}

inline void ZHELPER::SetDisplay(Display mode, int enabled, unsigned int excluded)
{
    if (m_flags & excluded)
        return;
    if (enabled)
        m_flags |= mode;
    else
        m_flags &= ~mode;
}

void ZHELPER::DispBox(int enabled)
{
    SetDisplay(ShowBox, enabled, ShowLine | ShowSphere);
}

void ZHELPER::DispLine(int enabled)
{
    SetDisplay(ShowLine, enabled, ShowSphere | ShowBox);
}

void ZHELPER::DispSphere(int enabled)
{
    SetDisplay(ShowSphere, enabled, ShowLine | ShowBox);
}

void ZHELPER::DispMat(int enabled)
{
    SetDisplay(ShowMat, enabled);
}

void ZHELPER::DispText(int enabled)
{
    SetDisplay(ShowText, enabled);
}

void ZHELPER::Draw(ZRender* render, ZCAMERA* camera, const float* matrix, const float* position)
{
    if (m_flags & ShowMat)
        render->DrawMatPrim(matrix, position, camera);
    if (m_flags & ShowBox)
        render->DrawSelectGeomPrim(matrix, position, m_pBaseGeom->Size());
    if (m_flags & ShowSphere)
        render->DrawSpherePrim(matrix, position, m_pBaseGeom->Size());
    if (m_flags & ShowLine)
    {
        float size[3] = {0.1f, 0.1f, m_length * 0.5};
        render->DrawSelectGeomPrim(matrix, position, size);
    }
}

void ZHELPER::CalcCenSize()
{
    m_pBaseGeom->SetCen(0, 0, 0);
    float low[3], high[3], min[3], max[3], center[3];
    vset(min, 1e38f, 1e38f, 1e38f);
    vset(max, -1e38f, -1e38f, -1e38f);
    if (m_flags & (ShowMat | ShowText))
    {
        vset(high, 70, 70, 70);
        vset(low, -70, -70, -70);
        vmax(max, high);
        vmin(min, low);
    }
    if (m_flags & ShowSphere)
    {
        vcpy(high, m_sphere);
        vneg(low, m_sphere);
        vmax(max, high);
        vmin(min, low);
    }
    if (m_flags & ShowBox)
    {
        vcpy(high, m_box);
        vneg(low, m_box);
        vmax(max, high);
        vmin(min, low);
    }
    if (m_flags & ShowLine)
    {
        vset(min, -0.1f, -0.1f, -m_length * 0.5);
        vset(max, 0.1f, 0.1f, m_length * 0.5);
    }
    vadd(center, max, min);
    vscalar(center, 0.5f);
    m_pBaseGeom->SetCen(center);
    vsub(center, min);
    m_pBaseGeom->SetSize(center);
    m_pBaseGeom->SetRadius(BoundsRadius(center));
}
