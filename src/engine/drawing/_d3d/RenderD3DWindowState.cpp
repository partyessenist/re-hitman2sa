#define REH2_RENDER_D3D_WINDOW_STATE_CPP
#include "engine/system/module_delete.h"
#include "engine/timetype_math.inl"
#include "engine/drawing/renderbasedll.h"
#include "engine/drawing/renderwin.h"
#include "RenderD3DFrameRecord.h"
#include "RenderD3DDrawOrder.h"
#include "RenderD3DMeshLOD.h"
#include "RenderD3DSceneProjection.h"
#include "RenderD3DSubmissionLights.h"
#include "engine/system/sysinterface.h"
#include "engine/drawing/packedcolor.h"
#include "engine/drawing/prims.h"
#include "engine/drawing/renderbase.h"
#include "engine/drawing/shadowlist.h"
#include "engine/drawing/zbonemodifybase.h"
#include "engine/drawing/zprimcontrolbase.h"
#include "engine/enginedata/ListUser.h"
#include "engine/enginedata/enginedatabase.h"
#include "engine/geomsbase/zlight.h"
#include "engine/geomsextend/zctrliklnkobj.h"
#include "engine/geomsextend/zlnkobj.h"
#include "engine/zstdlib/consolecommand.h"
#include "engine/zstdlib/reftab.h"
#include "engine/zstdlib/zanimfile.h"
#include "engine/zstdlib/zbasegeom.h"
#include "engine/zstdlib/zmath.h"
#include "engine/drawing/zbone_inline.h"
#include <new>
#include <stdlib.h>
#include <string.h>
#include "engine/geomsextend/zplayer.h"

#pragma pack(push, 1)
class ZRenderD3DGammaCommand : public CConsoleCommand
{
public:
    ZRenderD3DGammaCommand(char* name, char* help, ZRenderD3DWindowState* owner)
        : CConsoleCommand(name, help), m_owner(owner) {}

    virtual void Execute(char* value)
    {
        if (value)
        {
            float gamma = (float)atof(value);
            m_owner->SetGamma(gamma);
        }
        else
            m_owner->GetGamma();
    }

private:
    ZRenderD3DWindowState* m_owner;
};
#pragma pack(pop)

float g_renderFog = 1.0f;
float g_showDrawModes = 0.0f;

ZRenderD3DWindowState::ZRenderD3DWindowState(HINSTANCE__* context, HWND__* parent)
    : ZRender(context, parent)
{
    m_window = 0;
    m_parent = parent;
    m_context = context;
    m_value = 0;
    m_renderFlags = 0;
    m_disabledFeatures = 0;
    m_cameraDisabledFeatures = 0;
    m_backupPixels = 0;
    m_backupScratch = 0;
    m_textureStages = 0;
    m_inputBlocked = false;
    m_markClipEdges = false;
    m_buttonQuery = false;
    m_mouseCaptured = false;
    m_submissionLights = 0;
    m_triangleAdjustment = 0;
    m_boneTriangleAdjustment = 0;
    m_previousMouseScreenX = 0;
    m_previousMouseScreenY = 0;
    m_timerColors[0] = 0x80ff0000;
    m_timerColors[1] = 0x8000ff00;
    m_timerColors[2] = 0x800000ff;
    m_timerColors[3] = 0x80ffff00;
    m_timerColors[4] = 0x8000ffff;
    m_timerColors[5] = 0x80ff00ff;
    m_self = this;
    m_gammaCommand = new ZRenderD3DGammaCommand("r_gamma", "Adjust the gamma ramp for the screen", this);
    g_pSysInterface->RegisterCommand(m_gammaCommand);
    m_fogCommand = new CConsoleCommandVar("r_fog", "When cleared, fog is not drawn", &g_renderFog);
    g_pSysInterface->RegisterCommand(m_fogCommand);
    m_showDrawModesCommand = new CConsoleCommandVar("r_show_draw_modes", "shows all draw modes used on screen", &g_showDrawModes);
    g_pSysInterface->RegisterCommand(m_showDrawModesCommand);
    m_drawModes = new REFTAB(32, 0);
}

