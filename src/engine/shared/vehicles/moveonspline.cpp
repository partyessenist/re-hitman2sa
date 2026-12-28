#define REH2_SOURCE_FILE "Z:\\code\\engine\\shared\\vehicles\\moveonspline.cpp"

#include "engine/geomsbase/exgeomflags.h"
#include "engine/geomsbase/cameracommand.h"
#include "engine/geomsbase/eventtype.h"
#include "engine/shared/vehicles/moveonspline.h"
#include "engine/shared/moveutils/movealongpath.h"
#include "engine/enginedata/enginedatabase.h"
#include "engine/enginedata/savegame.h"
#include "engine/enginedata/loadgame.h"
#include "engine/audio/soundset_inline.h"
#include "engine/eventsbase/visibilitymessages.h"
#include "engine/geomsbase/zlist_inline.h"
#include "engine/geomsbase/zroom.h"
#include "engine/geomsbase/zshape.h"
#include "engine/geomsbase/soundstop_inline.h"
#include "engine/geomsextend/zctrliklnkobj.h"
#include "engine/geomsextend/zitem.h"
#include "engine/system/module_debug.h"
#include "engine/system/sysinterface.h"
#include "engine/zstdlib/dblk.h"
#include "engine/zstdlib/reftab.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zmath_inline.h"
#include "engine/geomsbase/geomorigin.h"
#include "engine/zstdlib/zrunmatposanim_inline.h"
#include "engine/zstdlib/zstring.h"
#include "engine/geomsbase/zstdobj.h"
#include "engine/shared/vehicles/vehicleangles.h"

__declspec(dllexport) ZGEOMCLASSINFO ZMoveOnSpline_ClassInfo("ZMoveOnSpline", sizeof(ZMoveOnSpline), "ZGROUP",
    ZMoveOnSpline::TypeID, 0, 0, ZGEOMAllocator<ZMoveOnSpline>::AllocOne);

