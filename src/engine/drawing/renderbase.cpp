#ifdef REH2_RENDER_D3D
#include "engine/system/module_delete.h"
#else
#include "engine/system/module_operators.h"
#endif
#include "engine/geomsbase/cameracommand.h"
#include "engine/zstdlib/zstring.h"
#include "engine/zstdlib/trigonometry.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zmath_inline.h"
#include "engine/zstdlib/consolecommand.h"
#include "engine/drawing/renderbasedll.h"
#include "renderbase_inline.h"
#include "prims.h"
#include "baseprim.h"
#include "texturepack.h"
#include "engine/texbase.h"
#include "spritearray.h"
#include "engine/drawing/packedcolor.h"
#include "zcollisionbase.h"
#include "engine/system/sysinterface.h"
#include "engine/zstdlib/console.h"
#include "engine/zstdlib/reftab_run.h"
#include <math.h>
#include <string.h>
#include <new>
#include <stdlib.h>
#include <stdio.h>
#include "engine/geomsextend/zlnkobj.h"
#include "engine/geomsextend/zplayer.h"
#include "engine/geomsbase/zcamera.h"
#include "engine/geomsbase/zenvironment.h"
#include "engine/geomsbase/zroom.h"
#include "zbonemodifybase.h"
#include "engine/drawing/zbone_inline.h"
#include "engine/system/module_debug.h"
#include "engine/system/uprintf.h"

#pragma pack(push, 1)
class ZRenderD3DFontSizeCommand : public CConsoleCommand
{
public:
    ZRenderD3DFontSizeCommand(char* name, char* help, ZRender* owner)
        : CConsoleCommand(name, help), m_owner(owner) {}

    virtual void Execute(char* value)
    {
        float sizes[2];
        if (value)
        {
            sizes[0] = 0;
            sizes[1] = 0;
            sscanf(value, "%f,%f", &sizes[0], &sizes[1]);
            if (sizes[1] == 0)
                sizes[1] = sizes[0];
            m_owner->SetFontSize(sizes);
        }
        else
        {
            m_owner->GetFontSize(sizes);
            REH2_UPRINTF("Fontsize = %f,%f", sizes[0], sizes[1]);
        }
    }

private:
    ZRender* m_owner;
};
#pragma pack(pop)

#include "_wintel/ztexturewintel.h"
#include "engine/enginedata/savegame.h"
#include "engine/enginedata/loadgame.h"
#include "engine/enginedata/savetables.h"
#include "engine/enginedata/enginedatabase.h"
#include "engine/enginedata/ListUser.h"
#include "engine/zstdlib/ztreftab.h"
#include "prims_inline.h"
#include "RagdollContainer.h"
#include "minifont.inl"

// This pack type selects a separate queue regardless of SPrimHeader::lType.
// Windows flushes it with the far clip distance multiplied by 1000.
enum { WithTypeStripPack = 8, WithTypeStripGroup = 5 };

static inline void ResetFrameCounters(ZRender* render)
{
    render->m_triangles = 0;
    render->m_boneTriangles = 0;
    render->m_stripCount = 0;
    render->m_submissionCount = 0;
    render->m_primitiveCount = 0;
    render->m_textureBinds = 0;
    render->m_boneSubmissions = 0;
    render->m_boneCount = 0;
}

ZRender::ZRender(void*, void*)
    : m_shadowMode(false)
{
    m_cameraList = new LINKSORTREFTAB(8, 0);
    m_textLine = 10;
    m_previousTextLine = 10;
    m_initialized = false;
    m_cursorX = 0;
    m_cursorY = 0;
    m_mouseScreenX = 0;
    m_mouseScreenY = 0;
    m_textBuffer = 0;
    m_refreshRate = 60;
    m_toggleConsole = false;
    m_stateIndex = 0;
    ResetFrameCounters(this);
    m_cutSequenceCount = 0;
    m_showCursor = 0;
    m_overlayView = false;
    m_cameraChanged = false;
    m_next = 0;
    m_fontScaleX = 1.0f;
    m_fontScaleY = 1.0f;
    m_maxFrameInterval = 1;
    m_previous = g_pSysInterface->m_currentRender;
    if (g_pSysInterface->m_currentRender != 0)
        g_pSysInterface->m_currentRender->m_next = this;
    g_pSysInterface->m_currentRender = this;
    m_value = 0;
    m_debugCommand = new CConsoleCommandVar("ip_debug", "When set, debug keys and on screen text are available", &g_pSysInterface->m_debug);
    g_pSysInterface->RegisterCommand(m_debugCommand);
    m_timersCommand = new CConsoleCommandVar("ip_timers", "When set, performance timers are displayed in screen", &g_pSysInterface->m_timers);
    g_pSysInterface->RegisterCommand(m_timersCommand);
    m_timeMultiplierCommand = new CConsoleCommandVar("ip_timemultiplier", "Controls speed of the game. 1.0 is normal time", &g_pSysInterface->m_timeMultiplier);
    g_pSysInterface->RegisterCommand(m_timeMultiplierCommand);
    m_showCursorCommand = new CConsoleCommandVar("r_show_cursor", "When set, the system cursor is displayed", &m_showCursor);
    g_pSysInterface->RegisterCommand(m_showCursorCommand);
    m_displayMemoryCommand = new CConsoleCommandBool("ip_displaymemory", "Shows a graph of the memory used", &g_pSysInterface->m_displayMemory);
    g_pSysInterface->RegisterCommand(m_displayMemoryCommand);
    m_showFrameRateCommand = new CConsoleCommandBool("r_show_frame_rate", "shows current frame rate on screen", &g_pSysInterface->m_renderer->m_showFrameRate);
    g_pSysInterface->RegisterCommand(m_showFrameRateCommand);
    m_fontSizeCommand = new ZRenderD3DFontSizeCommand("r_font_size", "Controls the font size of on screen text. 1.0 is normal size", this);
    g_pSysInterface->RegisterCommand(m_fontSizeCommand);
    m_drawLists = 0;
    m_activeDrawLists = 0;
    m_stripBuckets = 0;
    m_spriteBuckets = 0;
    m_sharedBuckets = 0;
    m_cameraActive = false;
    m_lightMultiplier = 1.0f;
    m_forceLightUpdate = false;
    m_cutSequenceLights = false;
    memset(&m_debugGeoms, 0, sizeof(m_debugGeoms));
    m_lodTable = new unsigned char[256];
    ZRender::SetLOD(g_pSysInterface->m_lod);
    m_groupCallbacks[WithTypeStripGroup] = &ZRender::FlushPrimsWithTypeStrip;
    m_groupCallbacks[SPrimHeader::Strip] = &ZRender::FlushPrimsStrip;
    m_groupCallbacks[SPrimHeader::Sprite] = &ZRender::FlushPrimsSprite;
    m_groupCallbacks[SPrimHeader::LineStrip] = &ZRender::FlushPrimsLineStrip;
    m_groupCallbacks[SPrimHeader::Spline] = &ZRender::FlushPrimsSplines;
    m_groupCallbacks[SPrimHeader::Bones] = &ZRender::FlushPrimsBones;
}

bool ZRender::IsWideScreen()
{
    return false;
}

void ZRender::AllocateDrawBuffers()
{
    FreeDrawBuffers();
    m_stripBuckets = new SDrawOrderEntry*[SDrawOrderList::BucketCount];
    m_spriteBuckets = new SDrawOrderEntry*[SDrawOrderList::BucketCount];
    m_sharedBuckets = new SDrawOrderEntry*[SDrawOrderList::BucketCount];
    memset(m_stripBuckets, 0, SDrawOrderList::BucketCount * sizeof(SDrawOrderEntry*));
    memset(m_spriteBuckets, 0, SDrawOrderList::BucketCount * sizeof(SDrawOrderEntry*));
    memset(m_sharedBuckets, 0, SDrawOrderList::BucketCount * sizeof(SDrawOrderEntry*));
    m_drawLists = new SDrawTypeList;
    m_drawLists->lMaxNumDataBlocks = 1;
    m_drawLists->pDataBuffer[0] = new SDrawOrderEntryData[SDrawTypeList::EntriesPerBlock];
    m_activeDrawLists = m_drawLists;
    for (int i = 0; i < SDrawTypeList::GroupCount; ++i)
    {
        if (i == SPrimHeader::Strip)
            m_activeDrawLists->PrimType[i].pDrawOrderEntry = m_stripBuckets;
        else if (i == SPrimHeader::Sprite)
            m_activeDrawLists->PrimType[i].pDrawOrderEntry = m_spriteBuckets;
        else
            m_activeDrawLists->PrimType[i].pDrawOrderEntry = m_sharedBuckets;
        m_activeDrawLists->PrimType[i].lLowDrawOrders = 0;
        m_activeDrawLists->PrimType[i].lNumDrawOrders = 0;
        m_activeDrawLists->PrimType[i].lNumData = 0;
    }
    m_activeDrawLists = 0;
    REH2_UPRINTF("Allocated %dKb for draw order lists and %dKb for data blocks",
        sizeof(SDrawTypeList) / 1024, SDrawTypeList::EntriesPerBlock * sizeof(SDrawOrderEntryData) / 1024);
}

void ZRender::FreeDrawBuffers()
{
    if (m_stripBuckets)
    {
        delete[] m_stripBuckets;
        m_stripBuckets = 0;
    }
    if (m_spriteBuckets)
    {
        delete[] m_spriteBuckets;
        m_spriteBuckets = 0;
    }
    if (m_sharedBuckets)
    {
        delete[] m_sharedBuckets;
        m_sharedBuckets = 0;
    }
    if (m_drawLists)
    {
        for (unsigned int i = 0; i < m_drawLists->lMaxNumDataBlocks; ++i)
            delete[] m_drawLists->pDataBuffer[i];
        delete m_drawLists;
        m_drawLists = 0;
    }
    m_activeDrawLists = 0;
}

ZRender::~ZRender()
{
    delete[] m_lodTable;
    if (m_next)
        m_next->m_previous = m_previous;
    else
        g_pSysInterface->m_currentRender = m_previous;
    if (m_previous)
        m_previous->m_next = m_next;
    FreeDrawBuffers();
    delete m_cameraList;
    if (m_textBuffer)
        delete[] m_textBuffer;
    if (g_pSysInterface)
        g_pSysInterface->UnregisterCommand(m_debugCommand);
    delete m_debugCommand;
    if (g_pSysInterface)
        g_pSysInterface->UnregisterCommand(m_timersCommand);
    delete m_timersCommand;
    if (g_pSysInterface)
        g_pSysInterface->UnregisterCommand(m_timeMultiplierCommand);
    delete m_timeMultiplierCommand;
    if (g_pSysInterface)
        g_pSysInterface->UnregisterCommand(m_showCursorCommand);
    delete m_showCursorCommand;
    if (g_pSysInterface)
        g_pSysInterface->UnregisterCommand(m_fontSizeCommand);
    delete m_fontSizeCommand;
    if (g_pSysInterface)
        g_pSysInterface->UnregisterCommand(m_displayMemoryCommand);
    delete m_displayMemoryCommand;
    if (g_pSysInterface)
        g_pSysInterface->UnregisterCommand(m_showFrameRateCommand);
    delete m_showFrameRateCommand;
}