ZRenderD3DWindowState::~ZRenderD3DWindowState()
{
    if (g_pSysInterface)
        g_pSysInterface->UnregisterCommand(m_fogCommand);
    delete m_fogCommand;
    if (g_pSysInterface)
        g_pSysInterface->UnregisterCommand(m_gammaCommand);
    delete m_gammaCommand;
    if (g_pSysInterface)
        g_pSysInterface->UnregisterCommand(m_showDrawModesCommand);
    delete m_showDrawModesCommand;
    delete m_drawModes;
}

void ZRenderD3DWindowState::AllocateDrawBuffers()
{
    ZRender::AllocateDrawBuffers();
    m_submissionLights = new ZRenderD3DSubmissionLights[128];
}

void ZRenderD3DWindowState::FreeDrawBuffers()
{
    ZRender::FreeDrawBuffers();
    if (m_submissionLights)
    {
        delete[] m_submissionLights;
        m_submissionLights = 0;
    }
}

void ZRenderD3DWindowState::UpdateCamera(ZCAMERA* camera)
{
    ZRender::UpdateCamera(camera);
    if (m_parent)
    {
        float orientation[9];
        float position[3];
        camera->m_pBaseGeom->GetMatPos(orientation, position);
        NotifyEditor(orientation, position, camera->m_projection);
    }
}

void ZRenderD3DWindowState::Update()
{
    m_triangleAdjustment = 0;
    m_boneTriangleAdjustment = 0;
    ZRender::Update();
}

void ZRenderD3DWindowState::BeginCamera(const ZCAMERA* camera, unsigned int mode)
{
    m_sceneMode = mode;
    ZRender::BeginCamera(camera, mode);
}

void ZRenderD3DWindowState::EndCamera()
{
    ZRender::EndCamera();
}

static inline SPrimStrips* FrameAt(unsigned char* base, unsigned int handle)
{
    return reinterpret_cast<SPrimStrips*>(base + handle);
}

bool ZRenderD3DWindowState::AttachPrim(ZBaseGeom* geometry, unsigned int handle)
{
    unsigned char* base = g_pSysInterface->m_renderer->m_primBuffer;
    SPrimStrips* record = FrameAt(base, handle);
    unsigned int head = geometry->Prim();
    unsigned int item = geometry->Prim();
    unsigned int length = 0;
    for (; item; item = FrameAt(base, item)->lNextPrim)
        ++length;
    record->lNextPrim = head;
    record->lSubPrimNr = static_cast<unsigned short>(length);
    geometry->SetPrim(handle);
    SPrimStrips* old = FrameAt(base, head);
    record->lTempHeader = old->lTempHeader;
    record->lColiId = old->lColiId;
    record->lColiBits = old->lColiBits;
    return true;
}

bool ZRenderD3DWindowState::DetachPrim(ZBaseGeom* geometry, unsigned int handle)
{
    SPrimStrips* previous = 0;
    for (unsigned int item = geometry->Prim(); item; )
    {
        SPrimStrips* record = FrameAt(g_pSysInterface->m_renderer->m_primBuffer, item);
        if (item == handle)
        {
            if (previous)
            {
                for (unsigned int prefix = geometry->Prim(); prefix != handle; )
                {
                    SPrimStrips* before = FrameAt(g_pSysInterface->m_renderer->m_primBuffer, prefix);
                    --before->lSubPrimNr;
                    prefix = before->lNextPrim;
                }
                previous->lNextPrim = record->lNextPrim;
                if (geometry->DrawId())
                    ChangePrim(geometry, geometry->Prim());
            }
            else
                geometry->SetPrim(record->lNextPrim);
            FrameAt(g_pSysInterface->m_renderer->m_primBuffer, handle)->lNextPrim = 0;
            return true;
        }
        previous = record;
        item = record->lNextPrim;
    }
    return false;
}

static inline void SetCameraProjection(ZRenderD3DWindowState* state, const ZCAMERA* camera, float farZ)
{
    float inverseAspect = 1.0f / state->ScreenAspectXY();
    float cameraAspect = camera->GetViewAspect();
    float scale = state->PixelAspectXY();
    SetPerspective(state, camera, farZ, inverseAspect, scale, cameraAspect);
}

void ZRenderD3DWindowState::FlushPrimsWithTypeStrip(SDrawOrderList* group)
{
    const ZCAMERA* camera = m_sceneCamera;
    SetCameraProjection(this, camera, camera->m_viewDistance * 1000.0f);
    FlushPrimsStrip(group);
    SetCameraProjection(this, camera, camera->m_viewDistance);
}

