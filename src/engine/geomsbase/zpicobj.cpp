#include "engine/classinfo.h"
#include "engine/geomsbase/zpicobj.h"
#include "engine/zstdlib/zbasegeom.h"
#include "engine/zstdlib/reftab_run.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zmath_inline.h"
#include "engine/system/module_debug.h"
#include "engine/drawing/renderbase.h"

__declspec(dllexport) ZGEOMCLASSINFO ZPICOBJ_ClassInfo("ZPICOBJ", sizeof(ZPICOBJ), "ZSTDOBJ", ZPICOBJ::TypeID, 0, 0,
    ZGEOMAllocator<ZPICOBJ>::AllocOne);

ZPICOBJ::ZPICOBJ(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZSTDOBJ(info, name, base), m_unknown_0024(0), m_unknown_0028(0)
{
    vset(m_drawScale, 1, 1, 1);
    m_flagA = false;
    m_sysMem = 0;
    m_packed = false;
    m_flagB = true;
    m_maxColor = 0xffffff;
}

ZPICOBJ::~ZPICOBJ()
{
    if (m_sysMem)
    {
        RefRun it;
        REH2_FOR_EACH_REF(m_sysMem, it, data)
        {
            if (data)
                delete[] reinterpret_cast<unsigned char*>(data);
        }
        delete m_sysMem;
    }
}

void ZPICOBJ::SetDrawScale(const float* scale)
{
    vcpy(m_drawScale, scale);
}

void ZPICOBJ::CopyDataBlock(DBLK* block)
{
    ZSTDOBJ::CopyDataBlock(block);
}

unsigned int ZPICOBJ::InterpolateColor32(unsigned int from, unsigned int to, float t)
{
    int a = from >> 24;
    int r = (from >> 16) & 255;
    int g = (from >> 8) & 255;
    int b = from & 255;
    int ta = to >> 24;
    int tr = (to >> 16) & 255;
    int tg = (to >> 8) & 255;
    int tb = to & 255;
    return (static_cast<unsigned int>(int(a + (ta - a) * t)) << 24)
        | (int(r + (tr - r) * t) << 16)
        | (int(g + (tg - g) * t) << 8) | int(b + (tb - b) * t);
}

void ZPICOBJ::ReadIndex4(unsigned char* data, int x, int y, int width,
    unsigned char* a, unsigned char* b, unsigned char* c, unsigned char* d)
{
    if (m_packed)
    {
        width >>= 1;
        data += (x >> 1) + y * width;
        if (x & 1)
        {
            *a = data[0] & 15;
            *b = data[1] >> 4;
            *c = data[width] & 15;
            *d = data[width + 1] >> 4;
        }
        else
        {
            *a = data[0] >> 4;
            *b = data[0] & 15;
            *c = data[width] >> 4;
            *d = data[width] & 15;
        }
    }
    else
    {
        data += y * width + x;
        *a = data[0];
        *b = data[1];
        *c = data[width];
        *d = data[width + 1];
    }
}

int ZPICOBJ::GetSysMemPixInterpolated(const float* point, int level, int* colors)
{
    short* image = reinterpret_cast<short*>(m_sysMem->GetRefNr(level + 1));
    float u = image[0] * point[0];
    float v = image[1] * point[1];
    int x = int(u), y = int(v);
    if (x >= image[0])
        return 0;
    if (y >= image[1])
        return 0;
    if (x < 0)
        return 0;
    if (y < 0)
        return 0;
    u -= x;
    v -= y;
    if (x + 1 >= image[0])
        x = image[0] - 2;
    if (y + 1 >= image[1])
        y = image[1] - 2;
    int result;
    if (m_maxColor > 255)
    {
        if (colors)
            ModuleDebugBreak();
        unsigned int* p = reinterpret_cast<unsigned int*>(image + 2) + y * image[0] + x;
        unsigned int a = p[0], b = p[1], c = p[image[0]], d = p[image[0] + 1];
        unsigned int top = InterpolateColor32(a, b, u);
        unsigned int bottom = InterpolateColor32(c, d, u);
        result = InterpolateColor32(top, bottom, v);
    }
    else
    {
        unsigned int* palette = reinterpret_cast<unsigned int*>(m_sysMem->GetRefNr(0));
        unsigned char ia, ib, ic, id;
        ReadIndex4(reinterpret_cast<unsigned char*>(image + 2), x, y, image[0], &ia, &ib, &ic, &id);
        unsigned int a = palette[ia], b = palette[ib], c = palette[ic], d = palette[id];
        unsigned int top = InterpolateColor32(a, b, u);
        unsigned int bottom = InterpolateColor32(c, d, u);
        result = InterpolateColor32(top, bottom, v);
        if (colors)
        {
            colors[0] = result;
            palette += 12;
            a = palette[ia >> 2];
            b = palette[ib >> 2];
            c = palette[ic >> 2];
            d = palette[id >> 2];
            top = InterpolateColor32(a, b, u);
            bottom = InterpolateColor32(c, d, u);
            colors[1] = InterpolateColor32(top, bottom, v);
        }
    }
    return result;
}

int ZPICOBJ::ReadGlobalPixel(const float* point, int* colors)
{
    float local[3];
    vcpy(local, point);
    GetLocalPoint(local);
    local[0] = (local[0] + m_pBaseGeom->Size()[0]) / (2 * m_pBaseGeom->Size()[0]);
    local[1] = (local[1] + m_pBaseGeom->Size()[1]) / (2 * m_pBaseGeom->Size()[1]);
    return ReadPixel(local, colors);
}

int ZPICOBJ::ReadPixel(const float*, int*)
{
    return 0;
}

void ZPICOBJ::Draw(ZRender* render, ZCAMERA*, const float* matrix, const float* pos)
{
    // The earlier Windows renderer took the scaled center and radius too.
    // Both release targets still compute the center before submitting the axes.
    float center[3], scaled[9];
    vscalar(center, m_pBaseGeom->Cen(), vlen(m_drawScale));
    vscalar(scaled + 6, matrix + 6, m_drawScale[0]);
    vscalar(scaled + 3, matrix + 3, m_drawScale[1]);
    vscalar(scaled, matrix, m_drawScale[2]);
    render->DrawBaseGeom(m_pBaseGeom, scaled, pos);
}

char* ZPicObjParameters =
    "bool bDisableCheckSum=false;"
    "data Squares;"
    "subpic PicName=Untitled;"
    "@int32 PicSize[2]=0,0;"
    "@int32 PicSplits[2]=0,0;"
    "bool Opacity=FALSE;"
    "bool TwoSided=FALSE;"
    "enum KeepInRam={VIDEO,VIDEO+SYS,SYS};"
    "@bool bOddAspect=FALSE;"
    "float OverrideSize[2]=0,0;"
    "@enum PictureFormat={RGB,ARGB,256,256A,16};"
    "@int32 PictureSize=0;";