void ZRender::SetLOD(unsigned int selection)
{
    float curves[3][8] = {
        {0.01f, 0.05f, 0.1f, 0.2f, 0.3f, 0.5f, 0.9f, 1.0f},
        {0.01f, 0.1f, 0.3f, 0.5f, 0.7f, 0.9f, 0.99f, 1.0f},
        {0.01f, 0.75f, 0.8f, 0.85f, 0.9f, 0.95f, 0.99f, 1.0f}
    };
    float* curve = curves[selection];
    for (unsigned int i = 0; i < 256; ++i)
    {
        float sample = static_cast<float>(i) * (1.0f / 256.0f);
        for (unsigned int j = 0; j < 8; ++j)
        {
            if (sample <= curve[j])
            {
                m_lodTable[i] = static_cast<unsigned char>(j);
                break;
            }
        }
    }
}

void ZRender::SetEditCursor(int visible)
{
    if (visible)
        m_showCursor = 1.0f;
    else
        m_showCursor = 0.0f;
}

int ZRender::GetEditCursor()
{
    if (m_showCursor != 0)
        return 1;
    return 0;
}

void ZRender::DrawTimeBar()
{
}

void ZRender::DrawMemory()
{
    const unsigned int* pointer = g_pSysMem->GetReadOutBlock();
    DrawMemory(pointer, 0x2000);
}

static inline unsigned int CameraReference(ZCAMERA* camera)
{
    return g_pSysInterface->m_engine->GeomPtrToRef(camera);
}

void ZRender::InitCamera(ZCAMERA* camera)
{
    camera->Init(this);
}

unsigned int ZRender::GetCamera(int index) const
{
    if (m_cameraList)
    {
        RefRun state;
        REH2_FOR_EACH_REF(m_cameraList, state, value)
        {
            if (!g_pSysInterface->m_engine->GeomRefToPtr(value))
                m_cameraList->RunDelRef(&state);
        }
    }
    return m_cameraList->GetRefNr(index);
}

void ZRender::AddCamera(ZCAMERA* camera, float priority)
{
    // The Windows build accepts mousecamera as well as other named cameras.
    if (!m_cameraList->Exists(CameraReference(camera)))
    {
        m_cameraList->AddSort(CameraReference(camera), priority, 0);
        InitCamera(camera);
    }
}

void ZRender::RemoveCamera(ZCAMERA* camera)
{
    if (m_cameraList->Exists(CameraReference(camera)))
        m_cameraList->Remove(CameraReference(camera));
}

void ZRender::RemoveCameras()
{
    m_cameraList->Clear();
}

bool ZRender::ChkCamera(ZCAMERA* camera) const
{
    return static_cast<bool>(m_cameraList->Exists(CameraReference(camera)));
}

void ZRender::RemoveCameraList()
{
}

LINKSORTREFTAB* ZRender::GetCameraList() const
{
    return m_cameraList;
}

void ZRender::SetCameraList(LINKSORTREFTAB* table)
{
    if (m_cameraList)
        delete m_cameraList;
    m_cameraList = table;
}

void ZRender::SetCameraPrio(ZCAMERA* camera, float priority)
{
    if (m_cameraList->Exists(CameraReference(camera)))
    {
        REF* entry = m_cameraList->Find(CameraReference(camera));
        if (entry)
            m_cameraList->SetSortNr(entry, priority);
    }
}

void ZRender::GetMouse(float* position) const
{
    position[0] = m_cursorX;
    position[1] = m_cursorY;
}

void ZRender::GetMouse3D(float* position) const
{
    position[0] = m_cursorX;
    position[1] = m_cursorY;
    position[2] = 0;
}

int ZRender::GetSizeX() const
{
    return m_renderDimensions[0];
}

int ZRender::GetSizeY() const
{
    return m_renderDimensions[1];
}

void ZRender::SetSize(int width, int height)
{
    m_renderDimensions[0] = width;
    m_renderDimensions[1] = height;
}

void ZRender::NotifyEditor(float*, float*, float*)
{
}

bool ZRender::ConsoleDrawEnabled() const
{
    CConsole* state = g_pSysInterface->GetConsole();
    if (state != 0 && state->IsActive())
    {
        return true;
    }
    return false;
}

bool ZRender::TextDisplayEnabled() const
{
    ConsoleDrawEnabled();
    return false;
}

// SLUS renderbase.cpp. No separate Windows entry is known.
inline bool ZRender::TimeCountersEnabled() const
{
    return TextDisplayEnabled() && g_pSysInterface->m_timers != 0.0f;
}

bool ZRender::MemoryDisplayEnabled() const
{
    if (ConsoleDrawEnabled())
    {
        return false;
    }
    if (TextDisplayEnabled())
    {
        if (g_pSysInterface->m_displayMemory)
        {
            return true;
        }
    }
    return false;
}

void ZRender::UpdateCamera(ZCAMERA* camera)
{
    camera->Update(this, 0);
}

void ZRender::GetClippedPrimTriangles(REFTAB*, unsigned int, float*,
    unsigned int, const float*, const float*, ZCAMERA*, ZBoneModifyBase*)
{
}

void ZRender::UpdateCameras()
{
    if (m_cameraList)
    {
        RefRun state;
        REH2_FOR_EACH_REF(m_cameraList, state, value)
        {
            ZCAMERA* camera = static_cast<ZCAMERA*>(g_pSysInterface->m_engine->GeomRefToPtr(value));
            if (camera && camera->IsActive())
                UpdateCamera(camera);
        }
    }
}

unsigned int ZRender::SetMaxFrameInterval(unsigned int value)
{
    unsigned int previous = m_maxFrameInterval;
    m_maxFrameInterval = value;
    return previous;
}

void ZRender::Update()
{
    if (!g_pSysInterface->m_renderEnabled || !m_initialized)
        return;

    ResetFrameCounters(this);
    if (BeginScene())
    {
        UpdateCameras();
        if (ConsoleDrawEnabled())
            ConsoleDraw();
        if (g_pSysInterface->m_displayTimeBar)
            DrawTimeBar();
        if (MemoryDisplayEnabled())
            DrawMemory();
        if (TextDisplayEnabled())
        {
            for (int line = m_textLine; line < m_previousTextLine; ++line)
                UPlotFNxt(" ");
            DrawTextLayer(m_textBuffer, GetTextSizeX(), GetTextSizeY());
            memset(m_textBuffer, 0, GetTextSizeX() * GetTextSizeY());
        }
        if (!ConsoleDrawEnabled() && GetEditCursor())
            DrawCursor(0);
        m_previousTextLine = m_textLine;
        m_textLine = 10;
        UpdateShortCuts();
        CConsole* console = g_pSysInterface->GetConsole();
        if (console)
        {
            if (m_toggleConsole)
            {
                m_toggleConsole = false;
                console->Toggle();
                memset(&g_pSysInterface->m_keys[0], 0,
                    sizeof(g_pSysInterface->m_keys[0]));
            }
            console->Update();
        }
        EndScene();
    }
    PresentFrame();
    m_cache->FrameUpdate();
    m_cameraChanged = false;
    ++g_pSysInterface->m_renderPasses;
}

bool ZRender::BeginScene()
{
    m_cache->BeginScene();
    return true;
}

bool ZRender::EndScene()
{
    m_cache->EndScene();
    return true;
}

bool ZRender::GetBaseGeomEnvironment(float* direction, float* front, float* back,
    ZBaseGeom* geometry, const SDrawOrderEntryData* submission)
{
    ZBaseGeom* nodes[8];
    unsigned char weights[8];
    SPrimLightDirectional* lights[8];

    if (geometry->Control() & BaseGeomControl::HasDynamicParent)
        geometry = geometry->GetDynamicParent();
    if (!(geometry->Control() & BaseGeomControl::Dynamic))
    {
        if (submission && submission->lEnvironmentLightDrawId)
        {
            ZDrawEntry* draw = m_cache->GetDrawEntry(static_cast<unsigned short>(submission->lEnvironmentLightDrawId));
            if (!draw || !draw->m_pBaseGeom)
                return false;
            ZBaseGeom* node = draw->m_pBaseGeom;
            if (!(node->Control() & BaseGeomControl::Invisible))
            {
                unsigned int handle = node->Prim();
                SPrimLightDirectional* light = static_cast<SPrimLightDirectional*>(
                    g_pSysInterface->m_renderer->m_frame->GetPrimData(handle));
                if (light->lLightType == SPrimLight::Directional)
                {
                    float scale = light->fMultiplier * m_lightMultiplier * (1.0f / 255.0f);
                    LightRGB(front, light->lDiffuseColor, scale);
                    LightRGB(back, light->lDiffuseColorBack, scale);
                    vset(direction, 0.0f, 0.0f, -1.0f);
                    node->GetRootVect(direction);
                    return true;
                }
            }
        }
    }
    else
    {
        SPrimHeader* prim = reinterpret_cast<SPrimHeader*>(
            g_pSysInterface->m_renderer->m_primBuffer + submission->lMainPrim);
        unsigned int count = geometry->GetEnvironmentLights(nodes, weights, 8, prim->lType == SPrimHeader::Bones);
        unsigned int total = 0;
        unsigned int used = 0;
        for (unsigned int i = 0; i != count; ++i)
        {
            if (nodes[i]->Control() & BaseGeomControl::Invisible)
                continue;
            unsigned int handle = nodes[i]->Prim();
            SPrimLightDirectional* light = static_cast<SPrimLightDirectional*>(
                g_pSysInterface->m_renderer->m_frame->GetPrimData(handle));
            if (light->lLightType == SPrimLight::Directional)
            {
                nodes[used] = nodes[i];
                lights[used] = light;
                weights[used] = weights[i];
                total += weights[used];
                ++used;
            }
        }
        if (used && total)
        {
            vset(direction, 0.0f, 0.0f, 0.0f);
            vset(front, 0.0f, 0.0f, 0.0f);
            vset(back, 0.0f, 0.0f, 0.0f);
            for (i = 0; i != used; ++i)
            {
                SPrimLightDirectional* light = lights[i];
                float axis[3], color[3], colorBack[3];
                vset(axis, 0.0f, 0.0f, -1.0f);
                nodes[i]->GetRootVect(axis);
                UnpackRGB(color, light->lDiffuseColor);
                UnpackRGB(colorBack, light->lDiffuseColorBack);
                float scale = light->fMultiplier * m_lightMultiplier;
                vscalar(color, scale);
                vscalar(colorBack, scale);
                float weight = weights[i];
                vscalar(axis, weight);
                vscalar(color, weight);
                vscalar(colorBack, weight);
                vadd(direction, axis);
                vadd(front, color);
                vadd(back, colorBack);
            }
            float inverse = 1.0f / total;
            vscalar(direction, inverse);
            vscalar(front, inverse);
            vscalar(back, inverse);
            if (direction[0] == 0.0f && direction[1] == 0.0f && direction[2] == 0.0f)
                vset(direction, 0.0f, -1.0f, 0.0f);
            vnorm(direction);
            return true;
        }
    }
    direction[1] = direction[2] = 0.0f;
    direction[0] = 1.0f;
    front[0] = front[1] = front[2] = 0.0f;
    vset(back, 0.0f, 0.0f, 0.0f);
    return false;
}