static inline void AddToBucket(SDrawTypeList*& buffers, SDrawOrderList* group,
    unsigned int bucket, SDrawOrderEntryData* submission, SPrims* record, unsigned int shadowMask)
{
    if (group->lNumDrawOrders < bucket + 1)
        group->lNumDrawOrders = bucket + 1;
    SDrawOrderEntry* entry = &buffers->EntryBuffer[buffers->lNumPrims++];
    REH2_PUSH_BUCKET(group, bucket, entry, submission, record);
    entry->shadowMask = shadowMask;
}

void ZRenderD3DWindowState::UpdateLightForBones(SDrawOrderList* group)
{
    for (unsigned int i = 0; i != group->lNumData; ++i)
    {
        SDrawOrderEntryData* submission = group->pDataBuffer[i];
        if (submission->lDrawId && submission->uListID)
        {
            ZBaseGeom* geom = m_cache->GetDrawEntry(submission->lDrawId)->m_pBaseGeom;
            CheckDrawLights(geom);
        }
    }
}

// Both sorting paths clear the registration once per submission.
static inline void TakeShadowMask(ZDrawEntry* registration, unsigned int& mask)
{
    mask = registration->shadowMask;
    registration->shadowMask = 0;
}

void ZRenderD3DWindowState::SortByTexture(SDrawOrderList* group)
{
    if (group == &m_activeDrawLists->PrimType[SPrimHeader::Bones])
    {
        PrepareIndexedGroup(group);
        return;
    }
    SDrawOrderEntryData** data = group->pDataBuffer;
    unsigned int count = group->lNumData;
    for (unsigned int i = 0; i < count; ++i)
    {
        ++m_submissionCount;
        SDrawOrderEntryData* submission = data[i];
        unsigned int lodMask = 1;
        unsigned int shadowMask = 0;
        if (submission->lDrawId)
        {
            ZDrawEntry* registration = m_cache->GetDrawEntry(submission->lDrawId);
            lodMask = MeshLOD::Mask(registration->m_lLODLevel);
            TakeShadowMask(registration, shadowMask);
        }
        unsigned int handle = submission->lMainPrim;
        while (handle)
        {
            unsigned char* base = g_pSysInterface->m_renderer->m_primBuffer;
            SPrims* record = reinterpret_cast<SPrims*>(base + handle);
            unsigned int bucket = record->lTextureId;
            if (record->lType != SPrimHeader::Strip || (static_cast<SPrimStrips*>(record)->lLODControl & lodMask))
                AddToBucket(m_drawLists, group, bucket, submission, record, shadowMask);
            handle = record->lNextPrim;
            ++m_primitiveCount;
        }
    }
}

void ZRenderD3DWindowState::PrepareIndexedGroup(SDrawOrderList* group)
{
    unsigned char* base = g_pSysInterface->m_renderer->m_primBuffer;
    SDrawOrderEntryData** data = group->pDataBuffer;
    unsigned int count = group->lNumData;
    for (unsigned int i = 0; i < count; ++i)
    {
        ++m_submissionCount;
        SDrawOrderEntryData* submission = data[i];
        if (submission->lDrawId)
        {
            ZDrawEntry* registration = m_cache->GetDrawEntry(submission->lDrawId);
            unsigned int shadowMask;
            TakeShadowMask(registration, shadowMask);
            SPrimStrips* head = reinterpret_cast<SPrimStrips*>(base + submission->lMainPrim);
            const ZRenderD3DPackedWord* list =
                MeshLOD::MeshList(base, head, registration->m_lLODLevel & 0x7fffffff);
            unsigned int size = list++->value;
            for (unsigned int n = 0; n != size; ++n)
            {
                SPrimStrips* record = reinterpret_cast<SPrimStrips*>(base + list++->value);
                AddToBucket(m_drawLists, group, record->lTextureId, submission, record, shadowMask);
            }
            m_primitiveCount += size;
        }
    }
}

