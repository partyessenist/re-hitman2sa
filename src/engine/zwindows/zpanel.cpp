#include "engine/zwindows/zpanel.h"
#include "engine/zwindows/zwinpic.h"
#include "engine/zwindows/winsys_inline.h"
#include "engine/zstdlib/reftab_run.h"
#include "engine/zwindows/windowfaces_inline.h"
#include "engine/enginedata/enginedatabase.h"
#include "engine/enginedata/savegame.h"
#include "engine/enginedata/loadgame.h"
#include "engine/drawing/renderbase.h"
#include "engine/drawing/renderbasedll.h"
#include "engine/drawing/zprimcontrolbase.h"
#include "engine/drawing/spritearray.h"
#include "engine/zstdlib/ccom.h"
#include "engine/zstdlib/dblk.h"
#include "engine/zstdlib/dbtags.h"
#include "engine/zstdlib/zmath.h"
#include <string.h>

__declspec(dllexport) ZGEOMCLASSINFO ZFRAME_ClassInfo("ZFRAME", sizeof(ZFRAME), "ZWINOBJ", ZFRAME::TypeID, 0, 0,
    ZGEOMAllocator<ZFRAME>::AllocOne);
__declspec(dllexport) ZGEOMCLASSINFO ZPANEL_ClassInfo("ZPANEL", sizeof(ZPANEL), "ZWINGROUP", ZPANEL::TypeID, 0, 0,
    ZGEOMAllocator<ZPANEL>::AllocOne);