ZBaseGeom* ZRender::GetBaseGeomEnvironment(ZBaseGeom* geometry,
    const SDrawOrderEntryData* submission)
{
    if (submission && submission->lEnvironmentLightDrawId)
    {
        ZDrawEntry* entry = m_cache->GetDrawEntry(static_cast<unsigned short>(submission->lEnvironmentLightDrawId));
        if (entry && entry->m_pBaseGeom && !(entry->m_pBaseGeom->Control() & BaseGeomControl::Invisible))
            return entry->m_pBaseGeom;
    }
    else if (geometry->Control() & BaseGeomControl::DynamicMask)
    {
        ZBaseGeom* node = (geometry->Control() & BaseGeomControl::HasDynamicParent) ? geometry->GetDynamicParent() : geometry;
        SBaseGeomRoomList* rooms = node->GetRoomList();
        if (rooms && rooms->Count())
        {
            ZBaseGeom* light = rooms->GetRoomNr(0)->GetEnvironment();
            if (light && light->DrawId() && !(light->Control() & BaseGeomControl::Invisible))
                return light;
        }
    }
    return 0;
}

void ZRender::AddLightPrim(ZBaseGeom* descriptor, const float* transform, const float* position)
{
    m_cache->LightNotify(descriptor, transform, position);
}

ZBaseGeom* ZRender::AddEnvironmentLightPrim(ZBaseGeom* descriptor,
    const float* transform, const float* position)
{
    if (!descriptor)
    {
        m_environmentLightDrawId = 0;
    }
    else
    {
        m_cache->LightNotify(descriptor, transform, position);
        m_environmentLightDrawId = descriptor->DrawId();
    }

    if (!m_environmentLightDrawId)
        return 0;
    return m_cache->GetDrawEntry(static_cast<unsigned short>(m_environmentLightDrawId))->m_pBaseGeom;
}

ZDrawEntry* ZRender::GetDrawEntry(const ZBaseGeom* descriptor) const
{
    return m_cache->GetDrawEntry(descriptor);
}

static inline int DepthIndex(float depth)
{
    int index = static_cast<int>(depth);
    if (index < 0)
        return 0;
    if (index > 255)
        return 255;
    return index;
}

inline SDrawOrderEntryData* ZRender::SubmitBaseGeom(ZBaseGeom* descriptor,
    const float* axes, const float* position)
{
    if (descriptor->Control() & BaseGeomControl::Invisible)
    {
        if (!m_shadowMode)
            m_cache->Notify(descriptor, 1, 0);
        return 0;
    }
    return AddDrawOrderPrim(descriptor->m_lPrim,
        axes, position, descriptor->Cen(), descriptor->m_fRadius);
}

void ZRender::DrawBaseGeom(ZBaseGeom* descriptor,
    const float* axes, const float* position)
{
    SDrawOrderEntryData* submission = SubmitBaseGeom(descriptor, axes, position);
    if (submission)
    {
        if (!m_shadowMode)
        {
            int index = DepthIndex(m_depthScale * position[2] * 256.0f);
            m_cache->Notify(descriptor, m_lodTable[index], submission);
        }
        submission->SetDrawIds(descriptor);
    }
}

void ZRender::DrawBaseGeomBones(ZBaseGeom* descriptor,
    const float* axes, const float* position, ZBoneModifyBase* factory)
{
    SDrawOrderEntryData* submission = SubmitBaseGeom(descriptor, axes, position);
    if (submission)
    {
        if (!m_shadowMode)
        {
            if (m_cutSequenceCount)
                m_cache->Notify(descriptor, 0, submission);
            else if (factory->GetForcedLODLevel() >= 0)
                m_cache->Notify(descriptor, factory->GetForcedLODLevel(), submission);
            else
            {
                int index = DepthIndex(m_depthScale * position[2] * 512.0f);
                m_cache->Notify(descriptor, m_lodTable[index], submission);
            }
        }
        submission->pBoneModify = factory;
        submission->SetDrawIds(descriptor);
    }
}

inline SPrimHeaderStrip* ZRender::PrimitiveBounds(unsigned int handle)
{
    unsigned char* buffer = g_pSysInterface->m_renderer->m_primBuffer;
    SPrimStrips* record = reinterpret_cast<SPrimStrips*>(buffer + handle);
    record->CheckBoundsHeader();
    buffer = g_pSysInterface->m_renderer->m_primBuffer;
    return record->Bounds(buffer);
}

static inline float CalcBoundingSphere(float* center, const SPrimHeaderStrip* bounds)
{
    vadd(center, bounds->vMax, bounds->vMin);
    vscalar(center, 0.5f);
    return vdist(bounds->vMin, bounds->vMax) * 0.5f;
}

void ZRender::DrawPrim(unsigned int handle, const float* axes, const float* position)
{
    float center[3];
    SPrimHeaderStrip* bounds = PrimitiveBounds(handle);
    float radius = CalcBoundingSphere(center, bounds);
    AddDrawOrderPrim(handle, axes, position, center, radius);
}

void ZRender::DrawPrim(unsigned int handle, const float* axes,
    const float* position, const float* center, float radius)
{
    AddDrawOrderPrim(handle, axes, position, center, radius);
}

static inline void SetSpriteArray(SDrawOrderEntryData* submission, SPRITETYPE type, const SSpriteArray* sprites)
{
    if (submission)
    {
        submission->lSpriteType = type;
        submission->pSpriteArray = sprites;
    }
}

void ZRender::DrawSpriteArrayUV(unsigned int handle, const float* axes,
    const float* position, const float* center, float radius, const SSpriteArray* sprites)
{
    SetSpriteArray(AddDrawOrderPrim(handle, axes, position, center, radius), SPRITETYPE_ARRAY_UV, sprites);
}

void ZRender::DrawSpriteArrayRaw(unsigned int handle, const float* axes,
    const float* position, const float* center, float radius, const SSpriteArray* sprites)
{
    SetSpriteArray(AddDrawOrderPrim(handle, axes, position, center, radius), SPRITETYPE_ARRAY_RAW, sprites);
}

void ZRender::DrawSpriteArray(unsigned int handle, const float* axes,
    const float* position, const float* center, float radius, const SSpriteArray* sprites)
{
    SetSpriteArray(AddDrawOrderPrim(handle, axes, position, center, radius), SPRITETYPE_ARRAY, sprites);
}

void ZRender::DrawSpriteArrayBox(unsigned int handle, const float* axes,
    const float* position, const float* center, float radius, const SSpriteArrayBox* sprites)
{
    SetSpriteArray(AddDrawOrderPrim(handle, axes, position, center, radius), SPRITETYPE_ARRAY_BOX, sprites);
}

static inline bool IsBackFacing(const V3 localNormal, const float& distance,
    const float* axes, const float* position)
{
    V3 point;
    // Only XYZ is read. P4 fits the VC6 frame. Its local type is provisional.
    P4 normal;
    vmmul(normal, localNormal, axes);
    vaddscalar(point, position, normal, distance);
    return vdot(normal, point) > 0.0f;
}

SDrawOrderEntryData* ZRender::AddDrawOrderPrim(unsigned int handle,
    const float* axes, const float* position, const float* center, float radius)
{
    unsigned char* buffer = g_pSysInterface->m_renderer->m_primBuffer;
    if (!buffer || !handle)
        return 0;

    SPrims* record = reinterpret_cast<SPrims*>(buffer + handle);
    if (record->lType == SPrimHeader::Strip)
    {
        SPrimStrips* strip = static_cast<SPrimStrips*>(record);
        SPrimHeaderStrip* bounds = strip->Bounds(buffer);
        if (bounds->Plane0[0] < 2.0f)
        {
            if (IsBackFacing(bounds->Plane0, bounds->Plane0[3], axes, position))
            {
                if (bounds->Plane1[0] > 2.0f)
                    return 0;
                if (IsBackFacing(bounds->Plane1, bounds->Plane1[3], axes, position))
                    return 0;
            }
        }
    }

    // Windows grows the submission pool one page at a time.
    if (m_drawLists->lNumData == SDrawTypeList::EntriesPerBlock)
    {
        if (m_drawLists->lNumDataBlock + 1 == m_drawLists->lMaxNumDataBlocks)
        {
            if (m_drawLists->lMaxNumDataBlocks == SDrawTypeList::MaxDataBlocks)
            {
                ModuleDebugBreak();
            }
            REH2_UPRINTF("WARNING: Ran out of data blocks - increasing maximum number from %d to %d",
                m_drawLists->lMaxNumDataBlocks * SDrawTypeList::EntriesPerBlock,
                (m_drawLists->lMaxNumDataBlocks + 1) * SDrawTypeList::EntriesPerBlock);
            const unsigned int bytes = SDrawTypeList::EntriesPerBlock * sizeof(SDrawOrderEntryData);
            m_drawLists->pDataBuffer[m_drawLists->lMaxNumDataBlocks] =
                new SDrawOrderEntryData[SDrawTypeList::EntriesPerBlock];
            memset(m_drawLists->pDataBuffer[m_drawLists->lMaxNumDataBlocks], 0, bytes);
            ++m_drawLists->lMaxNumDataBlocks;
        }
        m_drawLists->lNumData = 0;
        ++m_drawLists->lNumDataBlock;
    }

    SDrawOrderList* group;
    if (record->lPackType == WithTypeStripPack)
        group = &m_activeDrawLists->PrimType[WithTypeStripGroup];
    else
        group = &m_activeDrawLists->PrimType[record->lType];
    if (group->lNumData == SDrawOrderList::MaxSubmissions)
        return 0;

    SDrawOrderEntryData* page = m_drawLists->pDataBuffer[m_drawLists->lNumDataBlock];
    SDrawOrderEntryData* submission = &page[m_drawLists->lNumData++];
    group->pDataBuffer[group->lNumData++] = submission;
    mcpy(submission->m, axes);
    vcpy(submission->p, position);
    vcpy(submission->c, center);
    submission->r = radius;
    submission->lMainPrim = handle;
    submission->lEnvironmentLightDrawId = m_environmentLightDrawId;
    submission->uListID = 0;
    submission->lDrawId = 0;
    submission->pBoneDest = 0;
    return submission;
}