const unsigned int* ZRenderD3DWindowState::FilterLightNodes(ZBaseGeom* geometry,
    unsigned int* count, SDrawOrderEntryData* submission)
{
    unsigned int* records;
    CListUser* provider = g_pSysInterface->m_engine->GetListUser();
    if (!provider)
    {
        *count = 0;
        records = 0;
    }
    else
    {
        records = provider->UnfoldList(count, submission->uListID);
        unsigned int outputCount = 0;
        for (unsigned int index = 0; index != *count; ++index)
        {
            ZBaseGeom* entry = CListUser::Member(records[index]);
            if (entry->DrawId() != 0)
            {
                records[outputCount] = records[index];
                ++outputCount;
            }
        }
        *count = outputCount;
        ZBaseGeom* additional = GetBaseGeomEnvironment(geometry, submission);
        if (additional != 0)
        {
            records[*count] = CListUser::MemberWord(additional);
            ++*count;
        }
    }
    return records;
}

void ZRenderD3DWindowState::HandleShadows()
{
    CListUser* lists = g_pSysInterface->m_engine->GetListUser();
    if (!lists)
        return;

    unsigned int count;
    ZLightEntry* lights = m_cache->GetLightBaseGeomsRunData(&count);
    ZShadowListBuild build;
    build.SetDrawBaseGeoms(m_cache);
    build.Init(m_shadowBuffer, sizeof(m_shadowBuffer));
    for (unsigned int i = 0; i < count; ++lights, ++i)
    {
        ZBaseGeom* light = lights->m_pDrawEntry->m_pBaseGeom;
        if (light)
            build.ProcessLight(lists, light);
    }
    build.ProcessEnvironment();
    build.Compile();

    BeginShadows();
    LINKSORTREFTAB* cameras = GetCameraList();
    if (cameras)
    {
        RefRun run;
        cameras->RunInitNxtRef(&run);
        for (unsigned int ref = cameras->RunNxtRef(&run); run.link; ref = cameras->RunNxtRef(&run))
        {
            ZCAMERA* camera = static_cast<ZCAMERA*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
            if (!camera || !camera->m_shadowsEnabled || !camera->IsActive())
                continue;

            ZShadowListUser user;
            user.Init(m_shadowBuffer);
            int sets = user.GetNumSets();
            for (int j = 0; j < sets; ++j)
            {
                ShadowSetHeader* set = user.GetSetHeader();
                ZBaseGeom* source = set->light;
                for (int k = 0; k < set->casterCount; ++k)
                {
                    ShadowCasterHeader* header = user.GetCasterHeader();
                    ZBaseGeom* caster = header->caster;
                    ZBaseGeom** receivers = user.GetReceiverBase(header->receiverCount);
                    AddShadow(camera->m_pBaseGeom, source, caster, receivers, header->receiverCount);
                }
            }
        }
    }
    EndShadows();
}

void ZRenderD3DWindowState::GetRenderOption(int option, int* result)
{
    switch (option)
    {
    case RenderOption::Anisotropy:
        *result = g_pSysInterface->m_renderer->m_anisotropic;
        return;
    case RenderOption::Multisample:
        *result = g_pSysInterface->m_renderer->m_multisample;
        return;
    case RenderOption::EMBM:
        *result = !g_pSysInterface->m_renderer->m_disableEMBM;
        return;
    case RenderOption::Trilinear:
        *result = g_pSysInterface->m_renderer->m_trilinearFiltering;
        return;
    case RenderOption::DXT:
        *result = !g_pSysInterface->m_renderer->m_disableDXT;
        return;
    case RenderOption::LevelOfDetail:
        *result = g_pSysInterface->m_lod;
        return;
    case 4:
    case 5:
    case RenderOption::Gamma:
    default:
        return;
    }
}

void ZRenderD3DWindowState::SetRenderOption(unsigned int command, unsigned int value)
{
    switch (command)
    {
    case RenderOption::Gamma:
        SetGamma(*reinterpret_cast<float*>(value));
        break;
    case RenderOption::LevelOfDetail:
        SetLOD(value);
        break;
    }
}

void ZRenderD3DWindowState::SetGamma(float gamma)
{
    g_pSysInterface->m_renderer->m_gammaValue = gamma;
}

float ZRenderD3DWindowState::GetGamma()
{
    return g_pSysInterface->m_renderer->m_gammaValue;
}

