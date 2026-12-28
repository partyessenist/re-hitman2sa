#include "engine/geomsbase/zcamera.h"
#include "engine/geomsbase/zgroup.h"
#include "engine/enginedata/enginedatabase.h"
#include "engine/system/sysinterface.h"
#include "engine/drawing/renderbase.h"
#include "engine/zstdlib/dblk.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zmath_inline.h"
#include "engine/geomsbase/zcamera_inline.h"

#pragma pack(push, 1)
class ZHM2OverlayCamera : public ZCAMERA
{
public:
    enum { TypeID = 0x400426 };
    ZHM2OverlayCamera(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base);
    virtual void DrawGeoms(ZRender* render);
    virtual void CopyDataBlock(DBLK* block);
    virtual void CopyData(const ZGEOM* source);
    void DrawOverlay(ZRender* render);

    unsigned int m_overlay;
    float m_distanceB;
};
#pragma pack(pop)

__declspec(dllexport) ZGEOMCLASSINFO ZHM2OverlayCamera_ClassInfo("ZHM2OverlayCamera", sizeof(ZHM2OverlayCamera),
    "ZCAMERA", ZHM2OverlayCamera::TypeID, 0, 0, ZGEOMAllocator<ZHM2OverlayCamera>::AllocOne);

ZHM2OverlayCamera::ZHM2OverlayCamera(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZCAMERA(info, name, base)
{
    m_overlay = 0;
    m_distanceB = 100.0f;
}

void ZHM2OverlayCamera::DrawGeoms(ZRender* render)
{
    ZCAMERA::DrawGeoms(render);
    DrawOverlay(render);
}

void ZHM2OverlayCamera::DrawOverlay(ZRender* render)
{
    ZGROUP* overlay = static_cast<ZGROUP*>(g_pSysInterface->m_engine->GeomRefToPtr(m_overlay));
    if (!overlay)
        return;

    float fov = m_fieldOfView * 57.295776f;
    int flags = m_flags;
    m_flags |= ZCAMERA::SkipClear;
    float nearDistance = m_nearDistance;
    float farDistance = m_viewDistance;
    SetFOV(60.0f);
    SetNear(0.1f);
    SetFar(3000.0f);
    SetCam6ClipPlanes(m_fieldOfView, m_nearDistance, m_viewDistance,
                      render->GetSizeX(), render->GetSizeY(), render->PixelAspectXY());
    render->BeginCamera(this, 0);

    ClipPlaneBuffer planes;
    unsigned int count = GetDrawPlanes(m_planes, planes);

    V3 forward, position;
    M33 matrix;
    vset(position, 0.0f, 0.0f, -m_distanceB);
    vset(forward, 0.0f, 0.0f, 1.0f);
    createmat(matrix, forward, 0);
    DrawVisibleGeomsRecur(render, overlay, planes, count, matrix, position);
    render->EndCamera();

    m_flags = flags;
    SetFOV(fov);
    SetNear(nearDistance);
    SetFar(farDistance);
}

void ZHM2OverlayCamera::CopyDataBlock(DBLK* block)
{
    m_classInfo = &ZHM2OverlayCamera_ClassInfo;
    ZCAMERA::CopyDataBlock(block);
    block->Get(&m_overlay, 1);
    block->Get(&m_distanceB, 1);
    block->NextBlock();
}

void ZHM2OverlayCamera::CopyData(const ZGEOM* source)
{
    ZCAMERA::CopyData(source);
    const ZHM2OverlayCamera* camera = static_cast<const ZHM2OverlayCamera*>(source);
    m_overlay = camera->m_overlay;
    m_distanceB = camera->m_distanceB;
}