void ZRender::DrawBasePrim(unsigned int index, const float* axes, const float* position)
{
    unsigned int handle = g_pSysInterface->m_renderer->m_frame->GetBasePrim(index);
    if (handle)
    {
        float center[3];
        SPrimHeaderStrip* bounds = PrimitiveBounds(handle);
        float radius = CalcBoundingSphere(center, bounds);
        DrawPrim(handle, axes, position, center, radius);
    }
}

void ZRender::DrawUniformPrim(unsigned int index, const float* axes,
    const float* position, float factor, ZCAMERA* view)
{
    unsigned int handle = g_pSysInterface->m_renderer->m_frame->GetBasePrim(index);
    if (handle)
    {
        float radius = factor * position[2];
        if (radius < 0.5f)
            return;
        if (view->m_flags & ZCAMERA::Orthographic)
            radius = factor / view->m_projection[0];
        float scaled[9];
        vscalar(scaled + 6, axes + 6, radius);
        vscalar(scaled + 3, axes + 3, radius);
        vscalar(scaled, axes, radius);
        float center[3];
        vset(center, 0, 0, 0);
        DrawPrim(handle, scaled, position, center, radius);
    }
}

void ZRender::DrawScaledPrim(unsigned int index, const float* axes,
    const float* position, const float* scale)
{
    unsigned int handle = g_pSysInterface->m_renderer->m_frame->GetBasePrim(index);
    if (handle)
    {
        float scaled[9];
        vscalar(scaled + 6, axes + 6, scale[0]);
        vscalar(scaled + 3, axes + 3, scale[1]);
        vscalar(scaled, axes, scale[2]);
        float center[3];
        vset(center, 0, 0, 0);
        DrawPrim(handle, scaled, position, center, vlen(scale));
    }
}

void ZRender::DrawLinePrim(const float* start, const float* end, unsigned int index)
{
    float axes[9];
    vsub(axes + 6, end, start);
    vset(axes + 3, 0, 1, 0);
    vset(axes, 0, 0, 1);
    DrawBasePrim(index, axes, start);
}

void ZRender::DrawTrianglePrim(const float* a, const float* b,
    const float* c, unsigned int index)
{
    if (!index)
        index = BasePrim::Triangle;
    float axes[9];
    vsub(axes + 6, b, a);
    vsub(axes + 3, c, a);
    vset(axes, 0, 0, 0);
    DrawBasePrim(index, axes, a);
}

void ZRender::DrawMatPrim(const float* axes,
    const float* position, ZCAMERA* view)
{
    float offset[3];
    vcpy(offset, position);
    if (!(view->m_flags & ZCAMERA::Orthographic))
        vsetlen(offset, 20.0f);
    DrawUniformPrim(g_pSysInterface->m_renderer->m_activeAxis + BasePrim::FirstAxis,
        axes, offset, 0.05f, view);
}

void ZRender::DrawBoxPrim(const float* axes,
    const float* position, const float* scale)
{
    DrawScaledPrim(BasePrim::Box, axes, position, scale);
}

void ZRender::DrawPyramidPrim(const float* axes,
    const float* position, const float* scale)
{
    DrawScaledPrim(BasePrim::Pyramid, axes, position, scale);
}

void ZRender::DrawSquarePrim(const float* axes,
    const float* position, const float* scale)
{
    DrawScaledPrim(BasePrim::Square, axes, position, scale);
}

void ZRender::DrawConePrim(const float* axes,
    const float* position, const float* scale)
{
    DrawScaledPrim(BasePrim::Cone, axes, position, scale);
}

void ZRender::DrawArcPrim(const float* axes,
    const float* position, const float* scale)
{
    DrawScaledPrim(BasePrim::Arc, axes, position, scale);
}

void ZRender::DrawGridPrim(const float* axes,
    const float* position, const float* scale)
{
    DrawScaledPrim(BasePrim::Grid, axes, position, scale);
}

void ZRender::DrawSpherePrim(const float* axes,
    const float* position, const float* scale)
{
    DrawScaledPrim(BasePrim::Sphere, axes, position, scale);
}

static inline void DrawSelectionIcon(ZRender* render, unsigned int normal, unsigned int highlighted,
    const float* axes, const float* position, float factor, ZCAMERA* view, bool selected)
{
    if (selected)
        render->DrawUniformPrim(highlighted, axes, position, factor, view);
    else
        render->DrawUniformPrim(normal, axes, position, factor, view);
}

void ZRender::DrawSoundPrim(const float* axes,
    const float* position, ZCAMERA* view, bool selected)
{
    DrawSelectionIcon(this, BasePrim::Sound, BasePrim::SoundSelected,
        axes, position, 0.015f, view, selected);
}

void ZRender::DrawSpotPrim(const float* axes,
    const float* position, ZCAMERA* view, bool selected)
{
    DrawSelectionIcon(this, BasePrim::Spot, BasePrim::SpotSelected,
        axes, position, 0.015f, view, selected);
}

void ZRender::DrawSphereConePrims(unsigned int first, unsigned int second,
    const float* axes, const float* position, float angle, float radius)
{
    float scale[3];
    if (angle > 3.14147067f)
    {
        vset(scale, radius, radius, radius);
        DrawScaledPrim(second, axes, position, scale);
        scale[2] = -scale[2];
        DrawScaledPrim(second, axes, position, scale);
        return;
    }

    scale[1] = scale[0] = fast_sin(angle) * radius;
    scale[2] = fast_cos(angle) * radius;
    DrawScaledPrim(first, axes, position, scale);

    float center[3];
    if (angle > 1.57079633f)
    {
        vcpy(center, position);
        vset(scale, radius, radius, radius);
    }
    else
    {
        vaddscalar(center, position, axes, scale[2]);
        scale[2] = radius - scale[2];
    }
    DrawScaledPrim(second, axes, center, scale);
}

void ZRender::DrawSquareConePrims(unsigned int first, unsigned int,
    const float* axes, const float* position, float angle, float radius, float aspect)
{
    float width;
    float height;
    if (aspect < 1.0f)
    {
        width = 1.0f;
        height = 1.0f / aspect;
    }
    else
    {
        width = aspect;
        height = 1.0f;
    }

    float x = fast_sin(angle) * width * radius * 0.5f;
    float y = fast_sin(angle) * height * radius * 0.5f;
    float scale[3];
    scale[0] = x;
    scale[1] = y;
    scale[2] = fast_cos(angle) * radius;
    DrawScaledPrim(first, axes, position, scale);
}

void ZRender::DrawSpotFallOffPrim(const float* axes,
    const float* position, float angle, float radius)
{
    DrawSphereConePrims(BasePrim::SpotFallOffCone, BasePrim::SpotFallOffCap,
        axes, position, angle, radius);
}

void ZRender::DrawSpotHotSpotPrim(const float* axes,
    const float* position, float angle, float radius)
{
    DrawSphereConePrims(BasePrim::SpotHotSpotCone, BasePrim::SpotHotSpotCap,
        axes, position, angle, radius);
}

void ZRender::DrawSquareSpotHotSpotPrim(const float* axes,
    const float* position, float angle, float radius, float aspect)
{
    DrawSquareConePrims(BasePrim::SquareSpotHotSpot, BasePrim::Pyramid,
        axes, position, angle, radius, aspect);
}

void ZRender::DrawSquareSpotFallOffPrim(const float* axes,
    const float* position, float angle, float radius, float aspect)
{
    DrawSquareConePrims(BasePrim::SquareSpotFallOff, BasePrim::Pyramid,
        axes, position, angle, radius, aspect);
}

void ZRender::DrawDirectHotSpotPrim(const float* axes,
    const float* position, const float* scale)
{
    DrawScaledPrim(BasePrim::DirectHotSpot, axes, position, scale);
}

void ZRender::DrawDirectFallOffPrim(const float* axes,
    const float* position, const float* scale)
{
    DrawScaledPrim(BasePrim::DirectFallOff, axes, position, scale);
}

void ZRender::DrawSoundFallOffPrim(const float* axes,
    const float* position, float angle, float radius)
{
    DrawSphereConePrims(BasePrim::SoundFallOffCone, BasePrim::SoundFallOffCap,
        axes, position, angle, radius);
}

void ZRender::DrawSoundHotSpotPrim(const float* axes,
    const float* position, float angle, float radius)
{
    DrawSphereConePrims(BasePrim::SoundHotSpotCone, BasePrim::SoundHotSpotCap,
        axes, position, angle, radius);
}

void ZRender::DrawOmniPrim(const float* axes,
    const float* position, ZCAMERA* view, bool selected)
{
    DrawSelectionIcon(this, BasePrim::Omni, BasePrim::OmniSelected,
        axes, position, 0.015f, view, selected);
}

void ZRender::DrawOmniFallOffPrim(const float* axes,
    const float* position, const float* scale)
{
    DrawScaledPrim(BasePrim::OmniFallOff, axes, position, scale);
}

void ZRender::DrawOmniHotSpotPrim(const float* axes,
    const float* position, const float* scale)
{
    DrawScaledPrim(BasePrim::OmniHotSpot, axes, position, scale);
}

void ZRender::DrawCameraPrim(const float* axes,
    const float* position, ZCAMERA* view, bool selected)
{
    DrawSelectionIcon(this, BasePrim::Camera, BasePrim::CameraSelected,
        axes, position, 0.01f, view, selected);
}

void ZRender::DrawCameraFovPrim(const float* axes,
    const float* position, const float* scale)
{
    DrawScaledPrim(BasePrim::CameraFov, axes, position, scale);
}

void ZRender::DrawSelectGeomPrim(const float* axes,
    const float* position, const float* scale)
{
    DrawScaledPrim(BasePrim::SelectGeom, axes, position, scale);
}

void ZRender::DrawSelectGroupPrim(const float* axes,
    const float* position, const float* scale)
{
    DrawScaledPrim(BasePrim::SelectGroup, axes, position, scale);
}

