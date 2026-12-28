#include "engine/zwindows/winsys.h"
#include "engine/system/uprintf.h"
#include "engine/geomsbase/zlist.h"
#include "engine/zwindows/label_inline.h"
#include "engine/zwindows/windowalignment.h"
#include "engine/drawing/drawmode.h"
#include "engine/zwindows/controlstate.h"
#include "engine/zstdlib/zstring.h"
#include "engine/zwindows/winevents.h"
#include "engine/zwindows/windowfaces_inline.h"
#include "engine/geomsbase/zgroup_inline.h"
#include "engine/zstdlib/dblk.h"
#include "engine/enginedata/enginedatabase.h"

#include "engine/zstdlib/zmath_types.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zmath_inline.h"
#include "engine/zstdlib/bounds_inline.h"

#include "engine/enginedata/savegame.h"
#include "engine/enginedata/loadgame.h"
#include "engine/drawing/renderbase.h"
#include "engine/system/module_debug.h"
#include "engine/drawing/renderbasedll.h"
#include "engine/drawing/zprimcontrolbase.h"
#include "engine/drawing/prims.h"
#include "engine/drawing/spritearray.h"
#include "engine/zstdlib/ccom.h"
#include "engine/enginedata/scenegeom_inline.h"
#include "engine/zstdlib/reftab.h"
#include "engine/geomsbase/zcamera.h"
#include "engine/zwindows/window_projection_inline.h"
#include "engine/enginedata/resourcecollection.h"
#include <string.h>
#include "engine/geomsbase/geomcenter.h"

static bool usingDirect3D;

extern char* __fastcall InsertSpace(int count);

__declspec(dllexport) ZGEOMCLASSINFO ZCHAROBJ_ClassInfo("ZCHAROBJ", sizeof(ZCHAROBJ), "ZWINOBJ", ZCHAROBJ::TypeID, 0, 0,
    ZGEOMAllocator<ZCHAROBJ>::AllocOne);
__declspec(dllexport) ZGEOMCLASSINFO ZWINOBJ_ClassInfo("ZWINOBJ", sizeof(ZWINOBJ), "ZSTDOBJ", ZWINOBJ::TypeID, 0, 0,
    ZGEOMAllocator<ZWINOBJ>::AllocOne);
__declspec(dllexport) ZGEOMCLASSINFO ZWINGROUP_ClassInfo("ZWINGROUP", sizeof(ZWINGROUP), "ZGROUP", ZWINGROUP::TypeID, 0, 0,
    ZGEOMAllocator<ZWINGROUP>::AllocOne);
// Windows registers ZFONT at the same size as its parent, with a null allocator.
__declspec(dllexport) ZGEOMCLASSINFO ZFONT_ClassInfo("ZFONT", sizeof(ZFONT), "ZWINOBJ", 0x20002f, 0, 0, 0);