ZMoveOnSpline::ZMoveOnSpline(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZGROUP(info, name, base)
{
    lastRenderPass = 0;
    pathRef = 0;
    listRef = 0;
    trackRef = 0;
    preReachDistance = 1000.0f;
    reachedSent = true;
    preReachedSent = true;
    mode = 1;
    msgReachedDest = REH2_REGISTER_MESSAGE("MsgReachedDest", 36);
    msgPreReachedDest = REH2_REGISTER_MESSAGE("MsgPreReachedDest", 37);
    msgProjectileHit = REH2_REGISTER_MESSAGE("ProjectileHit", 38);
    msgObjectVisible = REH2_REGISTER_MESSAGE("ObjectVisible", 39);
    msgObjectNotVisible = REH2_REGISTER_MESSAGE("ObjectNotVisible", 40);
    msgAnimDone = REH2_REGISTER_MESSAGE("MOS_AnimDone", 41);
    soundSet = 0;
    bodyRef = 0;
    moveSoundRef = 0;
    moveSound = 0;
    moveSoundParam = 0.0f;
    rollingSound = 0;
    rollingSoundParam = 0.0f;
    cutSeq = 0;
    geom = 0;
    cutSeqTime = -1.0f;
    animGeom = 0;
    path = new CMoveAlongPath;
    exitRefs = new REFTAB32;
    deploymentRefs = new REFTAB(32, 4);
}

bool ZMoveOnSpline::Save(ZSaveGame* game)
{
    if (!ZGROUP::Save(game))
        return false;
    path->Save(game);
    *game << moveParam;
    game->Add(&mode, sizeof(mode));
    *game << preReachDistance;
    *game << reachedSent;
    *game << preReachedSent;
    *game << pathRef;
    *game << trackRef;
    *game << listRef;
    *game << bodyRef;
    *game << *exitRefs;
    *game << *deploymentRefs;
    *game << soundSet;
    animation.Save(game);
    *game << animGeom;
    *game << animPos;
    *game << animMat;
    *game << animStart;
    *game << animEnd;
    *game << unknown_13f;
    *game << unknown_143;
    *game << matrix;
    *game << cutSeq;
    *game << geom;
    *game << cutSeqTime;
    *game << moveWave;
    *game << moveSoundRef;
    *game << rollingWave;
    *game << rollingSoundRef;
    *game << moveSound;
    *game << moveSoundParam;
    *game << rollingSound;
    *game << rollingSoundParam;
    *game << lastRenderPass;
    return true;
}

bool ZMoveOnSpline::Load(ZLoadGame* game)
{
    if (!ZGROUP::Load(game))
        return false;
    path->Load(game);
    *game >> moveParam;
    game->Get(&mode, sizeof(mode));
    *game >> preReachDistance;
    *game >> reachedSent;
    *game >> preReachedSent;
    *game >> pathRef;
    *game >> trackRef;
    *game >> listRef;
    *game >> bodyRef;
    *game >> *exitRefs;
    *game >> *deploymentRefs;
    *game >> soundSet;
    animation.Load(game);
    *game >> animGeom;
    *game >> animPos;
    *game >> animMat;
    *game >> animStart;
    *game >> animEnd;
    *game >> unknown_13f;
    *game >> unknown_143;
    *game >> matrix;
    *game >> cutSeq;
    *game >> geom;
    *game >> cutSeqTime;
    *game >> moveWave;
    *game >> moveSoundRef;
    *game >> rollingWave;
    *game >> rollingSoundRef;
    *game >> moveSound;
    *game >> moveSoundParam;
    *game >> rollingSound;
    *game >> rollingSoundParam;
    *game >> lastRenderPass;
    return true;
}

void ZMoveOnSpline::Load2()
{
    ZGROUP::Load2();
}

ZMoveOnSpline::~ZMoveOnSpline()
{
    delete path;
    delete exitRefs;
    delete deploymentRefs;
}

void ZMoveOnSpline::CopyDataBlock(DBLK* block)
{
    ZGROUP::CopyDataBlock(block);
    block->Get(&pathRef, 1);
    block->Get(&listRef, 1);
    if (block->GetType() == DataTag::SndRef)
        block->Get(&soundSet, 1);
    else
        soundSet = 0;
    block->NextBlock();
}

bool ZMoveOnSpline::DynamicGroupOnScreen()
{
    if (lastRenderPass + 1 != g_pSysInterface->m_renderPasses && path->Initialized())
    {
        OnCameraEnter();
        lastRenderPass = g_pSysInterface->m_renderPasses;
        return true;
    }
    lastRenderPass = g_pSysInterface->m_renderPasses;
    return false;
}

void ZMoveOnSpline::ClassInit()
{
    CallEvents(EventType::Init, 0, 0, 0);
    ZGROUP::ClassInit();
    SetPath(pathRef, 0.0f);
    if (g_pSysInterface->m_sound)
    {
        moveWave = FindSoundSetMember(soundSet, "*Running*");
        rollingWave = FindSoundSetMember(soundSet, "*Rolling*");
    }
    for (ZBaseGeom* geom = m_first; geom; geom = geom->Next)
    {
        if (!striwcmp(geom->Name(), "*Body*") && geom->m_pExtraGeom->IsDerivedFrom(ZSTDOBJ::TypeID))
            bodyRef = g_pSysInterface->m_engine->GeomPtrToRef(geom);
        if (!striwcmp(geom->Name(), "Exit_Box_*"))
        {
            geom->Name();
            geom->Hide(true);
            exitRefs->Add(g_pSysInterface->m_engine->GeomPtrToRef(geom));
        }
        if (!striwcmp(geom->Name(), "Ground_Box_*"))
        {
            geom->Name();
            geom->Hide(true);
            unsigned int* entry = deploymentRefs->Add(g_pSysInterface->m_engine->GeomPtrToRef(geom));
            // Add returns the payload. Windows writes one word beyond it here.
            entry[1] = 0;
        }
    }
    CameraMessages(true);
}

void ZMoveOnSpline::ClassInit2()
{
    ZGROUP::ClassInit2();
    EnableClassCall(EventType::FrameUpdate, 0);
    RegisterWithVisionSystem();
}

void ZMoveOnSpline::RegisterWithVisionSystem()
{
    ZLIST* track = FindNamedList("TrackLinkObjects");
    trackRef = g_pSysInterface->m_engine->GeomPtrToRef(track);
    unsigned short add = REH2_REGISTER_MESSAGE("Msg_SeerObjectAdd", 295);
    unsigned short set = REH2_REGISTER_MESSAGE("Msg_SetVisOffset", 296);
    ZLIST* list = static_cast<ZLIST*>(g_pSysInterface->m_engine->GeomRefToPtr(listRef));
    float size[3];
    m_pBaseGeom->GetSize(size);
    size[0] = 0.0f;
    size[1] += 100.0f;
    size[2] = 0.0f;
    if (list)
    {
        unsigned int self = g_pSysInterface->m_engine->GeomPtrToRef(this);
        if (list->m_refs)
        {
            RefRun it;
            list->m_refs->RunInitNxtRef(&it);
            for (unsigned int object = list->m_refs->RunNxtRef(&it); it._RunPtr;
                 object = list->m_refs->RunNxtRef(&it))
            {
                VisibilityPair pair;
                pair.seer = self;
                pair.object = object;
                SendCommand(track, add, &pair);
                VisibilityOffset offset;
                offset.seer = self;
                vcpy(offset.offset, size);
                SendCommand(track, set, &offset);
            }
        }
    }
}

int ZMoveOnSpline::ClassCommand(unsigned short command, void* data)
{
    if (command == CameraCommand::Enter)
        ModuleDebugBreak();
    return ZGROUP::ClassCommand(command, data);
}

void ZMoveOnSpline::OnCameraEnter()
{
}

void ZMoveOnSpline::ClassFrameUpdate()
{
    ZGROUP::ClassFrameUpdate();
    if (path->Initialized())
    {
        path->FrameUpdate();
        SendSplineDone();
        UpdateMoveSound();
        UpdateCutSeq();
        SplineUpdate();
        AnimUpdate();
    }
}

void ZMoveOnSpline::SetPath(unsigned int ref, float value)
{
    path->SetPath(ref, value);
}

void ZMoveOnSpline::SetNextPath(unsigned int ref, float value)
{
    path->SetNextPath(ref, value);
}

void ZMoveOnSpline::SetMoveParams(float speed, float accel, float decel, float param)
{
    path->SetMoveParams(speed, accel, decel);
    moveParam = param;
}

void ZMoveOnSpline::InitSplineVal(float value)
{
    path->InitSplineVal(value);
}

void ZMoveOnSpline::Hide(bool hide)
{
    ZGROUP::Hide(hide);
}

float ZMoveOnSpline::PathLen()
{
    return path->PathLength();
}

unsigned int ZMoveOnSpline::GetRefToPath()
{
    return g_pSysInterface->m_engine->GeomPtrToRef(path->GetPath());
}

int ZMoveOnSpline::PlaySound(int wave)
{
    if (g_pSysInterface->m_sound)
    {
        float matrix[9];
        m_pBaseGeom->GetMat(matrix);
        int ref = AddSound3d(matrix + 2, m_pBaseGeom->Cen(), wave, 0, 0, 0);
        ZSoundObject* sound = REH2_RESOLVE_SOUND(ref);
        if (sound)
            sound->AddNotifyTarget(g_pSysInterface->m_engine->GeomPtrToRef(this));
        return ref;
    }
    return 0;
}

void ZMoveOnSpline::StopSound(int ref)
{
    if (ref)
        DeleteSoundObject(ref);
}

void ZMoveOnSpline::SendSplineDone()
{
    if (!preReachedSent && path->DistToDest() <= preReachDistance)
    {
        preReachedSent = true;
        SendCommand(this, msgPreReachedDest, 0);
    }
    if (!reachedSent && path->DistToDest() <= 1.0f / 8192.0f)
    {
        reachedSent = true;
        SendCommand(this, msgReachedDest, 0);
    }
}

void ZMoveOnSpline::MoveToSplineVal(float value, bool stop)
{
    path->MoveToSplineVal(value, stop);
    reachedSent = false;
    preReachedSent = false;
}

float ZMoveOnSpline::FindSplineVal(unsigned int ref, float range)
{
    return path->FindSplineVal(ref, range);
}

float ZMoveOnSpline::GetSplineVal()
{
    return path->GetSplineVal();
}

float ZMoveOnSpline::OffsetSplineVal(float offset)
{
    return path->OffsetSplineVal(offset);
}

// Retained out of line in the earlier Windows build.
inline void ZMoveOnSpline::GetMat(float (&matrix)[9], float (&direction)[3], float roll, float tilt)
{
    BuildVehicleMatrix(matrix, direction, roll, tilt);
}

void ZMoveOnSpline::GetAimPoint(float* point, ZGEOM* object)
{
    if (object->IsDerivedFrom(ZCTRLIKLNKOBJ::TypeID))
    {
        ZCTRLIKLNKOBJ* actor = static_cast<ZCTRLIKLNKOBJ*>(object);
        float head[3];
        actor->GetIKBonePos(actor->HeadBoneIndex(), head);
        actor->GetRootPoint(head);
        actor->GetIKBonePos(actor->PelvisBoneIndex(), point);
        actor->GetRootPoint(point);
        vadd(point, head);
        vscalar(point, 0.5f);
    }
    else
    {
        OriginInRoot(point, object);
    }
}

void ZMoveOnSpline::GetAimPoint(float* point, unsigned int ref)
{
    ZGEOM* object = g_pSysInterface->m_engine->GeomRefToPtr(ref);
    GetAimPoint(point, object);
}

// SLUS 0x38a560. Inactive is the only control flag tested.
inline bool ZMoveOnSpline::TargetValid(unsigned int ref)
{
    ZGEOM* object = g_pSysInterface->m_engine->GeomRefToPtr(ref);
    if (!object || !object->IsDerivedFrom(ZCTRLIKLNKOBJ::TypeID))
        return false;
    return !static_cast<ZCTRLIKLNKOBJ*>(object)->IsDead() && object->m_pBaseGeom->Active();
}

void ZMoveOnSpline::PlayAnimSegment(const char* name, float start, float end, bool loop, float rate)
{
    animStart = int(start);
    animEnd = int(end);
    animGeom = FindGeom(name, 0);
    if (!animGeom)
    {
        // The null diagnostic evaluates both names before either MYSTR is destroyed.
        (char*)animGeom->CalcTotalName(true), CalcTotalName(true);
    }
    CHUNKFILE* keys = animGeom->GetChunkData(ZRunMatPosAnim::ChunkName);
    if (!keys)
    {
        (char*)animGeom->CalcTotalName(true);
        return;
    }
    vset(animPos, 0.0f, 0.0f, 0.0f);
    mreset(matrix);
    animation.Create(keys, g_pSysInterface->m_frameTime, loop, rate * 25.0f);
    animation.SetFrameStart(animStart);
    animation.SetFrameEnd(animEnd);
    mreset(animMat);
    GetAnimLocalMatPos(animGeom, animMat, animPos);
    M33 matrix;
    V3 position;
    animation.Run(TIMETYPE(0), matrix, position, -1.0f);
    CalcAnimOffset(animMat, animPos, matrix, position);
    MarkMovingObject(this);
}

void ZMoveOnSpline::AnimUpdate()
{
    if (animGeom)
    {
        M33 matrix, result;
        V3 pos;
        float frame = animation.Run(g_pSysInterface->m_frameTime, matrix, pos, -1.0f);
        ApplyAnimRotation(result, matrix, animMat);
        vadd(pos, animPos);
        animGeom->SetMatPos(result, pos);
        if (frame < 0.0f)
        {
            animGeom = 0;
            SendCommand(this, msgAnimDone, 0);
        }
    }
}

void ZMoveOnSpline::Resurrect(float value)
{
    // The test and deletion use distinct members in the Windows build.
    if (cutSeq)
        delete geom;
    cutSeqTime = -1.0f;
    cutSeq = 0;
    float clamped = value;
    if (value < 0.0f)
        clamped = 0.0f;
    else if (value > 1.0f)
        clamped = 1.0f;
    InitSplineVal(clamped);
    MakeActive();
    mode = 1;
}

void ZMoveOnSpline::DieRemove(unsigned int ref, int frames)
{
    float matrix[9], position[3];
    GetRootTM(matrix, position);
    MakeInactive();
    mode = 0;
    ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(ref);
    cutSeq = geom->DuplicateInit(g_pSysInterface->m_engine->m_pRoot, matrix, position,
                                   0, 0, 0, true);
    cutSeq->MakeActive();
    cutSeq->InitAll();
    cutSeqTime = frames / 25.0f;
}

void ZMoveOnSpline::UpdateCutSeq()
{
    if (cutSeq)
    {
        cutSeqTime -= g_pSysInterface->m_frameDelta;
        if (cutSeqTime < 0.0f)
        {
            cutSeqTime = -1.0f;
            delete cutSeq;
            cutSeq = 0;
        }
    }
}

unsigned int ZMoveOnSpline::CreateWeapon(unsigned int ref, ZGROUP* parent)
{
    ZItemTemplate* info = static_cast<ZItemTemplate*>(
        g_pSysInterface->m_engine->GeomRefToPtr(ref));
    ZItem* weapon = info->CreateItem(parent);
    weapon->MakeActive();
    if (!parent)
        parent = this;
    AttachGeom(weapon, false, true);
    weapon->SetItemOwner(g_pSysInterface->m_engine->GeomPtrToRef(this), parent, true);
    weapon->Hide(false);
    return g_pSysInterface->m_engine->GeomPtrToRef(weapon);
}

// Earlier Windows calls the virtual transform twice when firing.
// SLUS instead ends both paths with one ZBaseGeom::SetMatPosSimple.
inline void ZMoveOnSpline::UpdateWeaponFireAndPos(unsigned int ref, const float* target,
                                               const float* matrix, const float* position, bool fire)
{
    if (!ref)
        return;
    ZItemWeapon* weapon = static_cast<ZItemWeapon*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
    if (fire)
    {
        weapon->SetWeaponOperation(WO_FULLAUTO3);
        if (!weapon->GetProjectilesInMagazine())
            weapon->SetProjectilesInMagazine(100);
        if (!weapon->GetBulletInChamber())
        {
            weapon->SetState(IS_EXTRA2, 0);
            weapon->SetState(IS_NORMAL, 0);
        }
        weapon->SetTarget(target);
        weapon->SetState(IS_ACTIVATE, 0);
        weapon->SetMatPos(matrix, position);
    }
    else
        weapon->SetState(IS_NORMAL, 0);
    weapon->SetMatPos(matrix, position);
}

inline int ZMoveOnSpline::StartPathSound(SREF& ref, const unsigned int& wave, float distance)
{
    ref = PlaySound(wave);
    ZSoundObject* sound = REH2_RESOLVE_SOUND(ref);
    if (sound)
        sound->SetMinDistance(distance);
    return ref;
}

int ZMoveOnSpline::StartMoveSound()
{
    return StartPathSound(moveSoundRef, moveWave, 2.0f);
}

int ZMoveOnSpline::StartRollingSound()
{
    return StartPathSound(rollingSoundRef, rollingWave, 1.0f);
}

void ZMoveOnSpline::StopMoveSound()
{
    StopAndClearSound(this, &ZMoveOnSpline::moveSoundRef);
}

void ZMoveOnSpline::StopRollingSound()
{
    StopAndClearSound(this, &ZMoveOnSpline::rollingSoundRef);
}

void ZMoveOnSpline::SetMoveSoundParams(int sound, float param)
{
    moveSound = sound;
    moveSoundParam = param;
}

void ZMoveOnSpline::SetRollingSoundParams(int sound, float param)
{
    rollingSound = sound;
    rollingSoundParam = param;
}

inline void ZMoveOnSpline::UpdatePathPitch(SREF ref, const int& pitch, const float& factor)
{
    if (ref)
    {
        ZSoundObject* sound = REH2_RESOLVE_SOUND(ref);
        if (sound)
            sound->SetPitch(pitch + int(path->GetSpeed() * factor));
    }
}

void ZMoveOnSpline::UpdateMoveSound()
{
    UpdatePathPitch(moveSoundRef, moveSound, moveSoundParam);
    UpdatePathPitch(rollingSoundRef, rollingSound, rollingSoundParam);
}

unsigned int ZMoveOnSpline::GetCurrentSoundSet()
{
    return g_pSysInterface->m_sound ? soundSet : 0;
}

unsigned int ZMoveOnSpline::GetExitRef()
{
    int count = exitRefs->Count();
    if (count > 0)
    {
        int index = g_pSysInterface->Rand(REH2_SOURCE_FILE, 863) % count;
        return exitRefs->GetRefNr(index);
    }
    return 0;
}

unsigned int ZMoveOnSpline::GetDeploymentRef()
{
    struct Deployment
    {
        unsigned int ref;
        float expires;
    };

    deploymentRefs->Count();
    if (deploymentRefs)
    {
        RefRun it;
        deploymentRefs->RunInitNxtRef(&it);
        Deployment* entry;
        while ((entry = reinterpret_cast<Deployment*>(deploymentRefs->RunNxtRefPtr(&it))) != 0)
        {
            if (TIMETYPE::FromSeconds(entry->expires).secs < g_pSysInterface->m_frameTime.secs)
            {
                float& expiry = entry->expires;
                expiry = (g_pSysInterface->m_frameTime + TIMETYPE(20)).secs / 1024.0f;
                return entry->ref;
            }
        }
    }
    return 0;
}