void ZRender::DrawDebugGeoms(const float* transform, const float* position,
    REFTAB* lines, REFTAB* triangles, REFTAB* boxes)
{
    mcpy(m_debugGeoms.m, transform);
    vcpy(m_debugGeoms.p, position);
    m_debugGeoms.prtLines = lines;
    m_debugGeoms.prtTriangles = triangles;
    m_debugGeoms.prtBoxes = boxes;
}

void ZRender::BeginCamera(const ZCAMERA* camera, unsigned int)
{
    m_environmentLightDrawId = 0;
    // DrawAttachedGeoms and ForceLightUpdate use a mutable camera later.
    m_sceneCamera = const_cast<ZCAMERA*>(camera);
    const float& fovScale = 1.176352f / camera->m_fieldOfView;
    const float depthScale = 1.0f / (fovScale * camera->m_viewDistance);
    m_depthScale = depthScale;
    m_activeDrawLists = m_drawLists;
    m_cameraActive = true;
    for (int i = 0; i < SDrawTypeList::GroupCount; ++i)
    {
        SDrawTypeList* const& groups = m_activeDrawLists;
        groups->PrimType[i].lLowDrawOrders = 0;
        groups->PrimType[i].lNumDrawOrders = 0;
        groups->PrimType[i].lNumData = 0;
    }
    m_drawLists->lNumPrims = 0;
    m_drawLists->lNumDataBlock = 0;
    m_drawLists->lNumData = 0;
}

void ZRender::EndCamera()
{
    m_cameraActive = false;
    FlushPrims();
    m_activeDrawLists = 0;
    m_environmentLightDrawId = 0;
    FlushDebugGeoms();
    memset(&m_debugGeoms, 0, sizeof(m_debugGeoms));
}

void ZRender::FlushPrims()
{
    m_cache->Update();
    CListUser* provider = g_pSysInterface->m_engine->GetListUser();
    unsigned int count;
    ZLightEntry* pending = m_cache->GetLightBaseGeomsRunData(&count);
    for (unsigned int i = 0; i < count; ++i)
    {
        ZBaseGeom* node = pending->m_pDrawEntry->m_pBaseGeom;
        if (node)
        {
            ZLIGHT* light = static_cast<ZLIGHT*>(node->GetGeom());
            if (light && light->m_classInfo->Type() == ZENVIRONMENT::TypeID)
            {
                if (light->LightCon() & ZLIGHT::AttributeChanged)
                {
                    m_sceneCamera->ForceLightUpdate();
                    light->SetLightAttributeChanged(false);
                }
            }
            else
            {
                if (node->Control() & BaseGeomControl::LightListDirty)
                {
                    node->LightNotifyPotentialDetachment(false);
                    node->UpdateLightListForLight();
                }
                else if ((light->LightCon() & ZLIGHT::AttributeChanged) && provider)
                    provider->NotifyAllMembers(node);
                light->SetLightAttributeChanged(false);
            }
            ++pending;
        }
    }

    UpdateLight(&m_activeDrawLists->PrimType[WithTypeStripGroup]);
    UpdateLight(&m_activeDrawLists->PrimType[SPrimHeader::Strip]);
    UpdateLight(&m_activeDrawLists->PrimType[SPrimHeader::Bones]);
    UpdateBoneModifiers(&m_activeDrawLists->PrimType[SPrimHeader::Bones]);
    m_cache->UpdateEnters();

    bool prepared[SDrawTypeList::GroupCount];
    struct Pass
    {
        unsigned int group;
        unsigned int begin;
        unsigned int end;
    };
    Pass passes[] = {
        {WithTypeStripGroup, 0, SDrawOrderList::BucketCount},
        {SPrimHeader::Strip, 0, TextureId::LateBegin},
        {SPrimHeader::Bones, 0, SDrawOrderList::BucketCount},
        {SPrimHeader::LineStrip, 0, SDrawOrderList::BucketCount},
        {SPrimHeader::Spline, 0, SDrawOrderList::BucketCount},
        {SPrimHeader::Strip, TextureId::Count, TextureId::Count + TextureId::LateBegin},
        {SPrimHeader::Sprite, 0, SDrawOrderList::BucketCount},
        {SPrimHeader::Strip, TextureId::LateBegin, TextureId::Count},
        {SPrimHeader::Strip, TextureId::Count + TextureId::LateBegin, SDrawOrderList::BucketCount}
    };
    memset(prepared, 0, sizeof(prepared));
    Pass* pass = passes;
    for (unsigned int passIndex = 0; passIndex < sizeof(passes) / sizeof(passes[0]); ++passIndex, ++pass)
    {
        unsigned int index = pass->group;
        if (!prepared[index])
        {
            prepared[index] = true;
            SortByTexture(&m_activeDrawLists->PrimType[index]);
        }
        unsigned int begin = m_activeDrawLists->PrimType[index].lLowDrawOrders;
        unsigned int end = m_activeDrawLists->PrimType[index].lNumDrawOrders;
        if (m_activeDrawLists->PrimType[index].lLowDrawOrders < pass->begin)
            m_activeDrawLists->PrimType[index].lLowDrawOrders = pass->begin;
        if (m_activeDrawLists->PrimType[index].lNumDrawOrders > pass->end)
            m_activeDrawLists->PrimType[index].lNumDrawOrders = pass->end;
        if (m_activeDrawLists->PrimType[index].lLowDrawOrders < m_activeDrawLists->PrimType[index].lNumDrawOrders)
            (this->*m_groupCallbacks[index])(&m_activeDrawLists->PrimType[index]);
        m_activeDrawLists->PrimType[index].lLowDrawOrders = begin;
        m_activeDrawLists->PrimType[index].lNumDrawOrders = end;
    }
    m_cache->CleanAllDrawPointers();
}

float ZRender::GetLetterSizeX() const
{
    return m_fontScaleX * 5.0f;
}

float ZRender::GetLetterSizeY() const
{
    return m_fontScaleY * 6.0f;
}

int ZRender::GetTextSizeX() const
{
    return static_cast<int>(GetSizeX() / GetLetterSizeX());
}

float ZRender::PixelAspectXY() const
{
    return 1.0f;
}

int ZRender::GetTextSizeY() const
{
    return static_cast<int>(GetSizeY() / GetLetterSizeY());
}

void ZRender::RoundToPixel(float* position) const
{
    int x = static_cast<int>(position[0] * GetSizeX());
    int y = static_cast<int>(position[1] * GetSizeY());
    position[0] = static_cast<float>(x) / GetSizeX();
    position[1] = static_cast<float>(y) / GetSizeY();
}

void __cdecl ZRender::UPlotF(int, int, const char*, ...)
{
}

void ZRender::SetFontSize(const float* size)
{
    if (!(size[0] <= 0) && !(size[1] <= 0))
    {
        m_fontScaleX = size[0];
        m_fontScaleY = size[1];
        if (m_textBuffer)
        {
            delete[] m_textBuffer;
            m_textBuffer = 0;
        }
    }
    else
        REH2_UPRINTF("Error: Font size must be positive");
}

void ZRender::GetFontSize(float* size) const
{
    size[0] = m_fontScaleX;
    size[1] = m_fontScaleY;
}

void __cdecl ZRender::UPlotFNxt(const char* text, ...)
{
    UPlotF(0, m_textLine++, text);
}

void ZRender::RemoveBaseGeom(ZBaseGeom* descriptor)
{
    if (m_cache)
        m_cache->RemoveBaseGeom(descriptor);
}

void ZRender::ChangePrim(ZBaseGeom* descriptor,
    unsigned int value)
{
    m_cache->ChangePrim(descriptor, value);
}

bool ZRender::Save(ZSaveGame* serializer)
{
    *serializer << *m_cameraList;
    return true;
}

bool ZRender::Load(ZLoadGame* serializer)
{
    *serializer >> *m_cameraList;
    return true;
}

void ZRender::Load2(ZLoadGame*)
{
}

// Provisional counterpart to the primitive controller's fallback.
// GetTextureData reads +0x68 and calls +0x1c here, +0x20 on SLUS.
class ZRenderBaseDll::TextureStore
{
public:
    virtual ~TextureStore();
    virtual void Reserved04();
    virtual void Reserved08();
    virtual void Reserved0C();
    virtual void Reserved10();
    virtual void Reserved14();
    virtual void Reserved18();
    virtual void* ResolveOffset(unsigned int offset);
};

ZRenderBaseDll::ZRenderBaseDll()
    : m_levels(8, 7)
{
    m_ragdollContainer = 0;
    m_textureLevel = -1;
    ZRenderBaseDll::SetTextureLevel(0);
    m_activeAxis = 0;
    m_frame = 0;
    m_primBuffer = 0;
    m_textureStore = 0;
    m_textureBuffer = 0;
    m_primDataEnd = 0;
    m_textureDataEnd = 0;
    m_primEnd = 0;
    m_collision = 0;
    m_flag = 0;
    m_disableWBuffer = 0;
    m_disableMultitexture = 0;
    m_disableHardwareTnL = 0;
    m_disableEMBM = 0;
    m_tripleBuffering = 0;
    m_disableNVExt = 0;
    m_disableVSync = 0;
    m_disablePolyLimit = 0;
    m_stereoView = 0;
    m_multisample = 0;
    m_anisotropic = 0;
    m_refreshRate = 0;
    m_disableDXT = 0;
    m_disablePal = 0;
    m_debugVideo = 0;
    m_showFrameRate = 0;
    m_hitman2 = 0;
    m_transitionColor = 0;
    m_transitionActive = 0;
    m_gammaValue = 1.0f;
    m_trilinearFiltering = 1;
    m_color = 0xff202030;
}

// AllocSequence transfers char arrays through InstallPrimBuffer and
// InstallTextureBuffer. The renderer addresses both as unsigned bytes.
static inline void ReleasePack(unsigned char* buffer)
{
    if (buffer)
        delete[] reinterpret_cast<char*>(buffer);
}

ZRenderBaseDll::~ZRenderBaseDll()
{
    if (m_collision != 0)
    {
        delete m_collision;
    }
    if (m_frame != 0)
    {
        delete m_frame;
    }
    ReleasePack(m_primBuffer);
    if (m_textureStore != 0)
    {
        delete m_textureStore;
    }
    ReleasePack(m_textureBuffer);
    ZRenderBaseDll::SetTextureLevel(-1);
}

bool ZRenderBaseDll::CleanupBeforeCloseDown()
{
    return false;
}