ZWINGROUP::ZWINGROUP(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZGROUP(info, name, base), m_system(0)
{
}

void ZWINGROUP::CopyDataBlock(DBLK* block)
{
    ZGROUP::CopyDataBlock(block);
    block->NextBlock();
}

void ZWINGROUP::CopyData(const ZGEOM* source)
{
    ZGROUP::CopyData(source);
}

void ZWINGROUP::ClassInit()
{
    ZGROUP::ClassInit();
    float matrix[9] = { 0, 0, 1, 0, 1, 0, 1, 0, 0 };
    SetMat(matrix);
}

int ZWINGROUP::ClassCommand(unsigned short command, void* data)
{
    if (command == ZWMEVENT::Command)
    {
        ZWMEVENT* event = static_cast<ZWMEVENT*>(data);
        event->handled = WndMessage(event);
    }
    else
        ZGROUP::ClassCommand(command, data);
    return 0;
}

bool ZWINGROUP::WndMessage(ZWMEVENT*)
{
    return false;
}

// Compare XYZ in caller order. Passing the first pointer by value
// changes the scalar Draw code.
static inline bool WindowPositionChanged(const float* const& a, const float* b)
{
    return a[0] != b[0] || a[1] != b[1] || a[2] != b[2];
}

void ZWINGROUP::SetPos(const float* position)
{
    const ZBaseGeom* geom;
    V3 old;
    m_pBaseGeom->GetPos(old);
    if (WindowPositionChanged(position, old))
    {
        ZGROUP::SetPos(position);
        geom = m_pBaseGeom;
        for (; geom; RecurGetNext(&geom))
            if (geom->IsDerivedFrom(ZWINOBJ::TypeID) && geom->m_pExtraGeom)
                static_cast<ZWINOBJ*>(geom->m_pExtraGeom)->m_positionChanged = true;
    }
}

ZWINDOWS* ZWINGROUP::GetSystem()
{
    if (m_system)
        return m_system;

    if (IsDerivedFrom(ZWINDOWS::TypeID))
        m_system = static_cast<ZWINDOWS*>(this);
    else if (Parent()->IsDerivedFrom(ZWINGROUP::TypeID))
        m_system = static_cast<ZWINGROUP*>(Parent())->GetSystem();
    return m_system;
}

void ZWINGROUP::GetMouseColi(SMouseColi* hit, float* position, float* matrix)
{
    float local[3], transform[9];
    vadd(local, position, m_pBaseGeom->Pos());
    vmmul(local, m_pBaseGeom->Mat());
    mmmul(transform, matrix, m_pBaseGeom->Mat());
    for (ZBaseGeom* geom = m_first; geom; geom = geom->Next)
    {
        if (geom->Control() & BaseGeomControl::InactiveOrHidden)
            continue;
        ZGEOM* child = geom->m_pExtraGeom;
        if (!child)
            continue;
        if (child->IsDerivedFrom(ZWINGROUP::TypeID))
        {
            ZWINGROUP* group = static_cast<ZWINGROUP*>(child);
            if (!(group->m_groupControl & ZGROUP::SkipParentTraversal))
                group->GetMouseColi(hit, local, transform);
        }
        else if (child->IsDerivedFrom(ZWINOBJ::TypeID))
            static_cast<ZWINOBJ*>(child)->GetMouseColi(hit, local, transform);
    }
}

ZWINOBJ::ZWINOBJ(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZSTDOBJ(info, name, base), m_color(0xffffffff), m_drawMode(0),
      m_alignment(WindowAlign::Left | WindowAlign::Top), m_type(ControlState::AlwaysVisible), m_alpha(255)
{
    m_scale[1] = m_scale[0] = 1.0f;
    m_sprites = 0;
    m_spriteCount = 0;
    m_arrayCount = 0;
    m_arrays = 0;
    m_positionChanged = false;
    m_shared = false;
    m_offset[1] = m_offset[0] = 0.0f;
    vset(m_lastPosition, 1e38f, 1e38f, 1e38f);
}

ZWINOBJ::~ZWINOBJ()
{
    RemoveGeometry();
}

void ZWINOBJ::CopyDataBlock(DBLK* block)
{
    ZSTDOBJ::CopyDataBlock(block);
    unsigned int type, alpha, alignment;
    block->Get(&type, 1);
    block->Get(&m_drawMode, 1);
    block->Get(&alpha, 1);
    if (alpha > 255)
        alpha = 255;
    m_alpha = alpha;
    block->Get(&alignment, 1);
    m_type = 1u << type;
    switch (alignment)
    {
    case 0: m_alignment = WindowAlign::Left | WindowAlign::Top; break;
    case 1: m_alignment = WindowAlign::Right | WindowAlign::Top; break;
    case 2: m_alignment = WindowAlign::CenterX | WindowAlign::Top; break;
    case 3: m_alignment = WindowAlign::Left | WindowAlign::Bottom; break;
    case 4: m_alignment = WindowAlign::Right | WindowAlign::Bottom; break;
    case 5: m_alignment = WindowAlign::CenterX | WindowAlign::Bottom; break;
    case 6: m_alignment = WindowAlign::Left | WindowAlign::CenterY; break;
    case 7: m_alignment = WindowAlign::Right | WindowAlign::CenterY; break;
    case 8: m_alignment = WindowAlign::CenterX | WindowAlign::CenterY; break;
    case 9: m_alignment = WindowAlign::Left; break;
    case 10: m_alignment = WindowAlign::Right; break;
    case 11: m_alignment = WindowAlign::CenterX; break;
    case 12: m_alignment = WindowAlign::Top; break;
    case 13: m_alignment = WindowAlign::Bottom; break;
    case 14: m_alignment = WindowAlign::CenterY; break;
    case 15: m_alignment = WindowAlign::None; break;
    }
    block->NextBlock();
}

void ZWINOBJ::Hide(bool hide)
{
    g_pSysInterface->m_engine->UnlockMinMax();
    ZSTDOBJ::Hide(hide);
    g_pSysInterface->m_engine->LockMinMax();
}

void ZWINOBJ::CopyData(const ZGEOM* source)
{
    ZSTDOBJ::CopyData(source);
    if (!source->IsDerivedFrom(ZWINOBJ::TypeID))
        return;

    const ZWINOBJ* window = static_cast<const ZWINOBJ*>(source);
    RemoveGeometry();
    m_color = window->m_color;
    m_scale[0] = window->m_scale[0];
    m_scale[1] = window->m_scale[1];
    m_type = window->m_type;
    m_drawMode = window->m_drawMode;
    m_alpha = window->m_alpha;
    m_alignment = window->m_alignment;
    m_offset[0] = window->m_offset[0];
    m_offset[1] = window->m_offset[1];
    m_sprites = window->m_sprites;
    if (!window->m_shared && window->m_sprites)
    {
        // Windows uses the destination count even after RemoveGeometry.
        m_sprites = g_pSysInterface->m_renderer->m_frame->AllocSpriteArrayUV(m_spriteCount);
        memcpy(m_sprites, window->m_sprites, m_spriteCount * sizeof(SSpriteArrayElementUV));
    }
    m_shared = window->m_shared;
    if (window->m_arrays)
    {
        m_arrayCount = window->m_arrayCount;
        m_handles = g_pSysInterface->m_renderer->m_frame->AllocPrimList(m_arrayCount);
        m_arrays = g_pSysInterface->m_renderer->m_frame->AllocSpriteArrays(m_arrayCount);
        for (unsigned int i = 0; i < m_arrayCount; ++i)
        {
            m_arrays[i].pSpritesUV = m_sprites + (window->m_arrays[i].pSpritesUV - window->m_sprites);
            m_arrays[i].lNumSprites = window->m_arrays[i].lNumSprites;
            SPrimSpritesArray* data = static_cast<SPrimSpritesArray*>(
                g_pSysInterface->m_renderer->m_frame->GetPrimData(window->m_handles[i]));
            m_handles[i] = CreateSpriteArray(data->lTextureId, data->lDrawMode, SPRITETYPE_ARRAY_UV);
        }
    }
    m_lastPosition[0] = m_lastPosition[1] = m_lastPosition[2] = 0.0f;
    mreset(m_matrix);
    m_drawPosition[0] = m_drawPosition[1] = m_drawPosition[2] = 0.0f;
    m_drawScale[0] = m_drawScale[1] = m_drawScale[2] = 0.0f;
}

void ZWINOBJ::LoadInit()
{
    SetDrawing();
}

void ZWINOBJ::ClassInit()
{
    usingDirect3D = stristr(g_pSysInterface->m_currentRender->GetRenderName(), "Direct3D") != 0;
    ZSTDOBJ::ClassInit();
    float matrix[9] = { 0, 0, 1, 0, 1, 0, 1, 0, 0 };
    SetMat(matrix);
    LoadInit();
}

bool ZWINOBJ::Save(ZSaveGame* save)
{
    ZSTDOBJ::Save(save);
    *save << m_color;
    *save << m_drawMode;
    save->Add(&m_alpha, 1);
    *save << m_alignment;
    *save << m_type;
    save->Add(m_scale, sizeof(m_scale));
    save->Add(m_offset, sizeof(m_offset));
    *save << m_shared;
    SaveGeometry(save);
    return true;
}

bool ZWINOBJ::Load(ZLoadGame* load)
{
    LoadInit();
    if (!ZSTDOBJ::Load(load))
        return false;
    *load >> m_color;
    *load >> m_drawMode;
    load->Get(&m_alpha, 1);
    *load >> m_alignment;
    *load >> m_type;
    load->Get(m_scale, sizeof(m_scale));
    load->Get(m_offset, sizeof(m_offset));
    *load >> m_shared;
    LoadGeometry(load);
    m_positionChanged = true;
    return true;
}

void ZWINOBJ::SaveGeometry(ZSaveGame* save)
{
    *save << m_spriteCount;
    if (m_spriteCount)
    {
        save->Add(m_sprites, m_spriteCount * sizeof(SSpriteArrayElementUV));
        *save << m_arrayCount;
        for (unsigned int i = 0; i < m_arrayCount; ++i)
        {
            SSpriteArray array = m_arrays[i];
            array.pSpritesUV = (SSpriteArrayElementUV*)(array.pSpritesUV - m_sprites);
            save->Add(&array, sizeof(array));
        }
        save->Add(m_handles, m_arrayCount * sizeof(unsigned int));
    }
}

void ZWINOBJ::LoadGeometry(ZLoadGame* load)
{
    *load >> m_spriteCount;
    if (m_spriteCount)
    {
        m_sprites = g_pSysInterface->m_renderer->m_frame->AllocSpriteArrayUV(m_spriteCount);
        load->Get(m_sprites, m_spriteCount * sizeof(SSpriteArrayElementUV));
        *load >> m_arrayCount;
        m_arrays = g_pSysInterface->m_renderer->m_frame->AllocSpriteArrays(m_arrayCount);
        for (unsigned int i = 0; i < m_arrayCount; ++i)
        {
            load->Get(&m_arrays[i], sizeof(SSpriteArray));
            m_arrays[i].pSpritesUV = m_sprites + (unsigned int)m_arrays[i].pSpritesUV;
        }
        m_handles = g_pSysInterface->m_renderer->m_frame->AllocPrimList(m_arrayCount);
        load->Get(m_handles, m_arrayCount * sizeof(unsigned int));
    }
    else
    {
        m_sprites = 0;
        m_arrays = 0;
        m_handles = 0;
    }
    m_shared = false;
    RecalcMaxMin();
}

void ZWINOBJ::Load2()
{
    ClassInit2();
}

class ZWINOBJSPRITEHOLDER : public ZLIST
{
public:
    ZWINOBJSPRITEHOLDER(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
        : ZLIST(info, name, base)
    {
        unsigned int ref = ReadSceneCom("rWINOBJSPRITEHOLDER");
        ZGEOM* current = g_pSysInterface->m_engine->GeomRefToPtr(ref);
        if (current && current != this)
            ModuleDebugBreak();
        SetSceneGeomRef("rWINOBJSPRITEHOLDER", this, CCOM_TYPE_REF);
        m_refs = new REFTAB32;
    }

    virtual void SaveCleanup(bool before)
    {
        if (before)
            g_pSysInterface->m_engine->GetSceneCom()->RemoveVal("rWINOBJSPRITEHOLDER", 0);
        else
            SetSceneGeomRef("rWINOBJSPRITEHOLDER", this, CCOM_TYPE_REF);
    }
};

__declspec(dllexport) ZGEOMCLASSINFO ZWINOBJSPRITEHOLDER_ClassInfo("ZWINOBJSPRITEHOLDER", sizeof(ZWINOBJSPRITEHOLDER),
    "ZLIST", 0x8000049, 0, 0, ZGEOMAllocator<ZWINOBJSPRITEHOLDER>::AllocOne);

REFTAB* GetFreeSpriteArraysList()
{
    unsigned int ref = ReadSceneCom("rWINOBJSPRITEHOLDER");
    ZLIST* list = static_cast<ZLIST*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
    if (!ref)
        ModuleDebugBreak();
    if (!list)
        return 0;
    return list->m_refs;
}

void ZWINOBJ::RemoveGeometry()
{
    m_positionChanged = false;
    if (m_sprites && !m_shared)
    {
        g_pSysInterface->m_renderer->m_frame->FreeSpriteArrayUV(m_sprites, m_spriteCount);
        m_sprites = 0;
        m_spriteCount = 0;
    }
    if (m_handles && !m_shared)
    {
        for (unsigned int i = 0; i < m_arrayCount; ++i)
            if (GetFreeSpriteArraysList())
                FreeSpriteArray(m_handles[i]);
        g_pSysInterface->m_renderer->m_frame->FreePrimList(m_handles, m_arrayCount);
        m_handles = 0;
    }
    if (m_arrays && !m_shared)
    {
        g_pSysInterface->m_renderer->m_frame->FreeSpriteArrays(m_arrays, m_arrayCount);
        m_arrays = 0;
        m_arrayCount = 0;
    }
}

unsigned int ZWINOBJ::CreateSpriteArray(unsigned int texture, unsigned int mode, SPRITETYPE type)
{
    REFTAB* list = GetFreeSpriteArraysList();
    if (list)
    {
        RefRun run;
        list->RunInitNxtRef(&run);
        unsigned int handle = list->RunNxtRef(&run);
        if (run._RunPtr)
        {
            list->RunDelRef(&run);
            SPrimSpritesArray* data = static_cast<SPrimSpritesArray*>(
                g_pSysInterface->m_renderer->m_frame->GetPrimData(handle));
            InitSpriteArray(*data, texture, mode, type);
            return handle;
        }
    }
    return g_pSysInterface->m_renderer->m_frame->CreateSpriteArray(texture, mode, type);
}

void ZWINOBJ::FreeSpriteArray(unsigned int handle)
{
    GetFreeSpriteArraysList()->Add(handle);
}

inline void ZWINOBJ::UpdateSpriteColors()
{
    if (m_sprites)
        for (unsigned int i = 0; i < m_spriteCount; ++i)
            g_pSysInterface->m_renderer->m_frame->ColorUTOIU(&m_sprites[i].lColor, &m_color);
}

void ZWINOBJ::SetColor(unsigned int color)
{
    if ((m_color ^ color) & 0xffffff)
    {
        m_color = (m_alpha << 24) | color;
        UpdateSpriteColors();
    }
}

void ZWINOBJ::SetAlpha(unsigned int alpha)
{
    if (alpha == 255)
    {
        if (m_drawMode & DrawMode::Blend)
            SetDrawMode(m_drawMode & ~DrawMode::Blend, -1);
    }
    else if (!(m_drawMode & DrawMode::Blend))
        SetDrawMode(m_drawMode | DrawMode::Blend, -1);

    m_alpha = alpha;
    m_color = (m_color & 0xffffff) | (alpha << 24);
    UpdateSpriteColors();
}

static inline unsigned int PackWindowColor(const float* color)
{
    const float scale = 1.0f / 255.0f;
    float r = color[0] * scale;
    float g = color[1] * scale;
    float b = (float)(color[2] * scale);
    return ((int)(r * 0xff0000) & 0xff0000) |
           ((int)(g * 0xff00) & 0xff00) |
           ((int)(b * 0xff) & 0xff);
}

void ZWINOBJ::SetColor(const float* color)
{
    SetColor(PackWindowColor(color));
}

unsigned int ZWINOBJ::CalcDrawMode(int mode, int) const
{
    unsigned int flags = DrawMode::Window;
    switch (mode)
    {
    case 0: break;
    case 1: flags = DrawMode::Window | DrawMode::Additive; break;
    case 2: flags = DrawMode::Window | DrawMode::Subtractive; break;
    case 3: flags = DrawMode::Window | DrawMode::Blend; break;
    case 4: flags = DrawMode::Window | DrawMode::Multiply; break;
    case 5: flags = DrawMode::Window | DrawMode::Opacity; break;
    case 6: flags = DrawMode::Window | DrawMode::Opacity | DrawMode::Blend; break;
    default:
        (char*)CalcTotalNameShort(true);
    }
    return flags;
}

void ZWINOBJ::SetDrawing()
{
    SetDrawMode(GetDrawMode(), -1);
}

unsigned int ZWINOBJ::GetDrawMode() const
{
    return m_drawMode < 7 ? CalcDrawMode(m_drawMode, m_alpha) : m_drawMode;
}

void ZWINOBJ::SetDrawMode(unsigned int mode, int alpha)
{
    m_drawMode = mode;
    if (alpha != -1)
        m_drawMode |= DrawMode::Blend;
    if (m_arrays)
    {
        for (unsigned int i = 0; i < m_arrayCount; ++i)
        {
            SPrimSpritesArray* data = static_cast<SPrimSpritesArray*>(
                g_pSysInterface->m_renderer->m_frame->GetPrimData(m_handles[i]));
            data->lDrawMode = m_drawMode;
        }
    }
}

void ZWINOBJ::SetPos(const float* position)
{
    const float* old = m_pBaseGeom->Pos();
    if (WindowPositionChanged(position, old))
    {
        ZSTDOBJ::SetPos(position);
        m_positionChanged = true;
    }
}

void ZWINOBJ::SetMat(const float* matrix)
{
    if (memcmp(matrix, m_pBaseGeom->Mat(), 9 * sizeof(float)))
    {
        ZSTDOBJ::SetMat(matrix);
        m_positionChanged = true;
    }
}

void ZWINOBJ::SetScale(float* scale, bool)
{
    if (m_scale[0] != scale[0] || m_scale[1] != scale[1])
    {
        m_scale[0] = scale[0];
        m_scale[1] = scale[1];
        m_positionChanged = true;
        RecalcMaxMin();
    }
}

void ZWINOBJ::SetAlignment(unsigned int alignment)
{
    if (alignment != m_alignment)
    {
        m_alignment = alignment;
        RecalcMaxMin();
        m_positionChanged = true;
    }
}

void ZWINOBJ::CalcCenSize()
{
    ZSTDOBJ::CalcCenSize();
    float center[3], size[3];
    if (m_arrays)
    {
        V3 low, high;
        vset(high, -1e38f, -1e38f, -1e38f);
        vset(low, 1e38f, 1e38f, 1e38f);
        for (unsigned int i = 0; i < m_arrayCount; ++i)
        {
            SSpriteArray& array = m_arrays[i];
            SSpriteArrayElementUV* sprite = array.pSpritesUV;
            for (unsigned int j = 0; j < array.lNumSprites; ++sprite, ++j)
            {
                float half[3], corner[3];
                half[0] = sprite->fScale[0] * 0.5f;
                half[1] = sprite->fScale[1] * 0.5f;
                half[2] = corner[2] = 0;
                v2sub(corner, sprite->p, half);
                vmin(low, corner);
                v2add(corner, sprite->p, half);
                vmax(high, corner);
            }
        }
        vsub(size, high, low);
        vadd(center, high, low);
        center[1] = -center[1];
        center[0] = center[0] * m_scale[0] * 0.5f;
        center[1] = center[1] * m_scale[1] * 0.5f;
        size[0] = size[0] * m_scale[0] * 0.5f;
        size[1] = size[1] * m_scale[1] * 0.5f;
    }
    else
    {
        REH2_READ_GEOM_BOX(m_pBaseGeom, center, size);
        center[0] *= m_scale[0];
        center[1] *= m_scale[1];
        size[0] *= m_scale[0];
        size[1] *= m_scale[1];
    }
    m_pBaseGeom->SetCen(center);
    m_pBaseGeom->SetSize(size);
    m_pBaseGeom->SetRadius(BoundsRadius(size));
    m_offset[1] = m_offset[0] = 0;
    if (m_alignment & WindowAlign::HorizontalMask)
    {
        float x = -center[0];
        if (m_alignment & WindowAlign::Left)
            x += m_pBaseGeom->Size()[0];
        else if (m_alignment & WindowAlign::Right)
            x -= m_pBaseGeom->Size()[0];
        m_offset[0] = float_floor(x + 1.0f / 8192.0f);
    }
    if (m_alignment & WindowAlign::VerticalMask)
    {
        float y = -center[1];
        if (m_alignment & WindowAlign::Top)
            y += m_pBaseGeom->Size()[1];
        if (m_alignment & WindowAlign::Bottom)
            y -= m_pBaseGeom->Size()[1];
        m_offset[1] = float_floor(y + 1.0f / 8192.0f);
    }
    v2add(center, m_offset);
    m_positionChanged = true;
}

void ZWINGROUP::CalcRealCenSize(float* center, float* size) const
{
    V3 low, high;
    vset(low, 1e38f, 1e38f, 1e38f);
    vset(high, -1e38f, -1e38f, -1e38f);
    for (ZBaseGeom* geom = m_first; geom; geom = geom->Next)
    {
        if (geom->Control() & BaseGeomControl::InactiveOrHidden)
            continue;
        V3 first, last, childCenter;
        if (geom->IsDerivedFrom(ZWINGROUP::TypeID))
        {
            V3 childSize;
            static_cast<ZWINGROUP*>(geom->m_pExtraGeom)->CalcRealCenSize(childCenter, childSize);
            REH2_BOUNDS_FROM_CENTER(first, last, childCenter, childSize);
        }
        else
        {
            REH2_BOUNDS_FROM_CENTER(first, last, geom->Cen(), geom->Size());
            if (geom->IsDerivedFrom(ZWINOBJ::TypeID))
            {
                ZWINOBJ* child = static_cast<ZWINOBJ*>(geom->m_pExtraGeom);
                v2add(first, child->m_offset);
                v2add(last, child->m_offset);
            }
        }
        vadd(first, geom->Pos());
        vadd(last, geom->Pos());
        vmin(low, first);
        vmax(high, last);
    }
    vadd(center, high, low);
    vsub(size, high, low);
    vscalar(center, 0.5f);
    vscalar(size, 0.5f);
}

void ZWINOBJ::CalcPosScale(ZCAMERA* camera, const float* matrix, const float* position,
    float (&pos)[3], float (&scale)[3], float (&axes)[9])
{
    mcpy(axes, matrix);
    vcpy(pos, position);
    float viewport[4];
    WindowViewportPosition(camera, pos, viewport);
    v2add(pos, m_offset);
    if (m_scale[0] == 0.0f)
        pos[0] = 0.0f;
    else
        pos[0] /= m_scale[0];
    if (m_scale[1] == 0.0f)
        pos[1] = 0.0f;
    else
        pos[1] /= m_scale[1];

    WindowViewportScale(camera, pos, viewport, m_scale, scale);
}

inline void ZWINOBJ::DrawSpriteArrays(ZRender* render, const float* axes, const float* position,
    const float* center, float radius)
{
    for (unsigned int i = 0; i < m_arrayCount; ++i)
        render->DrawSpriteArrayUV(m_handles[i], axes, position,
            center, radius, &m_arrays[i]);
}

void ZWINOBJ::Draw(ZRender* render, ZCAMERA* camera, const float* matrix, const float* position)
{
    if (!m_arrays)
        return;
    if (WindowPositionChanged(m_lastPosition, position))
        m_positionChanged = true;
    if (m_positionChanged)
    {
        vcpy(m_lastPosition, position);
        M33 transform;
        mmtmul(transform, matrix, m_pBaseGeom->Mat());
        if (usingDirect3D)
        {
            V3 adjusted;
            adjusted[0] = position[0] - 0.5f;
            adjusted[1] = position[1] - 0.5f;
            adjusted[2] = position[2];
            CalcPosScale(camera, transform, adjusted, m_drawPosition, m_drawScale, m_matrix);
        }
        else
            CalcPosScale(camera, transform, position, m_drawPosition, m_drawScale, m_matrix);
        vscalar(m_matrix + 6, m_drawScale[0]);
        vscalar(m_matrix + 3, -m_drawScale[1] * g_pSysInterface->m_currentRender->PixelAspectXY());
        vmmul(m_drawPosition, m_matrix);
        mmmul(m_matrix, m_pBaseGeom->Mat());
        m_drawPosition[1] = -m_drawPosition[1];
        m_positionChanged = false;
    }

    float center[3];
    vset(center, 0, 0, 0);
    DrawSpriteArrays(render, m_matrix, m_drawPosition, center, 10000.0f);
}

void ZWINOBJ::DrawRaw(ZRender* render, const float* axes, const float* position, const float* center, float radius)
{
    DrawSpriteArrays(render, axes, position, center, radius);
}

void ZWINOBJ::GetMouseColi(SMouseColi* hit, float* position, float* matrix)
{
    if (m_type == ControlState::AlwaysVisible)
        return;
    float local[3], pos[3], scale[3], axes[9];
    vadd(local, position, m_pBaseGeom->Pos());
    CalcPosScale(hit->camera, matrix, local, pos, scale, axes);
    V3 low, high;
    vadd(low, m_pBaseGeom->Cen(), pos);
    vcpy(high, low);
    vsub(low, m_pBaseGeom->Size());
    vadd(high, m_pBaseGeom->Size());
    if (hit->CloserHit(low, high, pos[2]))
    {
        hit->SetTarget(this);
        vcpy(hit->position, pos);
    }
}

void ZWINGROUP::RecalcMaxMin()
{
    if (!g_pSysInterface->m_engine->IsLoading())
    {
        m_pBaseGeom->SetControl(BaseGeomControl::MoveQueued, 0);
        g_pSysInterface->m_engine->UnlockMinMax();
        m_pBaseGeom->ForceCalcMaxMin();
        g_pSysInterface->m_engine->LockMinMax();
    }
}

void ZWINOBJ::RecalcMaxMin()
{
    if (!g_pSysInterface->m_engine->IsLoading())
    {
        m_pBaseGeom->SetControl(BaseGeomControl::MoveQueued, 0);
        m_pBaseGeom->ForceCalcMaxMin();
    }
}

unsigned int ZWINOBJ::GetTexture(unsigned int index)
{
    if (m_handles)
    {
        SPrimSpritesArray* data = static_cast<SPrimSpritesArray*>(
            g_pSysInterface->m_renderer->m_frame->GetPrimData(m_handles[index]));
        return data->lTextureId;
    }
    return 0;
}

void ZCHAROBJ::ClassInit()
{
    ZWINOBJ::ClassInit();
}

void ZCHAROBJ::ClassInit2()
{
    ZWINOBJ::ClassInit2();
    if (m_textId.Length())
        SetWindowLabel(this, m_textId);
}

bool ZCHAROBJ::Save(ZSaveGame* save)
{
    if (!ZWINOBJ::Save(save))
        return false;
    unsigned int ref = g_pSysInterface->m_engine->GeomPtrToRef(m_font);
    *save << m_lineSpacing;
    *save << ref;
    *save << m_tabWidth;
    *save << m_color;
    if (m_text)
        *save << m_text;
    else
        *save << "";
    return true;
}

bool ZCHAROBJ::Load(ZLoadGame* load)
{
    if (!ZWINOBJ::Load(load))
        return false;
    unsigned int ref;
    char* text;
    *load >> m_lineSpacing;
    *load >> ref;
    *load >> m_tabWidth;
    *load >> m_color;
    *load >> &text;
    m_textId = "%";
    m_textId += text;
    delete[] text;
    text = 0;
    m_font = static_cast<ZFONT*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
    return true;
}

void ZCHAROBJ::SetFont(ZFONT* font)
{
    m_font = font;
}

ZCHAROBJ::ZCHAROBJ(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZWINOBJ(info, name, base)
{
    m_text = 0;
    m_lineSpacing = 0;
    m_font = 0;
    m_tabWidth = 64;
}

ZCHAROBJ::~ZCHAROBJ()
{
    if (m_text)
        g_pSysInterface->FreeString(m_text);
}

void ZCHAROBJ::CopyDataBlock(DBLK* block)
{
    ZWINOBJ::CopyDataBlock(block);
    char* id;
    block->Get(&id);
    m_textId = id;
    REF ref;
    block->Get(&ref, 1);
    ZFONT* font = static_cast<ZFONT*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
    if (font)
        SetFont(font);
    else
        REH2_UPRINTF("ERROR: No font available for ZCHAROBJ %s (FONT REF=%d)",
            (char*)CalcTotalName(true), ref);
    float color[3];
    block->Get(color, 3);
    SetColor(PackWindowColor(color));
    block->NextBlock();
}

bool ZCHAROBJ::SetTextId(const char* group, const char* id)
{
    if (id && *id)
        id = g_pSysInterface->m_engine->m_pLocaleResources->GetResourceText(group, id);
    return SetText(id);
}

bool ZCHAROBJ::IsTexturedChar(int c) const
{
    return c != 10 && c != 13 && c != 32 && c != 9;
}

inline void ZCHAROBJ::Clear()
{
    m_positionChanged = true;
    if (m_text)
    {
        g_pSysInterface->FreeString(m_text);
        m_text = 0;
    }
    RemoveGeometry();
}

void ZCHAROBJ::AlignFaces(int width, int count, SSpriteArrayElementUV* end)
{
    if (!(m_alignment & WindowAlign::HorizontalMask) || (m_alignment & WindowAlign::Left))
        return;
    if (m_alignment & WindowAlign::CenterX)
        width >>= 1;
    for (int i = -count; i; ++i)
        end[i].p[0] -= width;
}

inline void ZCHAROBJ::MakeFace(int*& indices, float*& vertices, int& first, float x0, float x1, float y0, float y1)
{
    *indices++ = first + 9;
    *indices++ = first + 6;
    *indices++ = first + 3;
    *indices++ = first;
    first += 12;

    x0 *= m_scale[0];
    x1 *= m_scale[0];
    y0 *= m_scale[1];
    y1 *= m_scale[1];

    *vertices++ = x0;
    *vertices++ = y0;
    *vertices++ = 0;
    *vertices++ = x1;
    *vertices++ = y0;
    *vertices++ = 0;
    *vertices++ = x1;
    *vertices++ = y1;
    *vertices++ = 0;
    *vertices++ = x0;
    *vertices++ = y1;
    *vertices++ = 0;
}

// Signed UV endpoints use a 128-pixel sheet and a half-texel correction.
static inline float GlyphUV(signed char value)
{
    return value * (1.0f / 128) - 1.0f / 256;
}

bool ZCHAROBJ::CreateGeometry()
{
    if (!m_font)
        return false;
    RemoveGeometry();
    char* text = m_text;
    unsigned int count = 0;
    int c;
    while ((c = GetNextUTC4Char(&text)) != 0)
        if (IsTexturedChar(c))
            ++count;
    m_sprites = g_pSysInterface->m_renderer->m_frame->AllocSpriteArrayUV(count);
    if (!m_sprites)
        return false;

    // The Windows stack frame reserves 40,000 bytes for the texture and index pairs.
    STextureRef textures[5000];
    STextureRef* texture = textures;
    m_drawMode = m_font->GetDrawMode();
    const SCharInfo* space = m_font->GetCharInfo(' ');
    SSpriteArrayElementUV* sprite = m_sprites;
    text = m_text;
    int pos[2] = { 0, 0 };
    int lineCount = 0, previous = 0;
    while (*text)
    {
        c = GetNextUTC4Char(&text);
        switch (c)
        {
        case 10:
            AlignFaces(pos[0], lineCount, sprite);
            lineCount = 0;
            pos[0] = 0;
            pos[1] += space->lineHeight * 1.5f;
            pos[1] += m_lineSpacing;
            previous = 0;
            break;
        case 32:
            pos[0] += space->advance;
            previous = 0;
            break;
        case 13:
            previous = 0;
            break;
        case 9:
            pos[0] += m_tabWidth - pos[0] % m_tabWidth;
            previous = 0;
            break;
        default:
            ++lineCount;
            // GetCharPosition adds the same kerning result.
            if (previous)
                pos[0] -= m_font->GetKerning(previous, c);
            previous = c;
            const SCharInfo* glyph = m_font->GetCharInfo(c);
            texture->texture = glyph->texture;
            texture->index = sprite - m_sprites;
            sprite->fScale[0] = glyph->width;
            sprite->fScale[1] = glyph->height;
            sprite->p[0] = pos[0] + glyph->x + sprite->fScale[0] * 0.5f;
            sprite->p[1] = -(pos[1] + glyph->y + sprite->fScale[1] * 0.5f);
            sprite->p[2] = 0;
            sprite->u[0] = GlyphUV(glyph->u0);
            sprite->v[0] = GlyphUV(glyph->v1);
            sprite->u[1] = GlyphUV(glyph->u1);
            sprite->v[1] = GlyphUV(glyph->v0);
            g_pSysInterface->m_renderer->m_frame->ColorUTOIU(&sprite->lColor, &m_color);
            ++sprite;
            ++texture;
            pos[0] += glyph->advance;
            break;
        }
    }
    AlignFaces(pos[0], lineCount, sprite);
    m_spriteCount = count;
    BuildWindowFaces(this, textures);
    return true;
}

int ZCHAROBJ::GetCharPosition(int index)
{
    char* text = m_text;
    int previous = 0, width = 0;
    for (int i = 0; i < index; ++i)
    {
        int c = GetNextUTC4Char(&text);
        if (!c)
            break;
        width += m_font->GetCharInfo(c)->advance;
        if (previous)
            width += m_font->GetKerning(previous, c);
        previous = c;
    }
    return width;
}

bool ZCHAROBJ::SetText(const char* text)
{
    if (m_text)
    {
        if (!stricmp(m_text, text))
            return true;
        g_pSysInterface->FreeString(m_text);
        m_text = 0;
    }
    if (!text || !*text)
    {
        RemoveGeometry();
        m_textId = "";
        return true;
    }
    m_text = g_pSysInterface->AllocString(strlen(text) + 1);
    strcpy(m_text, text);
    m_textId = "";
    return CreateGeometry();
}

void ZWINOBJ::PrintStatus(int indent, int) const
{
    InsertSpace(indent);
}

void ZWINGROUP::PrintStatus(int indent, int) const
{
    ZBaseGeom* last = m_last;
    while (ForNotGroupsCheck(last))
        last = last->GetPrev();
    if (m_groupControl & ZGROUP::LoadWorld)
        InsertSpace(indent);
    if (m_groupControl & ZGROUP::MasterGroup)
        InsertSpace(indent);
    // The PS2 branches retain the same indentation call after diagnostics are removed.
    if (m_groupControl & ZGROUP::PositionReset)
        InsertSpace(indent);
    else
        InsertSpace(indent);
    InsertSpace(indent);
    InsertSpace(indent);
    indent += 4;
    for (ZBaseGeom* geom = m_first; geom; geom = geom->Next)
        if (geom->m_pExtraGeom)
            geom->m_pExtraGeom->PrintStatus(indent, 0);
    indent -= 4;
    InsertSpace(indent);
}