bool ZRenderD3DWindowState::SetFogEnabled(bool enabled)
{
    bool previous = g_renderFog != 0.0f;
    g_renderFog = enabled;
    return previous;
}

bool ZRenderD3DWindowState::BeginScene()
{
    if (g_pSysInterface->m_shadowDetail)
    {
        HandleShadows();
    }
    return true;
}

// Earlier Windows builds use these between the draw-mode command and
// primitive counter in PlotStatCounters. Retail keeps the same distance
// between those two references. The intervening names and types remain
// provisional because the selection code is absent from the retail DLL.
static int selectionState = 0;
static unsigned int selectedBit = 0;
static bool multiSelect = false;

static float primitiveTotal = 0.0f;
static float millionsPerSecond = 0.0f;

void ZRenderD3DWindowState::PlotStatCounters(int /*row*/)
{
    m_triangles -= m_triangleAdjustment;
    m_boneTriangles -= m_boneTriangleAdjustment;
    static TIMETYPE lastTime;
    TIMETYPE now = g_pSysInterface->m_actTime;
    primitiveTotal += m_triangles + m_boneTriangles;
    if (lastTime.secs + REH2_TICKS_PER_SECOND < now.secs)
    {
        millionsPerSecond = primitiveTotal / FrameDifference(now, lastTime) * 0.000001f;
        primitiveTotal = 0.0f;
        lastTime.secs = now.secs;
    }
    // This build still queries the column count but draws no counters.
    GetTextSizeX();
}

static inline void SetOmni(ZRenderD3DObjectLight* light, SPrimLightOmni* record, const float& scale)
{
    float multiplier = record->fMultiplier * scale * (1.0f / 255.0f);
    LightRGB(light->color, record->lDiffuseColor, multiplier);
    light->nearRange = record->fNearRange;
    light->nearSquared = record->fNearRange * record->fNearRange;
    light->farRange = record->fFarRange;
    light->farSquared = record->fFarRange * record->fFarRange;
    light->inverseRange = record->InverseRange();
}

static inline void SetSpot(ZRenderD3DObjectLight* light, SPrimLightSpot* record, const float& scale)
{
    SetOmni(light, record, scale);
    light->outerCos = record->fCosFallOff;
    light->innerCos = record->fCosHotSpot;
    light->outerAngle = record->fFallOff;
    light->inverseCosRange = record->fLConst1;
}

unsigned int ZRenderD3DWindowState::PrepareObjectLights(ZRenderD3DObjectLight* output, SDrawOrderEntryData* submission)
{
    ZDrawEntry* draw = m_cache->GetDrawEntry(submission->lDrawId);
    unsigned char* base = g_pSysInterface->m_renderer->m_primBuffer;
    unsigned int count;
    const unsigned int* candidates = FilterLightNodes(draw->m_pBaseGeom, &count, submission);
    unsigned int total = count;
    count = 0;
    for (unsigned int i = 0; i < total; ++i)
    {
        ZBaseGeom* node = CListUser::Member(candidates[total - i - 1]);
        if (!node->DrawId() || (node->Control() & BaseGeomControl::InactiveOrInvisible))
            continue;

        ZLightEntry* entry = m_cache->GetDrawEntry(node->DrawId())->light;
        SPrimLight* record = reinterpret_cast<SPrimLight*>(base + node->Prim());
        ZRenderD3DObjectLight* light = &output[count];
        vsub(light->position, entry->m_vPosition, submission->p);
        vmtmul(light->position, submission->m);
        mmtmul(light->matrix, entry->m_mMatrix, submission->m);
        light->type = record->lLightType;
        light->control = static_cast<ZLIGHT*>(node->m_pExtraGeom)->LightCon();
        switch (record->lLightType)
        {
        case SPrimLight::Omni:
            SetOmni(light, static_cast<SPrimLightOmni*>(record), m_lightMultiplier);
            break;
        case SPrimLight::Spot:
            SetSpot(light, static_cast<SPrimLightSpot*>(record), m_lightMultiplier);
            break;
        case SPrimLight::Directional:
        {
            SPrimLightDirectional* directional = static_cast<SPrimLightDirectional*>(record);
            float front[3], back[3];
            float multiplier = record->fMultiplier * m_lightMultiplier * (1.0f / 255.0f);
            LightRGB(front, directional->lDiffuseColor, multiplier);
            LightRGB(back, directional->lDiffuseColorBack, multiplier);
            vcpy(light->color, back);
            vsub(light->difference, front, back);
            break;
        }
        case SPrimLight::SpotSquare:
        {
            SPrimLightSpotSquare* square = static_cast<SPrimLightSpotSquare*>(record);
            SetSpot(light, square, m_lightMultiplier);
            light->scaleX = 1.0f / float(tan(atan(tan(square->fFallOff) * fast_sqr(square->fAspect))));
            light->scaleY = light->scaleX * square->fAspect;
            light->limit = (1.0f / float(tan(square->fFallOff))) * tan(square->fHotSpot);
            light->inverseLimit = 1.0 / (1.0f - light->limit);
            break;
        }
        }
        if (++count == ZRenderD3DObjectLight::MaxLights)
            break;
    }
    return count;
}