void ZRenderBaseDll::ParseOptions()
{
    char* value;
    if (g_pSysInterface->GetOption("Anisotropy", &value))
    {
        m_anisotropic = atol(value);
        if (m_anisotropic > 2)
            m_anisotropic = 2;
        if (m_anisotropic == 1)
            m_anisotropic = 2;
    }
    if (g_pSysInterface->GetOption("Antialias", &value))
        m_multisample = atol(value);
    if (g_pSysInterface->GetOption("DebugVideo", &value))
        m_debugVideo = 1;
    if (g_pSysInterface->GetOption("DisableDXT", &value))
        m_disableDXT = 1;
    if (g_pSysInterface->GetOption("DisableHWTnL", &value))
    {
        bool disabled = *value == 0 ? true : atol(value) != 0;
        m_disableHardwareTnL = disabled;
    }
    if (g_pSysInterface->GetOption("DisableMultiTexture", &value))
        m_disableMultitexture = 1;
    if (g_pSysInterface->GetOption("DisableNVExt", &value))
        m_disableNVExt = 1;
    if (g_pSysInterface->GetOption("DisablePAL", &value))
        m_disablePal = 1;
    if (g_pSysInterface->GetOption("DisablePolyLimit", &value))
        m_disablePolyLimit = 1;
    if (g_pSysInterface->GetOption("DisableVSync", &value))
        m_disableVSync = 1;
    if (g_pSysInterface->GetOption("DisableWBuffer", &value))
        m_disableWBuffer = 1;
    if (g_pSysInterface->GetOption("DisableEMBM", &value))
        m_disableEMBM = 1;
    if (g_pSysInterface->GetOption("EnableTripleBuffering", &value))
        m_tripleBuffering = 1;
    if (g_pSysInterface->GetOption("GammaValue", &value))
        m_gammaValue = static_cast<float>(atof(value));
    if (g_pSysInterface->GetOption("RefreshRate", &value))
        m_refreshRate = atol(value);
    if (g_pSysInterface->GetOption("ShowFrameRate", &value))
        m_showFrameRate = 1;
    if (g_pSysInterface->GetOption("StereoView", &value))
        m_stereoView = 1;
    if (g_pSysInterface->GetOption("DisableTrilinearFiltering", &value))
        m_trilinearFiltering = 0;
    if (!striwcmp(g_pSysInterface->m_projectPath, "*Hitman2*"))
        m_hitman2 = 1;
}

void ZRenderBaseDll::Init()
{
    ParseOptions();
}

template<class Prefix>
static inline unsigned char* PackDataEnd(Prefix* pack)
{
    return reinterpret_cast<unsigned char*>(pack) + pack->dataEndOffset;
}

bool ZRenderBaseDll::Save(ZSaveGame* serializer)
{
    serializer->SetBufferNr(ST_RENDER);
    unsigned char* data = PackDataEnd(reinterpret_cast<SPrimPackPrefix*>(m_primBuffer));
    unsigned int remaining = m_primDataEnd - data;
    *serializer << remaining;
    if (remaining != 0)
    {
        REH2_UPRINTF("ZRenderBaseDll::Save Prims Save Size %.2fKb", remaining / (1024.0f * 1024.0f));
        serializer->Add(data, remaining);
    }
    m_ragdollContainer->Save(serializer);
    g_pSysInterface->m_currentRender->Save(serializer);
    return true;
}

bool ZRenderBaseDll::Load(ZLoadGame* serializer)
{
    serializer->SetBufferNr(ST_RENDER);
    unsigned char* data = PackDataEnd(reinterpret_cast<SPrimPackPrefix*>(m_primBuffer));
    unsigned int remaining = m_primDataEnd - data;
    *serializer >> remaining;
    if (remaining != 0)
    {
        REH2_UPRINTF("ZRenderBaseDll::Load Prims Load Size %.2fKb", remaining / (1024.0f * 1024.0f));
        serializer->Get(data, remaining);
        m_primDataEnd = data + remaining;
    }
    m_ragdollContainer->Load(serializer);
    g_pSysInterface->m_currentRender->Load(serializer);
    return true;
}

void ZRenderBaseDll::Load2(ZLoadGame* serializer)
{
    m_ragdollContainer->Load2();
    serializer->SetBufferNr(ST_RENDER);
    g_pSysInterface->m_currentRender->Load2(serializer);
}

void ZRenderBaseDll::Cleanup()
{
    ReleasePack(m_primBuffer);
    m_primBuffer = 0;
    if (m_frame != 0)
    {
        delete m_frame;
    }
    m_frame = 0;
    ReleasePack(m_textureBuffer);
    m_textureBuffer = 0;
    if (m_textureStore != 0)
    {
        delete m_textureStore;
    }
    m_textureStore = 0;
}

void ZRenderBaseDll::InitTexturePack()
{
    ReleasePack(m_textureBuffer);
    m_textureBuffer = 0;
}

void ZRenderBaseDll::InitPrimPack()
{
    ReleasePack(m_primBuffer);
    m_primBuffer = 0;
}

template<class Prefix>
static inline void InstallPack(unsigned char*& base, unsigned char*& end, unsigned char*& dataEnd,
                               Prefix* data, unsigned int size)
{
    ReleasePack(base);
    unsigned char* buffer = reinterpret_cast<unsigned char*>(data);
    base = buffer;
    dataEnd = PackDataEnd(data);
    end = buffer + size;
}

void ZRenderBaseDll::InstallPrimBuffer(void* data, unsigned int size)
{
    InstallPack(m_primBuffer, m_primEnd, m_primDataEnd,
                static_cast<SPrimPackPrefix*>(data), size);
}

ZTextureBase* ZRenderBaseDll::GetTexture(unsigned int texture)
{
    return m_textureManager->GetRecord(texture, 0);
}

void ZRenderBaseDll::InstallTextureBuffer(void* data, unsigned int size)
{
    InstallPack(m_textureBuffer, m_textureEnd, m_textureDataEnd,
                static_cast<STexturePackPrefix*>(data), size);
}

void ZRenderBaseDll::SetActiveAxis(unsigned int index)
{
    m_activeAxis = index;
}

void ZRenderBaseDll::PushScene(const char*)
{
    InitBoneModifier();
    SetTextureLevel(m_textureLevel + 1);
}

void ZRenderBaseDll::PopScene()
{
    delete m_ragdollContainer;
    m_ragdollContainer = 0;
    if (m_transitionActive != 0)
    {
        g_pSysInterface->m_currentRender->FadeScreen(m_transitionValue, m_transitionColor);
    }
    ZRender* system = g_pSysInterface->m_currentRender;
    if (system != 0)
    {
        system->m_maxFrameInterval = 1;
    }
    int level = m_textureLevel - 1;
    m_transitionActive = 0;
    SetTextureLevel(level);
}

void ZRenderBaseDll::SetPopSceneFade(float value, unsigned int color)
{
    m_transitionColor = color;
    m_transitionValue = value;
    if (value != 0.0f)
        m_transitionActive = true;
    else
        m_transitionActive = false;
}

struct TextureLevelState
{
    unsigned int reserved;
    unsigned char* texture;
    unsigned char* prim;
    unsigned char* primEnd;
    unsigned char* primDataEnd;
    unsigned char* textureEnd;
    unsigned char* textureDataEnd;
};

void ZRenderBaseDll::SetTextureLevel(int level)
{
    ZRender* render = g_pSysInterface->m_currentRender;
    if (render && render->m_cache)
    {
        render->m_cache->Reset();
    }
    if (m_textureLevel < 0 || level < 0)
    {
        m_levels.Clear();
        m_textureLevel = level;
        return;
    }
    if (m_textureLevel < level)
    {
        int target;
        do
        {
            // AddStart inserts the key at the front and returns the payload.
            TextureLevelState* state = reinterpret_cast<TextureLevelState*>(
                m_levels.AddStart(m_textureLevel));
            state->reserved = 0;
            state->texture = m_textureBuffer;
            state->prim = m_primBuffer;
            state->primEnd = m_primEnd;
            state->primDataEnd = m_primDataEnd;
            state->textureEnd = m_textureEnd;
            // Provisional volatile reads. The DLL reloads level after the last
            // texture pointer, then compares it against the incremented index.
            unsigned char* dataEnd = static_cast<unsigned char* volatile&>(m_textureDataEnd);
            target = static_cast<volatile int&>(level);
            state->textureDataEnd = dataEnd;
            m_textureBuffer = 0;
            m_primBuffer = 0;
            m_primEnd = 0;
            m_primDataEnd = 0;
            m_textureEnd = 0;
            m_textureDataEnd = 0;
            ++m_textureLevel;
        } while (m_textureLevel < target);
    }
    else if (m_textureLevel > level)
    {
        do
        {
            // GetRefPtrNr returns the level key. The seven saved words follow it.
            TextureLevelState* state = reinterpret_cast<TextureLevelState*>(
                m_levels.GetRefPtrNr(0) + 1);
            ReleasePack(m_textureBuffer);
            ReleasePack(m_primBuffer);
            m_textureBuffer = state->texture;
            m_primBuffer = state->prim;
            m_primEnd = state->primEnd;
            m_primDataEnd = state->primDataEnd;
            m_textureEnd = state->textureEnd;
            m_textureDataEnd = state->textureDataEnd;
            m_levels.Remove(m_textureLevel - 1);
            --m_textureLevel;
        } while (m_textureLevel > level);
    }
}

void* ZRenderBaseDll::GetTextureData(unsigned int offset)
{
    if (!m_textureBuffer)
    {
        if (!m_textureStore)
        {
            REH2_UPRINTF("WARNING: Tried to get buffer data pointer from offset %d but packbuffer and pack is zero",
                offset);
            return 0;
        }
        return m_textureStore->ResolveOffset(offset);
    }
    return m_textureBuffer + offset;
}

ZBoneModifyBase* ZRenderBaseDll::CreateBoneModifier(unsigned int boneCount)
{
    return new ZBoneModifyBase(boneCount);
}

void ZRenderBaseDll::InitBoneModifier()
{
    if (m_ragdollContainer != 0)
    {
        ModuleDebugBreak();
    }
    m_ragdollContainer = new ZRagdollContainer(6);
}

ZRagdollContainer* ZRenderBaseDll::GetRagdollContainer()
{
    return m_ragdollContainer;
}

ZDrawBaseGeoms::ZDrawBaseGeoms()
{
    m_boneCount = 0;
    m_shadowCount = 0;
    m_queueEnd = 0;
    m_queueStart = 0;
    m_enterCursor = 0;
    m_lastIndex = 0;
    m_removedCount = 0;
    m_freeHead = 0;
    m_freeTail = 0;
    m_lightCount = 0;
    m_frame = 1;
    m_removedLifetimeFrames = 2;
    m_queueLifetimeFrames = 10;
    memset(m_records, 0, sizeof(m_records));
}

ZDrawBaseGeoms::~ZDrawBaseGeoms()
{
}

