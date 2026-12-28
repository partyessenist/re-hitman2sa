#include "engine/zwindows/zscrollarea.h"
#include "engine/zwindows/winsys.h"
#include "engine/zstdlib/reftab_run.h"
#include "engine/zwindows/zwindow.h"
#include "engine/geomsbase/zroom.h"
#include "engine/geomsbase/zgeom_inline.h"
#include "engine/geomsbase/zcamera_render_inline.h"
#include "engine/enginedata/enginedatabase.h"
#include "engine/enginedata/savegame.h"
#include "engine/enginedata/loadgame.h"
#include "engine/system/sysmemnew.h"
#include "engine/zstdlib/dblk.h"
#include "engine/zstdlib/zmath_inline.h"

__declspec(dllexport) ZGEOMCLASSINFO ZScrollArea_ClassInfo("ZScrollArea", sizeof(ZScrollArea), "ZCONTROL", ZScrollArea::TypeID, 0, 0,
    ZGEOMAllocator<ZScrollArea>::AllocOne);

ZScrollArea::ZScrollArea(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZCONTROL(info, name, base)
{
    m_camera = 0;
    m_scrollbar = 0;
    m_priority = 3000;
    m_scroll = 0;
    m_dimensions[0] = 0;
    m_dimensions[1] = 0;
    m_active = false;
}

ZScrollArea::~ZScrollArea()
{
    delete m_camera;
    m_camera = 0;
}

bool ZScrollArea::Save(ZSaveGame* save)
{
    if (!ZCONTROL::Save(save))
        return false;
    *save << g_pSysInterface->m_engine->GeomPtrToRef(m_scrollbar);
    *save << g_pSysInterface->m_engine->GeomPtrToRef(m_camera);
    *save << m_priority;
    save->Add(m_dimensions, sizeof(m_dimensions));
    *save << m_scroll;
    *save << m_active;
    return true;
}

bool ZScrollArea::Load(ZLoadGame* load)
{
    if (!ZCONTROL::Load(load))
        return false;
    unsigned int ref;
    *load >> ref;
    m_scrollbar = static_cast<ZScrollbar*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
    *load >> ref;
    m_camera = static_cast<ZCAMERA*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
    *load >> m_priority;
    load->Get(m_dimensions, sizeof(m_dimensions));
    *load >> m_scroll;
    *load >> m_active;
    return true;
}

void ZScrollArea::ClassInit()
{
    ZCONTROL::ClassInit();
    Hide(true);
}

void ZScrollArea::ClassInit2()
{
    ZCONTROL::ClassInit2();
    SetScrollbar(m_scrollbar);
}

void ZScrollArea::ScrollToAbs(float position, bool update)
{
    position = float_ceil(position);
    if (position != m_scroll)
    {
        m_scroll = position;
        PositionUpdate(update);
    }
}

void ZScrollArea::PositionUpdate(bool update)
{
    if (m_active)
    {
        float matrix[9], position[3];
        GetRootTM(matrix, position);
        position[1] += m_scroll;
        m_camera->SetRootTM(matrix, position);
        if (update && m_scrollbar && GetContentHeight() > GetHeight())
            m_scrollbar->SetPosition(m_scroll / (GetContentHeight() - GetHeight()));
    }
}

void ZScrollArea::CreateCamera()
{
    if (!m_camera)
    {
        ZCAMERA* camera = GetSystem()->GetCamera();
        m_camera = static_cast<ZCAMERA*>(camera->Duplicate(g_pSysInterface->m_engine->m_pRoot, 0,
            MYSTR(objectName(this)) + "_" + "Camera", 0, false));
        SetupCamera(m_camera);
    }
}

void ZScrollArea::SetupCamera(ZCAMERA* camera)
{
    if (camera)
    {
        float pos[3] = { 0, 0, 0 };
        for (ZGEOM* geom = this; geom && geom->IsDerivedFrom(ZWINGROUP::TypeID); geom = geom->Parent())
        {
            geom->Zvmmul(pos);
            vadd(pos, geom->m_pBaseGeom->Pos());
        }
        if (m_dimensions[0] < 1)
            m_dimensions[0] = 1;
        if (m_dimensions[1] < 1)
            m_dimensions[1] = 1;
        float viewport[4];
        float y = g_pSysInterface->m_displayHeight - pos[1] - m_dimensions[1];
        viewport[0] = pos[0] / g_pSysInterface->m_displayWidth;
        viewport[1] = y / g_pSysInterface->m_displayHeight;
        viewport[2] = GetSystem()->m_widthScale * m_dimensions[0] / g_pSysInterface->m_displayWidth;
        viewport[3] = m_dimensions[1] / g_pSysInterface->m_displayHeight;
        viewport[0] = viewport[0] > 0 ? viewport[0] : 0;
        viewport[1] = viewport[1] > 0 ? viewport[1] : 0;
        viewport[2] = viewport[2] < 1 - viewport[0] ? viewport[2] : 1 - viewport[0];
        viewport[3] = viewport[3] < 1 - viewport[1] ? viewport[3] : 1 - viewport[1];
        camera->SetViewport(viewport);
        PositionUpdate(true);
        camera->SetCameraRoot(g_pSysInterface->m_engine->GeomPtrToRef(this));
        camera->m_priority = m_priority;
        camera->m_flags |= ZCAMERA::SkipClear;
        camera->ActivateCam();
    }
}

void ZScrollArea::DestroyCamera()
{
    if (m_camera)
    {
        delete m_camera;
        m_camera = 0;
    }
}

void ZScrollArea::CopyDataBlock(DBLK* block)
{
    ZCONTROL::CopyDataBlock(block);
    int size;
    unsigned int ref;
    block->Get(&size, 1);
    m_dimensions[0] = (float)size;
    block->Get(&size, 1);
    m_dimensions[1] = (float)size;
    block->Get(&ref, 1);
    m_scrollbar = static_cast<ZScrollbar*>(ResolveReference(ref));
    block->NextBlock();
}

void ZScrollArea::Hide(bool hidden)
{
    ZCONTROL::Hide(true);
    if (hidden)
        DisableCamera();
    else
    {
        CreateCamera();
        EnableCamera();
    }
}

void ZScrollArea::ClassFrameUpdate()
{
}

void ZScrollArea::EnableCamera()
{
    if (m_camera && !m_active)
    {
        m_active = true;
        g_pSysInterface->m_currentRender->RemoveCamera(m_camera);
        AddRenderCamera(g_pSysInterface->m_currentRender, m_camera);
        GetSystem()->AddCamera(m_camera);
        PositionUpdate(true);
        ShowHideScrollbar();
    }
}

void ZScrollArea::DisableCamera()
{
    if (m_camera)
    {
        m_active = false;
        g_pSysInterface->m_currentRender->RemoveCamera(m_camera);
        GetSystem()->RemoveCamera(m_camera);
    }
}

bool ZScrollArea::OnScrollbarChange(unsigned int sender, float position)
{
    if (m_scrollbar && g_pSysInterface->m_engine->GeomPtrToRef(m_scrollbar) == sender)
    {
        ScrollToAbs((GetContentHeight() - GetHeight()) * position, true);
        return true;
    }
    return false;
}

static inline void UpdateScrollDimensions(ZScrollArea* area)
{
    if (area->m_camera)
        area->SetupCamera(area->m_camera);
    area->ShowHideScrollbar();
}

void ZScrollArea::SetHeight(int height)
{
    m_dimensions[1] = (float)height;
    UpdateScrollDimensions(this);
}

void ZScrollArea::SetWidth(int width)
{
    m_dimensions[0] = (float)width;
    UpdateScrollDimensions(this);
}

void ZScrollArea::SetDimensions(float* dimensions)
{
    m_dimensions[0] = dimensions[0];
    m_dimensions[1] = dimensions[1];
    UpdateScrollDimensions(this);
}

void ZScrollArea::AttachGeom(ZBaseGeom* geom, bool update, bool adjust)
{
    ZGROUP::AttachGeom(geom, update, adjust);
    ShowHideScrollbar();
}

void ZScrollArea::SetScrollbar(ZScrollbar* scrollbar)
{
    if (m_scrollbar)
        GetSystem()->RemoveSubscriber(ZWM_SCROLLBAR_CHANGE,
            g_pSysInterface->m_engine->GeomPtrToRef(m_scrollbar), this);
    m_scrollbar = scrollbar;
    if (scrollbar)
    {
        scrollbar->SetOwner(g_pSysInterface->m_engine->GeomPtrToRef(this));
        GetSystem()->AddSubscriber(ZWM_SCROLLBAR_CHANGE,
            g_pSysInterface->m_engine->GeomPtrToRef(m_scrollbar), this, 10.0f, true);
    }
    ShowHideScrollbar();
}

void ZScrollArea::ShowHideScrollbar()
{
    if (m_scrollbar)
    {
        if (GetContentHeight() >= GetHeight() && m_camera)
            m_scrollbar->Hide(false);
        else
            m_scrollbar->Hide(true);
    }
}

#pragma pack(push, 1)
class CAutoScroller : public CBaseEvent<ZScrollArea>
{
public:
    virtual void Init(ZScrollArea*, DBREAD&);
    virtual int Command(unsigned short, void*);
    virtual void FrameUpdate();

    unsigned short m_start, m_stop;
    float m_speed;
    bool m_started, m_keepPosition;
};

class CAutoLayout : public CBaseEvent<ZWINGROUP>
{
public:
    virtual void Init(ZWINGROUP*, DBREAD&);
    virtual void FrameUpdate();

    REFTAB32 m_items;
    int m_spacing;
    bool m_horizontal, m_fixedStep;
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZScrollArea_AutoScroller_ClassInfo(
    "ZScrollArea_AutoScroller", sizeof(CAutoScroller), 0, "AutoScroller", "ZScrollArea",
    10, EventType::Init | EventType::End | EventType::Command,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CAutoScroller>::AllocOne);

__declspec(dllexport) ZROUTCLASSINFO ZWINGROUP_AutoLayout_ClassInfo(
    "ZWINGROUP_AutoLayout", sizeof(CAutoLayout), 0, "AutoLayout", "ZWINGROUP",
    10, EventType::Init | EventType::End | EventType::FrameUpdate,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CAutoLayout>::AllocOne);

void CAutoScroller::Init(ZScrollArea*, DBREAD& input)
{
    m_start = (unsigned short)input;
    m_stop = (unsigned short)input;
    m_speed = (float)input;
    m_keepPosition = (int)input != 0;
    m_started = false;
    if (!m_start)
        Activate(EventType::FrameUpdate);
    if (!m_keepPosition)
    {
        float position[3];
        m_geom->m_pBaseGeom->GetPos(position);
        position[0] = (float)((g_pSysInterface->m_displayWidth - m_geom->GetWidth()) / 2);
        position[1] = g_pSysInterface->m_displayHeight * 0.125f;
        m_geom->SetHeight((int)(g_pSysInterface->m_displayHeight * 0.75f));
        m_geom->SetPos(position);
    }
}

int CAutoScroller::Command(unsigned short command, void*)
{
    if (command == m_start)
    {
        m_geom->ScrollToAbs(0, true);
        m_geom->GetSystem()->PushWindow(static_cast<ZWINDOW*>(m_geom->Parent()));
        m_geom->Hide(false);
        Activate(EventType::FrameUpdate);
    }
    else if (command == m_stop)
        Deactivate(EventType::FrameUpdate, false);
    return 0;
}

void CAutoScroller::FrameUpdate()
{
    if (!m_started && !m_keepPosition)
        m_started = true;
    m_geom->ScrollToAbs(m_geom->m_scroll + g_pSysInterface->m_frameDelta * m_speed, true);
}

void CAutoLayout::Init(ZWINGROUP*, DBREAD& input)
{
    input.GetRefTab(&m_items);
    m_spacing = (int)input;
    m_horizontal = (int)input != 0;
    m_fixedStep = (int)input != 0;
}

void CAutoLayout::FrameUpdate()
{
    Deactivate(EventType::FrameUpdate, false);
    int position = 0;
    if (m_geom->IsDerivedFrom(ZScrollArea::TypeID))
        position = static_cast<ZScrollArea*>(m_geom)->GetHeight();
    REFTAB* items = &m_items;
    if (items)
    {
        RefRun run;
        REH2_FOR_EACH_REF(items, run, ref)
        {
            ZGEOM* item = g_pSysInterface->m_engine->GeomRefToPtr(ref);
            if (item)
            {
                int axis = !m_horizontal;
                float pos[3];
                item->m_pBaseGeom->GetPos(pos);
                pos[axis] = (float)position;
                item->SetPos(pos);
                if (m_fixedStep)
                    position += m_spacing;
                else
                    position += item->m_pBaseGeom->Size()[axis] * 2 + m_spacing;
            }
        }
    }
}

void ZScrollArea::SetCameraPri(unsigned int priority)
{
    m_priority = priority;
    if (m_active)
    {
        g_pSysInterface->m_currentRender->RemoveCamera(m_camera);
        g_pSysInterface->m_currentRender->AddCamera(m_camera, (float)m_priority);
    }
}

void ZScrollArea::CalcRealCenSize(float* center, float* size) const
{
    size[0] = m_dimensions[0] * 0.5f;
    size[1] = m_dimensions[1] * 0.5f;
    size[2] = 0;
    vcpy(center, size);
}