void ZRenderD3DWindowState::UpdateBoneModifiers(SDrawOrderList* group)
{
    if (!group->lNumData)
        return;

    // Decode the local poses before composing parent transforms.
    ZBoneModifyBase::ZActiveBone active[ZBoneModifyBase::MaxBones];
    memset(active, 0, sizeof(active));
    unsigned int i;
    for (i = 0; i != group->lNumData; ++i)
    {
        SDrawOrderEntryData* data = group->pDataBuffer[i];
        if (data->lDrawId)
        {
            ZDrawEntry* entry = m_cache->GetDrawEntry(data->lDrawId);
            if (!entry->m_pBones)
            {
                data->lDrawId = 0;
                continue;
            }
            ZLNKOBJ* owner = static_cast<ZLNKOBJ*>(entry->m_pBaseGeom->m_pExtraGeom);
            ZBoneModifyBase* modifier = data->pBoneModify;
            modifier->SetDepth(data->p[2]);
            ZAnimFileBase* file = owner->GetAnimFile();
            const unsigned char* lookup = g_pSysInterface->m_renderer->m_frame->
                GetBoneIdToIndexLookup(data->lMainPrim);
            ZBlendBone* blend = reinterpret_cast<ZBlendBone*>(entry->m_pBones + modifier->GetBoneCount());
            modifier->GetBonesFrames(file, lookup, blend, active, owner, entry->m_pBones);
            modifier->DepackAnimBones(file, reinterpret_cast<ZBoneQuat*>(entry->m_pBones), blend, active, data->lMainPrim);
            modifier->UpdateLocalIK(reinterpret_cast<ZBoneQuat*>(entry->m_pBones), data->lMainPrim, owner);
        }
    }

    ZRenderD3DSubmissionLights* lights = m_submissionLights;
    for (i = 0; i != group->lNumData; ++i)
    {
        SDrawOrderEntryData* data = group->pDataBuffer[i];
        if (data->lDrawId)
        {
            BuildSubmissionLights(data, lights);
            data->lights = lights++;
            ZBoneModifyBase* modifier = data->pBoneModify;
            if (modifier->DoAnimations())
            {
                ZDrawEntry* entry = m_cache->GetDrawEntry(data->lDrawId);
                const SBoneDefinition* definitions = g_pSysInterface->m_renderer->m_frame->
                    GetBoneDefinitions(data->lMainPrim);
                ZBone* bones = entry->m_pBones;
                // The root already holds a matrix. The other records contain local quaternions.
                ZBone* bone = bones;
                for (unsigned int j = 1; j != modifier->GetBoneCount(); ++j)
                {
                    ++definitions;
                    ++bone;
                    ZBone* parent = &bones[definitions->lPrevBoneNr];
                    quattomat(bone->m_matrix, bone->m_matrix);
                    ApplyBoneParent(bone, parent);
                }
            }
        }
    }

    // Global IK and attachment drawing use the completed poses.
    for (i = 0; i != group->lNumData; ++i)
    {
        SDrawOrderEntryData* data = group->pDataBuffer[i];
        if (data->lDrawId)
        {
            ZDrawEntry* entry = m_cache->GetDrawEntry(data->lDrawId);
            ZBoneModifyBase* modifier = data->pBoneModify;
            ZLNKOBJ* owner = static_cast<ZLNKOBJ*>(entry->m_pBaseGeom->m_pExtraGeom);
            modifier->UpdateGlobalIK(entry->m_pBones, data->lMainPrim, owner);
            modifier->DrawAttachedGeoms(owner, this, m_sceneCamera, entry->m_pBones,
                data->m, data->p, data->lMainPrim, data->lights);
        }
    }
}