void ZDrawBaseGeoms::Save(ZSaveGame* save)
{
    *save << m_frame;
    ZStackArray<128, ZLNKOBJ*> links;
    for (int i = 0; i != m_lastIndex; ++i)
    {
        ZBaseGeom* geom = m_records[i].m_pBaseGeom;
        if (geom && !(geom->DrawId() & LightIdFlag))
        {
            ZDrawEntry* entry = GetDrawEntry(geom);
            if (entry)
            {
                unsigned int mode = entry->m_lLODLevel;
                *save << g_pSysInterface->m_engine->GeomPtrToRef(geom);
                *save << mode;
                if (geom->IsDerivedFrom(ZLNKOBJ::TypeID))
                    links.Add(static_cast<ZLNKOBJ*>(geom->GetGeom()));
            }
        }
    }
    *save << -1;
    unsigned int nrLinks = links.count;
    for (unsigned int j = nrLinks; j != 0; --j)
    {
        ZLNKOBJ* link = links.entries[nrLinks - j];
        ZBaseGeom* geom = link->m_pBaseGeom;
        ZDrawEntry* entry = GetDrawEntry(geom);
        unsigned int count = link->m_boneCount;
        if (entry->m_pBones)
        {
            *save << count;
            unsigned char data[ZBoneModifyBase::MaxBones * (sizeof(ZBone) + sizeof(ZBlendBone))];
            unsigned int size = count * (sizeof(ZBone) + sizeof(ZBlendBone));
            memcpy(data, entry->m_pBones, size);
            ZBlendBone* local = reinterpret_cast<ZBlendBone*>(data + count * sizeof(ZBone));
            char* base = g_pSysInterface->m_engine->GetAnimBuffer();
            for (unsigned int k = 0; k != count; ++local, ++k)
                if (local->m_anim)
                    local->m_anim -= reinterpret_cast<unsigned int>(base);
            save->Add(data, size);
        }
        else
            *save << 0u;
    }
}

void ZDrawBaseGeoms::Load(ZLoadGame*)
{
}

void ZDrawBaseGeoms::Load2(ZLoadGame* load)
{
    *load >> m_frame;
    ZStackArray<128, ZLNKOBJ*> links;
    unsigned int ref;
    do
    {
        *load >> ref;
        if (ref == ~0u)
            break;
        ZBaseGeom* geom = g_pSysInterface->m_engine->GeomRefToBasePtr(ref);
        unsigned int mode;
        *load >> mode;
        Notify(geom, static_cast<unsigned char>(mode), 0);
        if (geom->IsDerivedFrom(ZLNKOBJ::TypeID))
            links.Add(static_cast<ZLNKOBJ*>(geom->GetGeom()));
    } while (true);
    UpdateEnters();
    unsigned int nrLinks = links.count;
    for (unsigned int i = nrLinks; i != 0; --i)
    {
        ZLNKOBJ* link = links.entries[nrLinks - i];
        ZBaseGeom* geom = link->m_pBaseGeom;
        ZDrawEntry* entry = GetDrawEntry(geom);
        unsigned int count;
        *load >> count;
        load->Get(entry->m_pBones, count * (sizeof(ZBone) + sizeof(ZBlendBone)));
        ZBlendBone* local = reinterpret_cast<ZBlendBone*>(entry->m_pBones + count);
        char* base = g_pSysInterface->m_engine->GetAnimBuffer();
        for (unsigned int k = 0; k != count; ++local, ++k)
            if (local->m_anim)
                local->m_anim += reinterpret_cast<unsigned int>(base);
    }
}

void ZDrawBaseGeoms::CleanAllDrawPointers()
{
    int index = 0;
    if (m_lastIndex != 0)
    {
        ZDrawEntry* current = m_records;
        do
        {
            ZBaseGeom* record = current->m_pBaseGeom;
            if (record != 0 && (record->DrawId() & LightIdFlag) == 0)
            {
                ZDrawEntry* entry = GetDrawEntry(record);
                entry->m_pData = 0;
            }
            ++index;
            ++current;
        }
        while (index != m_lastIndex);
    }
}

// Inferred shared operation in Update and the SLUS queue drain.
inline void ZDrawBaseGeoms::ReleaseDrawEntry(ZBaseGeom* geom, ZDrawEntry* entry)
{
    AddFreeDrawId(geom->DrawId());
    if (geom->DrawId() & LightIdFlag)
        AddFreeLight(entry->light);
    else
        Leave(entry);
    *entry->m_pDrawBaseGeoms = 0;
    entry->m_pBaseGeom = 0;
    geom->m_lDrawId = 0;
}

inline void ZDrawBaseGeoms::ForceAllLeave()
{
    int end = m_queueEnd;
    while (m_queueStart != end)
    {
        ZBaseGeom* geom = m_queue[m_queueStart];
        m_queueStart = (m_queueStart + 1) & QueueMask;
        if (geom)
        {
            ZDrawEntry* entry = GetDrawEntry(geom);
            ReleaseDrawEntry(geom, entry);
        }
    }
}

void ZDrawBaseGeoms::Reset()
{
    while (!Update())
    {
        FrameUpdate();
    }
    memset(m_records, 0, sizeof(m_records));
    m_boneCount = 0;
    m_shadowCount = 0;
    m_queueEnd = 0;
    m_queueStart = 0;
    m_enterCursor = 0;
    m_lastIndex = 0;
    m_freeHead = 0;
    m_freeTail = 0;
}

static inline void SendCameraCommand(ZBaseGeom* geom, unsigned short command)
{
    if (geom->WantCameraMsg())
    {
        ZGEOM* link = geom->GetGeom();
        if (link)
            link->SendCommand(link, command, 0);
    }
}

void ZDrawBaseGeoms::Enter(ZBaseGeom* geom)
{
    unsigned int previous = geom->Control();
    geom->SetControlDirect(BaseGeomControl::InDrawSet, 0);
    unsigned int updated = geom->Control();
    if ((updated & BaseGeomControl::CastShadows) && !(updated & BaseGeomControl::OwnerDraw))
        AddShadowCaster(GetDrawEntry(geom));
    unsigned char* table = g_pSysInterface->m_renderer->m_primBuffer;
    if (reinterpret_cast<const SPrimHeader*>(table + geom->Prim())->lType == SPrimHeader::Bones)
        AddBoneObject(GetDrawEntry(geom));
    if (!(previous & BaseGeomControl::InDrawSet))
        SendCameraCommand(geom, CameraCommand::Enter);
}

void ZDrawBaseGeoms::EnterRetry(ZBaseGeom*)
{
}

void ZDrawBaseGeoms::EnterLOD(ZBaseGeom*)
{
}

static inline void RemoveDrawLinks(ZDrawBaseGeoms* draw, const ZDrawEntry* entry, bool restore)
{
    if (entry->m_lShadowCasterId)
        draw->RemoveShadowCaster(entry);
    if (entry->m_lBoneObjectId)
        draw->RemoveBoneObject(entry, restore);
}

void ZDrawBaseGeoms::Leave(ZDrawEntry* entry)
{
    RemoveDrawLinks(this, entry, true);
    ZBaseGeom* geom = entry->m_pBaseGeom;
    if (geom)
    {
        geom->SetControlDirect(0, BaseGeomControl::InDrawSet);
        SendCameraCommand(geom, CameraCommand::Leave);
    }
}

void ZDrawBaseGeoms::ChangePrim(ZBaseGeom*, unsigned int)
{
}

void ZDrawBaseGeoms::RemoveBaseGeom(ZBaseGeom* geom)
{
    if (geom->DrawId())
    {
        ZDrawEntry* entry = GetDrawEntry(geom);
        RemoveDrawLinks(this, entry, false);
        m_removed[m_removedCount] = geom->DrawId();
        ++m_removedCount;
        *entry->m_pDrawBaseGeoms = 0;
        entry->m_lShadowCasterId = 0;
        entry->m_lBoneObjectId = 0;
        entry->m_pBaseGeom = 0;
        geom->m_lDrawId = 0;
    }
}

ZDrawEntry* ZDrawBaseGeoms::GetDrawEntry(const ZBaseGeom* geom) const
{
    // VC6 widens the direct field load into EDX before the tail call.
    return GetDrawEntry(geom->m_lDrawId);
}

ZDrawEntry* ZDrawBaseGeoms::GetDrawEntry(unsigned short id) const
{
    return const_cast<ZDrawEntry*>(&m_records[(id & DrawIdMask) - 1]);
}

void ZDrawBaseGeoms::Notify(ZBaseGeom* descriptor,
    unsigned char lod, SDrawOrderEntryData* data)
{
    if (!descriptor->DrawId())
    {
        descriptor->m_lDrawId = GetDrawId();

        ZDrawEntry* record = GetDrawEntry(descriptor);
        memset(record, 0, sizeof(*record));
        ZBaseGeom** queueSlot = &m_queue[m_queueEnd];
        record->m_pDrawBaseGeoms = queueSlot;
        record->m_pData = data;
        record->m_pBaseGeom = descriptor;
        record->m_lLODLevel = lod;
        record->m_lWantedLODLevel = lod;
        m_queue[m_queueEnd] = descriptor;
        m_queueEnd = (m_queueEnd + 1) & QueueMask;
    }
    else
    {
        ZDrawEntry* record = GetDrawEntry(descriptor);
        record->m_pData = data;
        if (record->m_lLastUpdate)
        {
            record->m_lLastUpdate = m_frame;
            if (record->m_lLODLevel != lod)
                record->m_lWantedLODLevel = lod | ZDrawEntry::PendingLOD;
        }
    }
}

inline void ZDrawBaseGeoms::AddFreeDrawId(unsigned short id)
{
    m_freeIndices[m_freeTail] = id & DrawIdMask;
    m_freeTail = (m_freeTail + 1) & QueueMask;
}

inline unsigned short ZDrawBaseGeoms::GetDrawId()
{
    unsigned short index;
    if (m_freeHead != m_freeTail)
    {
        index = m_freeIndices[m_freeHead];
        m_freeHead = (m_freeHead + 1) & QueueMask;
    }
    else
        index = static_cast<unsigned short>(++m_lastIndex);
    return index;
}

void ZDrawBaseGeoms::UpdateEnters()
{
    while (m_enterCursor != m_queueEnd)
    {
        ZBaseGeom* record = m_queue[m_enterCursor];
        m_enterCursor = (m_enterCursor + 1) & QueueMask;
        if (record != 0)
        {
            ZDrawEntry* result = GetDrawEntry(record);
            result->m_lLastUpdate = m_frame;
            if ((record->DrawId() & LightIdFlag) == 0)
            {
                result->m_lLODLevel &= ZDrawEntry::LODMask;
                Enter(record);
            }
        }
    }
}

void ZDrawBaseGeoms::FrameUpdate()
{
    ++m_frame;
}