ZPANEL::ZPANEL(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZWINGROUP(info, name, base)
{
}

void ZPANEL::CopyDataBlock(DBLK* block)
{
    ZWINGROUP::CopyDataBlock(block);
    block->NextBlock();
}

void ZPANEL::CopyData(const ZGEOM* source)
{
    ZWINGROUP::CopyData(source);
}

int ZPANEL::ClassCommand(unsigned short command, void* data)
{
    Parent()->SendCommand(command, data, 0);
    return 0;
}

ZFRAME::ZFRAME(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZWINOBJ(info, name, base)
{
    m_tileSize = 8;
}

void ZFRAME::CopyDataBlock(DBLK* block)
{
    ZWINOBJ::CopyDataBlock(block);
    REFTAB32 parts;
    block->Get(&parts);
    RefRun run;
    int count = 0;
    REH2_FOR_EACH_REF(&parts, run, ref)
        m_parts[count++] = ref;
    // Repeat the last part. A single picture can supply the entire frame.
    for (; count < PartCount; ++count)
        m_parts[count] = m_parts[count - 1];
    if (block->GetType() == DataTag::Long)
    {
        block->Get(&m_width, 1);
        block->Get(&m_height, 1);
    }
    else
        m_height = m_width = 100;
    block->NextBlock();
}

void ZFRAME::CopyData(const ZGEOM* source)
{
    ZWINOBJ::CopyData(source);
    if (source->IsDerivedFrom(ZFRAME::TypeID))
    {
        const ZFRAME* frame = static_cast<const ZFRAME*>(source);
        memcpy(m_parts, frame->m_parts, sizeof(m_parts));
        m_width = frame->m_width;
        m_height = frame->m_height;
    }
}

void ZFRAME::ClassInit()
{
    ZWINOBJ::ClassInit();
    SetDrawing();
    CreateGeometry();
    m_pBaseGeom->SetControl(BaseGeomControl::EventsInitialized, 0);
}

void ZFRAME::Draw(ZRender* render, ZCAMERA* camera, const float* matrix, const float* position)
{
    ZWINOBJ::Draw(render, camera, matrix, position);
}

bool ZFRAME::Save(ZSaveGame* save)
{
    if (!ZWINOBJ::Save(save))
        return false;
    *save << m_width;
    *save << m_height;
    save->Add(m_parts, sizeof(m_parts));
    return true;
}

bool ZFRAME::Load(ZLoadGame* load)
{
    if (!ZWINOBJ::Load(load))
        return false;
    *load >> m_width;
    *load >> m_height;
    load->Get(m_parts, sizeof(m_parts));
    SetDrawing();
    CreateGeometry();
    return true;
}

void ZFRAME::Load3()
{
    CreateGeometry();
}

// Inferred axis helpers. Keep the two position passes before stretching either axis.
static inline void PositionFrameTile(ZFRAME* frame, int i, int axis,
    const V2 direction, const V2 half, float offset, float tile)
{
    if (direction[axis] < 0)
        frame->m_sprites[i].p[axis] = half[axis] * direction[axis] - offset - tile * 0.5f;
    else if (direction[axis] > 0)
        frame->m_sprites[i].p[axis] = half[axis] * direction[axis] + tile * 0.5f - offset;
    else
        frame->m_sprites[i].p[axis] = 0;
}

static inline void ScaleFrameTile(ZFRAME* frame, int i, int axis,
    const V2 scale, const V2 half, float offset, float tile)
{
    if (scale[axis] != 0)
    {
        frame->m_sprites[i].fScale[axis] = half[axis] * scale[axis];
        frame->m_sprites[i].p[axis] -= offset;
    }
    else
        frame->m_sprites[i].fScale[axis] = tile;
}

void ZFRAME::CreateGeometry()
{
    RemoveGeometry();
    m_spriteCount = PartCount;
    m_sprites = g_pSysInterface->m_renderer->m_frame->AllocSpriteArrayUV(PartCount);
    SetDrawing();
    STextureRef textures[PartCount];
    int i = 0;
    while (i < PartCount)
    {
        REF ref = m_parts[i];
        ZGEOM* part = g_pSysInterface->m_engine->GeomRefToPtr(ref);
        if (part->IsDerivedFrom(ZWINPIC::TypeID))
            textures[i].texture = static_cast<ZWINOBJ*>(part)->GetTexture(0);
        else
        {
            unsigned int prim = part->m_pBaseGeom->Prim();
            textures[i].texture = g_pSysInterface->m_renderer->m_frame->GetPrimTextureId(prim, "*");
        }
        textures[i].index = i;
        ++i;
        // Both targets use the extent of the last part for all nine tiles.
        m_tileSize = (unsigned int)(part->m_pBaseGeom->Size()[0] * 2);
    }

    ZWINDOWS* system = 0;
    if (Parent() && Parent()->IsDerivedFrom(ZWINGROUP::TypeID))
        system = static_cast<ZWINGROUP*>(Parent())->GetSystem();
    if (!system)
        system = SceneWindowSystem();
    float factor = system->m_widthScale;
    int width = (int)(factor * m_width);
    V2 half = { (float)width, (float)m_height };
    v2scalar(half, 0.5f);
    float tileX = (float)m_tileSize, tileY = (float)m_tileSize;
    float offsetX = (width & 1) * 0.5f, offsetY = (m_height & 1) * 0.5f;
    // The four corners precede the four edges and center. A zero scale keeps the tile size.
    V2 scale[PartCount] = {
        {0, 0}, {0, 0}, {0, 0}, {0, 0}, {2, 0}, {0, 2}, {2, 0}, {0, 2}, {2, 2}
    };
    V2 direction[PartCount] = {
        {-1, -1}, {-1, 1}, {1, 1}, {1, -1}, {0, -1}, {-1, 0}, {0, 1}, {1, 0}, {0, 0}
    };
    for (i = 0; i < PartCount; ++i)
    {
        PositionFrameTile(this, i, 0, direction[i], half, offsetX, tileX);
        PositionFrameTile(this, i, 1, direction[i], half, offsetY, tileY);
        ScaleFrameTile(this, i, 0, scale[i], half, offsetX, tileX);
        ScaleFrameTile(this, i, 1, scale[i], half, offsetY, tileY);
        m_sprites[i].p[2] = 0;
        m_sprites[i].u[0] = -0.5f / m_tileSize;
        m_sprites[i].v[1] = -0.5f / m_tileSize;
        m_sprites[i].u[1] = (m_sprites[i].fScale[0] - 0.5f) / m_tileSize;
        m_sprites[i].v[0] = (m_sprites[i].fScale[1] - 0.5f) / m_tileSize;
        g_pSysInterface->m_renderer->m_frame->ColorUTOIU(&m_sprites[i].lColor, &m_color);
    }
    BuildWindowFaces(this, textures);
}

void ZFRAME::SetSize(int width, int height)
{
    if (m_width != width || m_height != height)
    {
        m_width = width;
        m_height = height;
        CreateGeometry();
    }
}