static inline void AppendLight(SPrimLight** records, ZBaseGeom** nodes,
    unsigned int* count, SPrimLight* record, ZBaseGeom* node)
{
    nodes[*count] = node;
    records[*count] = record;
    ++*count;
}

void ZRenderD3DWindowState::CollectLightRecords(SDrawOrderEntryData* submission,
    SPrimLight** records, ZBaseGeom** nodes, unsigned int* count)
{
    *count = 0;
    unsigned char* base = g_pSysInterface->m_renderer->m_primBuffer;
    ZDrawEntry* registration = m_cache->GetDrawEntry(static_cast<unsigned short>(submission->lDrawId));
    unsigned int nodeCount;
    const unsigned int* candidates = FilterLightNodes(
        registration->m_pBaseGeom, &nodeCount, submission);
    for (unsigned int i = 0; i != nodeCount; ++i)
    {
        ZBaseGeom* node = CListUser::Member(candidates[i]);
        if (node->Control() & BaseGeomControl::InactiveOrInvisible)
            continue;
        SPrimLight* record = reinterpret_cast<SPrimLight*>(
            base + node->Prim());
        if (record->fMultiplier <= 0.0f)
            continue;
        switch (record->lLightType)
        {
        case SPrimLight::Spot: AppendLight(records, nodes, count, record, node); break;
        case SPrimLight::Omni: AppendLight(records, nodes, count, record, node); break;
        case SPrimLight::SpotSquare: AppendLight(records, nodes, count, record, node); break;
        case SPrimLight::Directional: AppendLight(records, nodes, count, record, node); break;
        }
        if (*count == ZRenderD3DSubmissionLights::MaxRecords)
            break;
    }
}

static inline void SetLightVector(float* dest, float x, float y, float z, float w)
{
    dest[0] = x;
    dest[1] = y;
    dest[2] = z;
    dest[3] = w;
}