bool ZDrawBaseGeoms::Update()
{
    int cutoff = m_frame - m_removedLifetimeFrames;
    int count = m_removedCount;
    m_removedCount = 0;
    for (int i = 0; i != count; ++i)
    {
        unsigned short id = m_removed[i];
        ZDrawEntry* entry = GetDrawEntry(id);
        if (entry->m_lLastUpdate > cutoff)
        {
            m_removed[m_removedCount] = id;
            ++m_removedCount;
        }
        else
        {
            AddFreeDrawId(id);
            if (id & LightIdFlag)
                AddFreeLight(entry->light);
            else
                Leave(entry);
        }
    }

    UpdateEnters();
    int threshold = m_frame - m_queueLifetimeFrames;
    int end = m_queueEnd;
    int limit = 100;
    int leaveLimit = 50;
    if (g_pSysInterface->m_currentRender->m_cameraChanged)
        leaveLimit = limit = 0x7fffffff;
    while (m_queueStart != end)
    {
        ZBaseGeom* geom = m_queue[m_queueStart];
        m_queueStart = (m_queueStart + 1) & QueueMask;
        if (!geom)
            continue;
        ZDrawEntry* entry = GetDrawEntry(geom);
        if (entry->m_lLastUpdate > threshold)
        {
            if (entry->m_lWantedLODLevel & ZDrawEntry::PendingLOD)
            {
                entry->m_lWantedLODLevel &= ZDrawEntry::LODMask;
                EnterLOD(geom);
                entry->m_lLODLevel = entry->m_lWantedLODLevel;
            }
            if (entry->m_lLastUpdate == m_frame && (entry->m_lSize & ZDrawEntry::RetryAllocation))
                EnterRetry(geom);
            entry->m_pDrawBaseGeoms = &m_queue[m_queueEnd];
            m_queue[m_queueEnd] = geom;
            m_queueEnd = (m_queueEnd + 1) & QueueMask;
        }
        else
        {
            ReleaseDrawEntry(geom, entry);
            if (!leaveLimit--)
                break;
        }
        if (!limit--)
            break;
    }
    m_enterCursor = m_queueEnd;
    if (!m_removedCount && m_queueStart == m_queueEnd)
        return true;
    return false;
}

// The method and its position between Update and GetShadowCasters come
// from SLUS renderbase.cpp. Windows has no m_pDirectLights in ZDrawEntry.
// The unreferenced Windows version remains provisional.
float ZDrawBaseGeoms::CalcLightInterpolationPercent(ZDrawEntry* entry)
{
    if (!entry->m_pBones)
        return 1.0f;

    ZLNKOBJ* link = static_cast<ZLNKOBJ*>(entry->m_pBaseGeom->GetGeom());
    if (link->GetCutSequence())
        return 1.0f;

    V3 distance;
    float speed = link->GetLastFrameMovedDistance(distance);
    if (speed == 0.0f && distance[0] == 0.0f && distance[1] == 0.0f && distance[2] == 0.0f)
        return 0.1f;

    float percent = vlen2(distance) * 0.01f + speed * 100.0f;
    if (percent > 0.2f)
        return 0.2f;
    return percent;
}

unsigned int ZDrawBaseGeoms::GetShadowCasters(ZBaseGeom** result) const
{
    unsigned int count = 0;
    for (unsigned int i = 0; i != m_shadowCount; ++i)
        result[count++] = m_shadows[i]->m_pBaseGeom;
    return count;
}

// SLUS uses the player bit from AddBoneObject and the
// submission Z. No clamp follows the depth calculation.
inline float ZDrawBaseGeoms::CasterShadowInsensitivity(const ZBaseGeom* geom) const
{
    ZDrawEntry* entry = GetDrawEntry(geom);
    if (entry->m_lControl & 2)
        return 1.0f;
    if (entry->m_pData && entry->m_lLastUpdate == m_frame)
        return (2000.0f - entry->m_pData->p[2]) * 0.0005f;
    return 0.0f;
}

static inline bool ValidForShadow(const ZBaseGeom* geom)
{
    if (geom->DrawId() != 0 && (geom->Control() & BaseGeomControl::Invisible) == 0)
        return true;
    return false;
}

bool ZDrawBaseGeoms::ValidateCaster(const ZBaseGeom* geom) const
{
    return ValidForShadow(geom);
}

bool ZDrawBaseGeoms::ValidateReceiver(const ZBaseGeom* geom) const
{
    return ValidForShadow(geom);
}

void ZDrawBaseGeoms::AddShadowCaster(ZDrawEntry* entry)
{
    if (m_shadowCount != MaxShadowCasters)
    {
        m_shadows[m_shadowCount] = entry;
        ++m_shadowCount;
        entry->m_lShadowCasterId = static_cast<unsigned char>(m_shadowCount);
    }
}

void ZDrawBaseGeoms::RemoveShadowCaster(const ZDrawEntry* entry)
{
    ZDrawEntry* last = m_shadows[--m_shadowCount];
    if (last != entry)
    {
        last->m_lShadowCasterId = entry->m_lShadowCasterId;
        m_shadows[entry->m_lShadowCasterId - 1] = last;
    }
}

unsigned int ZDrawBaseGeoms::GetVisibleBoneObjects(ZBaseGeom** result)
{
    unsigned int count = 0;
    for (unsigned int i = 0; i < m_boneCount; ++i)
    {
        ZDrawEntry* entry = m_bones[i];
        ZBaseGeom* geom = entry->m_pBaseGeom;
        if (geom->Control() & BaseGeomControl::OwnerDraw)
        {
            m_bones[i] = m_bones[--m_boneCount];
            --i;
        }
        else if (entry->m_lLastUpdate >= m_frame - 1)
            result[count++] = geom;
    }
    return count;
}

void ZDrawBaseGeoms::AddBoneObject(ZDrawEntry* entry)
{
    if (m_boneCount != MaxBoneObjects)
    {
        m_bones[m_boneCount] = entry;
        ++m_boneCount;
        if (entry->m_pBaseGeom->IsDerivedFrom(ZPlayer::TypeID))
            entry->m_lControl |= 2;
        entry->m_lBoneObjectId = static_cast<unsigned char>(m_boneCount);
    }
}

void ZDrawBaseGeoms::RemoveBoneObject(const ZDrawEntry* entry, bool restore)
{
    if (restore && entry->m_pBones)
    {
        ZLNKOBJ* link = static_cast<ZLNKOBJ*>(entry->m_pBaseGeom->GetGeom());
        unsigned int prim = link->m_pBaseGeom->Prim();
        const SBoneDefinition* definitions = g_pSysInterface->m_renderer->m_frame->GetBoneDefinitions(prim);
        link->SetDefaultBones(entry->m_pBones, definitions);
    }
    ZDrawEntry* last = m_bones[--m_boneCount];
    if (last != entry)
    {
        last->m_lBoneObjectId = entry->m_lBoneObjectId;
        m_bones[entry->m_lBoneObjectId - 1] = last;
    }
}

ZLightEntry* ZDrawBaseGeoms::GetLightBaseGeomsRunData(unsigned int* count)
{
    *count = m_lightCount;
    return m_lights;
}

inline void ZDrawBaseGeoms::LightNotify(ZBaseGeom* descriptor,
    const float* transform, const float* position)
{
    ZLightEntry* pending;
    if (!descriptor->DrawId())
    {
        LightEnter(descriptor);
        descriptor->m_lDrawId = GetDrawId() | LightIdFlag;
        ZDrawEntry* record = GetDrawEntry(descriptor);
        memset(record, 0, sizeof(*record));
        record->m_pDrawBaseGeoms = &m_queue[m_queueEnd];
        record->m_pBaseGeom = descriptor;
        m_queue[m_queueEnd] = descriptor;
        m_queueEnd = (m_queueEnd + 1) & QueueMask;
        pending = AddLightEntry();
        record->light = pending;
        pending->m_pDrawEntry = record;
    }
    else
    {
        ZDrawEntry* record = GetDrawEntry(descriptor);
        if (record->m_lLastUpdate)
            record->m_lLastUpdate = m_frame;
        pending = record->light;
    }
    mcpy(pending->m_mMatrix, transform);
    pending->m_vPosition[0] = position[0];
    pending->m_vPosition[1] = position[1];
    pending->m_vPosition[2] = position[2];
}

inline ZLightEntry* ZDrawBaseGeoms::AddLightEntry()
{
    return &m_lights[m_lightCount++];
}

inline void ZDrawBaseGeoms::AddFreeLight(ZLightEntry* light)
{
    LightLeave(light);
    ZLightEntry* last = &m_lights[--m_lightCount];
    if (last != light)
    {
        last->m_pDrawEntry->light = light;
        *light = *last;
    }
}

void ZDrawBaseGeoms::LightEnter(ZBaseGeom* record)
{
    if ((record->Control() & BaseGeomControl::InDrawSet) == 0)
    {
        record->SetControlDirect(BaseGeomControl::InDrawSet, 0);
        SendCameraCommand(record, CameraCommand::Enter);
    }
}

void ZDrawBaseGeoms::LightLeave(const ZLightEntry* light)
{
    ZBaseGeom* value = light->m_pDrawEntry->m_pBaseGeom;
    if (value != 0)
    {
        value->SetControlDirect(0, BaseGeomControl::InDrawSet);
        SendCameraCommand(value, CameraCommand::Leave);
    }
}

void ZDrawBaseGeoms::CreateDefaultBones(ZBone* bones, ZLNKOBJ* geometry)
{
    unsigned int prim = geometry->m_pBaseGeom->Prim();
    int count = g_pSysInterface->m_renderer->m_frame->GetNrBones(prim);
    geometry->GetDefaultBones(bones);
    // The virtual call can change the primitive. Read it again for the definitions.
    unsigned int handle = geometry->m_pBaseGeom->Prim();
    const SBoneDefinition* definitions = g_pSysInterface->m_renderer->m_frame->
        GetBoneDefinitions(handle);

    // The caller allocates one 48-byte bone and one 36-byte local record per bone.
    ZBlendBone* local = reinterpret_cast<ZBlendBone*>(bones + count);
    memset(local, 0, count * sizeof(ZBlendBone));
    const ZBone* current = bones;
    for (int i = 0; i != count; ++i)
    {
        M33 matrix;
        V3 position;
        if (i)
        {
            CopyBoneTransform(matrix, position, current);
            const ZBone& parent = bones[definitions->lPrevBoneNr];
            RemoveBoneParent(matrix, position, parent);
        }
        else
        {
            mreset(matrix);
            vset(position, 0.0f, 0.0f, 0.0f);
        }
        mattoquat(local->m_rotation, matrix);
        vcpy(local->m_position, position);
        ++definitions;
        ++current;
        ++local;
    }
}