void ZRenderD3DWindowState::BuildSubmissionLights(SDrawOrderEntryData* submission,
    ZRenderD3DSubmissionLights* output)
{
    if (m_cutSequenceCount)
    {
        CollectLightRecords(submission, output->records, output->nodes, &output->count);
        return;
    }
    unsigned char* base = g_pSysInterface->m_renderer->m_primBuffer;
    float* direction0 = output->slots[0].direction;
    float* direction1 = output->slots[1].direction;
    float* direction2 = output->slots[2].direction;
    float* environment = output->slots[ZRenderD3DSubmissionLights::EnvironmentSlot].direction;
    float* color0 = output->slots[0].color;
    float* color1 = output->slots[1].color;
    float* color2 = output->slots[2].color;
    float* front = output->slots[ZRenderD3DSubmissionLights::EnvironmentSlot].color;
    float* back = output->back;

    SetLightVector(direction0, 0.0f, 0.0f, 1.0f, 0.0f);
    SetLightVector(direction1, 0.0f, 0.0f, 1.0f, 0.0f);
    SetLightVector(direction2, 0.0f, 0.0f, 1.0f, 0.0f);
    SetLightVector(environment, 0.0f, 0.0f, 1.0f, 0.0f);
    SetLightVector(color0, 0.0f, 0.0f, 0.0f, 1.0f);
    SetLightVector(color1, 0.0f, 0.0f, 0.0f, 1.0f);
    SetLightVector(color2, 0.0f, 0.0f, 0.0f, 1.0f);
    SetLightVector(front, 0.0f, 0.0f, 0.0f, 1.0f);
    SetLightVector(back, 0.0f, 0.0f, 0.0f, 1.0f);

    ZDrawEntry* draw = m_cache->GetDrawEntry(submission->lDrawId);
    unsigned int count;
    const unsigned int* nodes = FilterLightNodes(draw->m_pBaseGeom, &count, submission);
    float best0 = 0.0f, best1 = 0.0f, best2 = 0.0f;
    GetBaseGeomEnvironment(environment, front, back, draw->m_pBaseGeom, submission);
    m_sceneCamera->GetLocalVect(environment);
    vsub(front, back);

    for (unsigned int i = 0; i != count; ++i)
    {
        ZBaseGeom* node = CListUser::Member(nodes[i]);
        if (node->Control() & BaseGeomControl::InactiveOrInvisible)
            continue;
        SPrimLight* record = reinterpret_cast<SPrimLight*>(base + node->Prim());
        if (record->lLightType == SPrimLight::Directional)
            continue;
        float delta[3], color[3], intensity;
        vset(delta, 0.0f, 0.0f, 0.0f);
        unsigned short id = node->DrawId();
        vcpy(delta, m_cache->GetDrawEntry(id)->light->m_vPosition);
        if (record->lLightType == SPrimLight::Omni)
        {
            SPrimLightOmni* light = static_cast<SPrimLightOmni*>(record);
            float center[3];
            vsub(delta, submission->p);
            vmmul(center, submission->c, submission->m);
            vsub(delta, center);
            float distance = vlen(delta);
            if (distance < light->fFarRange)
            {
                if (distance > light->fNearRange)
                    intensity = light->Attenuation(distance);
                else
                    intensity = 1.0f;
                vscalar(delta, 1.0f / distance);
                LightRGB(color, light->lDiffuseColor, 1.0f);
                vscalar(color, light->fMultiplier * (1.0f / 256.0f));
            }
            else
                continue;
        }
        else if (record->lLightType == SPrimLight::Spot || record->lLightType == SPrimLight::SpotSquare)
        {
            SPrimLightSpot* light = static_cast<SPrimLightSpot*>(record);
            float axis[3];
            id = node->DrawId();
            vneg(axis, m_cache->GetDrawEntry(id)->light->m_mMatrix);
            float center[3];
            vsub(delta, submission->p);
            vmmul(center, submission->c, submission->m);
            vsub(delta, center);
            float distance = vlen(delta);
            vscalar(delta, 1.0f / distance);
            float inverse = light->InverseCosRange();
            float offset = light->fFarRange * light->fInverseFarMinusNear;
            float slope = -light->fInverseFarMinusNear;
            intensity = slope * distance + offset;
            float outer = -light->fCosFallOff * inverse;
            float angular = vdot(axis, delta) * inverse + outer;
            if (intensity < 0.0f)
                intensity = 0.0f;
            else if (intensity > 1.0f)
                intensity = 1.0f;
            if (angular < 0.0f)
                angular = 0.0f;
            else if (angular > 1.0f)
                angular = 1.0f;
            intensity *= angular;
            LightRGB(color, light->lDiffuseColor, 1.0f);
            vscalar(color, light->fMultiplier * (1.0f / 256.0f));
        }
        else
            continue;

        if (intensity > 1.0f / 8192.0f)
        {
            if (best0 < intensity && best1 >= best0)
            {
                best0 = intensity;
                vscalar(color0, color, intensity * m_lightMultiplier);
                vcpy(direction0, delta);
            }
            else if (best1 < intensity && best2 >= best1)
            {
                best1 = intensity;
                vscalar(color1, color, intensity * m_lightMultiplier);
                vcpy(direction1, delta);
            }
            else if (best2 < intensity)
            {
                best2 = intensity;
                vscalar(color2, color, intensity * m_lightMultiplier);
                vcpy(direction2, delta);
            }
        }
    }

    if (draw->m_pBaseGeom->IsDerivedFrom(ZPlayer::TypeID))
    {
        ZCTRLIKLNKOBJ* owner = static_cast<ZCTRLIKLNKOBJ*>(draw->m_pBaseGeom->m_pExtraGeom);
        float brightest = (color0[0] + color0[1] + color0[2]);
        float value = (color1[0] + color1[1] + color1[2]);
        if (value > brightest)
            brightest = value;
        value = (color2[0] + color2[1] + color2[2]);
        if (value > brightest)
            brightest = value;
        // Preserve the single-precision evaluation order of the environment terms.
        value = front[0];
        value += front[1] + front[2];
        if (value > brightest)
            brightest = value;
        brightest += back[1] + back[2];
        owner->SetLightReceived((back[0] + brightest) * (1.0f / 3.0f));
    }
}

#include "engine/drawing/renderwin_default.inl"
