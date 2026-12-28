#define REH2_SOURCE_FILE "Z:\\code\\engine\\geomsextend\\zactor.cpp"

#include "engine/geomsbase/cameracommand.h"
#include "engine/geomsbase/eventtype.h"
#include "engine/zstdlib/extpolymath.h"
#include "zitem.h"
#include "hitinfo.h"
#include "zactor_hit.h"
#include "ziklnkobj_ground.h"
#include "engine/zstdlib/zbasegeom_inline.h"
#include "zactor.h"
#include "engine/drawing/zbonemodifybase.h"
#include "zpathfinderblocker.h"
#include "engine/system/sysmemnew.h"
#include "zplayer_inline.h"
#include "engine/zstdlib/trigonometry.h"
#include "engine/geomsbase/zgeom_inline.h"
#include "engine/zstdlib/dblk.h"
#include "engine/zstdlib/dbtags.h"
#include "engine/drawing/renderbasedll.h"
#include "engine/drawing/zprimcontrolbase.h"
#include "engine/geomsbase/zroom.h"
#include "engine/geomsbase/zlist_inline.h"
#include "engine/enginedata/savegame.h"
#include "engine/enginedata/loadgame.h"
#include "engine/geomsbase/zgroup.h"
#include "engine/zstdlib/zbasegeom.h"
#include "engine/zstdlib/ccom.h"
#include "engine/zstdlib/reftab.h"
#include "engine/audio/audio.h"
#include "engine/audio/soundevent.h"
#include "engine/geomsbase/zsndobj.h"
#include "engine/pathfinder/enemypathfinder_inline.h"
#include "engine/system/sysinterface.h"
#include "engine/enginedata/enginedatabase.h"
#include "engine/enginedata/packedanim_inline.h"
#include "engine/system/module_debug.h"
#include "engine/zstdlib/zanimfile.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zmath_inline.h"
#include "zlnksound_inline.h"
#include "engine/geomsextend/zlnkobj_inline.h"
#include "engine/geomsextend/zbonemotion.h"
#include "engine/geomsextend/zactor_sound.h"
#include "engine/zstdlib/cchkpntlst.h"
#include "engine/zstdlib/consolecommand.h"
#include <stdlib.h>
#include <string.h>

// SLUS zactor.cpp names the counter. Windows assigns one of eight phases.
static unsigned int g_lActorCounter = 0;

float ZActor::m_fShowPath = 0.0f;
// SLUS places m_fShowVisible between the two console variables.
// The corresponding Windows gap has no known direct reference.
float m_fShowVisible = 0.0f;
float m_fScriptPlot = 0.0f;

__declspec(dllexport) ZGEOMCLASSINFO ZActor_ClassInfo("ZActor", sizeof(ZActor), "ZLNKWHANDS", ZActor::TypeID, 0, 0,
    ZGEOMAllocator<ZActor>::AllocOne);

AnimHeader* ZActor::SMoveType::GetAnimHeader() const
{
    if (!offset)
        return 0;
    return PackedAnim(offset);
}

// SLUS 0x2ed9e0..0x2eda7f. No retained Windows writer is known.
inline void ZActor::SMoveSet::Create(unsigned int set)
{
    id = set;
    memset(moves, 0, sizeof(moves));
}

inline void ZActor::SMoveSet::Remove()
{
}

inline void ZActor::SMoveSet::SetMove(unsigned int type, AnimHeader* anim, unsigned int flags)
{
    SetMove(type, static_cast<unsigned int>(PackedAnimOffset(anim)), flags);
}

inline void ZActor::SMoveSet::SetMove(unsigned int type, unsigned int offset, unsigned int flags)
{
    moves[type].offset = offset;
    moves[type].flags = offset ? flags : 0;
}

const ZActor::SMoveType* ZActor::SMoveSet::GetMove(unsigned int type) const
{
    return moves[type].offset ? &moves[type] : 0;
}

// Separate UpdatePosition state table. Names inferred from transitions.
namespace ActorPath
{
    enum
    {
        ChooseStart, Starting, ChooseForward, FollowingPath, BeginStop, Stopping,
        ChooseFinalTurn, Turning, Finishing, Reversing
    };
}

ZActor::ZActor(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZLNKWHANDS(info, name, base)
{
    m_movePool = 0;
    m_moveStep = 0.0f;
    m_updatePhase = g_lActorCounter;
    if (++g_lActorCounter == 8)
        g_lActorCounter = 0;
    m_weight = 100.0f;
    m_radius = 30.0f;
    m_lookAt = 0;
    m_viewEnter = 0;
    m_viewLeave = 0;
    m_viewCount = 0;
    m_updateParent = false;
    m_lastUpdate = TIMETYPE(0);
    m_pathTightness = 100.0f;
    m_initialRefPos = 0;
    m_usePathFinder = false;
    m_requestId = 0;
    m_path = 0;
    m_hasEndDir = false;
    m_useMoveFrom = false;
    m_endDir[0] = m_endDir[1] = m_endDir[2] = 0.0f;
    m_turnStartDir[0] = m_turnStartDir[1] = m_turnStartDir[2] = 0.0f;
    m_stopDistance = 0.0f;
    m_moveSetChangeDistance = -1.0f;
    m_moveSpeedMultiplier = 1.0f;
    memset(m_moveSets, 0, sizeof(m_moveSets));
    memset(m_replacements, 0, sizeof(m_replacements));
    m_shootIntoGround = true;
    m_groundFlags = GeomCollision::Hero;
    m_shootIntoDynamic = false;
    m_forceGroundUpdate = false;
    m_phase = 0.0f;
    m_cycleTime = 0.0f;
    m_blendTime = 0.0f;
    m_forwardSpeed = 10.0f;
    m_turnBlend = 0.0f;
    m_moveSpeed = 0.0f;
    m_slope = 0;
    m_reverse = false;
    m_moveState = ActorPath::ChooseStart;
    m_activeMoveSet = 0;
    m_pathLines = new REFTAB(8, 0);
    m_failedBaseMove = 0;
    m_baseMove = 0;
    m_groundDistance = -1.0f;
    m_state = Active;
    m_currentRoom = 0;
    m_soundSet = 0;
    m_voicePitch = 0;
    m_lastStepFrame = 0.0f;
    m_rightStep = false;
    m_leftStep = false;
    m_movesChanged = false;
    m_damageInfo = REH2_REGISTER_MESSAGE("DamageInfo", 227);
    m_projectileHit = REH2_REGISTER_MESSAGE("ProjectileHit", 228);
    m_seProjectileHit = REH2_REGISTER_MESSAGE("SE_ProjectileHit", 229);
    m_canPenetrate = REH2_REGISTER_MESSAGE("CanPenetrate", 230);
    m_pathResponse = REH2_REGISTER_MESSAGE("PathResponse", 231);
    m_pathRequest = REH2_REGISTER_MESSAGE("PATHREQUEST", 232);
    m_pathFinished = REH2_REGISTER_MESSAGE("PATHFINISHED", 233);
    m_pathCanceled = REH2_REGISTER_MESSAGE("PATHCANCELED", 234);
    m_pathCanceledLockedDoor = REH2_REGISTER_MESSAGE("PATHCANCELEDLOCKEDDOOR", 235);
    m_pathError = REH2_REGISTER_MESSAGE("PATHERROR", 236);
    m_pathOpenDoor = REH2_REGISTER_MESSAGE("PATHOPENDOOR", 237);
    m_isOpen = REH2_REGISTER_MESSAGE("IsOpen", 238);
    m_showPathCommand = new CConsoleCommandVar("TLO_Show_Path",
        "Draws lines for Actors' movement and ground detection", &m_fShowPath);
    g_pSysInterface->RegisterCommand(m_showPathCommand);
    m_scriptPlotCommand = new CConsoleCommandVar("TLO_ScriptPlot",
        "Display script status above actors' heads", &m_fScriptPlot);
    g_pSysInterface->RegisterCommand(m_scriptPlotCommand);
}

ZActor::~ZActor()
{
    delete m_pathLines;
    if (m_path)
        delete m_path;
    if (g_pSysInterface)
        g_pSysInterface->UnregisterCommand(m_scriptPlotCommand);
    delete m_scriptPlotCommand;
    if (g_pSysInterface)
        g_pSysInterface->UnregisterCommand(m_showPathCommand);
    delete m_showPathCommand;
}

inline void ZActor::ReadMoveSet(unsigned int handle)
{
    if (handle)
    {
        void* data = g_pSysInterface->m_renderer->m_frame->GetPrimData(handle);
        SetMoveSet(static_cast<const SMoveSet*>(data));
    }
}

void ZActor::CopyDataBlock(DBLK* block)
{
    ZLNKWHANDS::CopyDataBlock(block);
    block->Get(&m_viewEnter, 1);
    block->Get(&m_viewLeave, 1);
    block->Next();
    block->Get(&m_soundSet, 1);
    // Earlier Windows prints the parent's name in the missing soundset
    // warning at zactor.cpp line 183. Retail keeps only the virtual call
    // and adds the sound service guard. SLUS omits the query.
    if (!m_soundSet && g_pSysInterface->m_sound)
        Parent();
    block->Get(&m_voicePitch, 1);
    unsigned int first, second;
    block->Get(&first, 1);
    block->Get(&second, 1);
    ReadMoveSet(first);
    ReadMoveSet(second);
    if (block->GetType() == DataTag::GeomRef)
        block->Get(&m_initialRefPos, 1);
    block->NextBlock();
}

bool ZActor::Save(ZSaveGame* save)
{
    ZLNKWHANDS::Save(save);
    *save << m_updatePhase << m_radius << m_weight;
    *save << m_viewCount << m_updateParent << m_lastUpdate << m_unknown_0560;
    *save << m_moveState << m_baseMove << m_failedBaseMove;
    *save << m_state;
    *save << m_initialRefPos;
    *save << m_moveFrom;
    *save << m_direction;
    *save << m_pathTightness << m_trackDirection;

    *save << g_pSysInterface->m_engine->GeomPtrToRef(static_cast<ZGEOM*>(m_pathFinder));
    bool hasPath = m_path != 0;
    *save << hasPath;
    if (hasPath)
    {
        save->Add(&m_path->m_count, sizeof(int));
        *save << m_path->m_length;
        save->Add(m_path->m_vertices, m_path->m_count * sizeof(CChkPntLst::Vertex));
        save->Add(m_path->m_flags, m_path->m_count * sizeof(int));
    }

    *save << m_hasEndDir << m_endDir << m_turnStartDir
        << m_stopDistance << m_moveSetChangeDistance;
    *save << m_blocker;
    *save << m_blockerDistance;
    *save << m_moveSpeedMultiplier;
    *save << m_shootIntoGround << m_groundFlags << m_groundMiss;
    *save << m_shootIntoDynamic << m_forceGroundUpdate;
    *save << m_previousGroundY << m_groundY << m_groundDistance;
    *save << m_stop << m_stopLeft << m_stopRight << m_longestStop;
    *save << m_pathDistance << m_useMoveFrom << m_pathResult;
    *save << m_currentRoom;
    *save << m_actorList;
    *save << m_lockedDoor;
    *save << m_lookAt;

    for (int i = 0; i < 4; ++i)
    {
        MoveOverride& entry = m_replacements[i];
        *save << entry.set << entry.type << entry.move.offset << entry.move.flags;
    }
    *save << m_activeMoveSet;
    *save << m_phase;
    *save << m_cycleTime;
    *save << m_moveSpeed;
    *save << m_blendTime;
    *save << m_startPhase;
    *save << m_turnBlend;
    *save << m_forwardSpeed;
    *save << m_slope;
    *save << m_reverse;
    // The stream stores the pointer value. Load2 uses only its presence.
    *save << reinterpret_cast<unsigned int>(m_movePool);
    *save << m_movesChanged;
    return true;
}

bool ZActor::Load(ZLoadGame* load)
{
    ZLNKWHANDS::Load(load);
    InitDefaultMoveSets();
    *load >> m_updatePhase >> m_radius >> m_weight;
    *load >> m_viewCount >> m_updateParent >> m_lastUpdate >> m_unknown_0560;
    *load >> m_moveState >> m_baseMove >> m_failedBaseMove;
    unsigned int state;
    *load >> state;
    m_state = static_cast<ACTORSTATE>(state);
    *load >> m_initialRefPos;
    *load >> m_moveFrom;
    *load >> m_direction;
    *load >> m_pathTightness >> m_trackDirection;

    unsigned int ref;
    *load >> ref;
    m_pathFinder = g_pSysInterface->m_engine->GeomRefToPtr(ref);
    bool hasPath;
    *load >> hasPath;
    if (hasPath)
    {
        int count;
        load->Get(&count, sizeof(int));
        m_path = new CChkPntLst(count);
        *load >> m_path->m_length;
        load->Get(m_path->m_vertices, m_path->m_count * sizeof(CChkPntLst::Vertex));
        load->Get(m_path->m_flags, m_path->m_count * sizeof(int));
    }

    *load >> m_hasEndDir >> m_endDir >> m_turnStartDir
        >> m_stopDistance >> m_moveSetChangeDistance;
    *load >> m_blocker;
    *load >> m_blockerDistance;
    *load >> m_moveSpeedMultiplier;
    *load >> m_shootIntoGround >> m_groundFlags >> m_groundMiss;
    *load >> m_shootIntoDynamic >> m_forceGroundUpdate;
    *load >> m_previousGroundY >> m_groundY >> m_groundDistance;
    *load >> m_stop >> m_stopLeft >> m_stopRight >> m_longestStop;
    *load >> m_pathDistance >> m_useMoveFrom >> m_pathResult;
    *load >> m_currentRoom;
    *load >> m_actorList;
    *load >> m_lockedDoor;
    *load >> m_lookAt;

    for (int i = 0; i < 4; ++i)
    {
        MoveOverride& entry = m_replacements[i];
        *load >> entry.set >> entry.type >> entry.move.offset >> entry.move.flags;
    }
    *load >> m_activeMoveSet;
    *load >> m_phase;
    *load >> m_cycleTime;
    *load >> m_moveSpeed;
    *load >> m_blendTime;
    *load >> m_startPhase;
    *load >> m_turnBlend;
    *load >> m_forwardSpeed;
    *load >> m_slope;
    *load >> m_reverse;
    unsigned int pool;
    *load >> pool;
    m_movePool = reinterpret_cast<MovePoolEntry*>(pool);
    *load >> m_movesChanged;
    return true;
}

void ZActor::Load2()
{
    ZLNKWHANDS::Load2();
    bool enabled = m_movePool != 0;
    m_movePool = 0;
    EnableMovePool(enabled);
    if (GetPathFinder3())
        EnablePathFinder(true);
}

void ZActor::ClassInit()
{
    m_updateParent = true;
    m_pBaseGeom->SetControl(BaseGeomControl::EventsInitialized, 0);
    CallEvents(EventType::Init, 0, 0, 0);
    ZLNKWHANDS::ClassInit();
    CameraMessages(true);
    m_viewCount = 0;
    vset(m_moveFrom, 0.0f, 0.0f, 0.0f);
    GetRootPoint(m_moveFrom);
    m_previousGroundY = m_groundY = m_moveFrom[1];
    float matrix[9], pos[3];
    GetRootTM(matrix, pos);
    vneg(m_trackDirection, matrix);
    if (!m_initialRefPos)
    {
        ZGEOM* marker = g_pSysInterface->m_engine->m_pRoot->CreateGeom("ZAIMTHINGY", "ZSTDOBJ", true, true);
        marker->SetRootTM(matrix, pos);
        m_initialRefPos = g_pSysInterface->m_engine->GeomPtrToRef(marker);
    }
    InitDefaultMoveSets();
    SetActiveMoveSet(SMoveSet::Walk);
    AnimHeader* anim = GetAnim("Stand_Relaxed");
    if (anim)
        ActivateAnim(anim, ZBoneAnim::StartNow | ZBoneAnim::Loop);
}

void ZActor::ClassInit2()
{
    ZLNKWHANDS::ClassInit2();
    SetPathFinder3(EnemyPathFinder());
    if (GetPathFinder3())
        EnablePathFinder(true);
    if (g_pSysInterface->m_sound)
        g_pSysInterface->m_sound->ActorRegister(this);
    ZLIST* list = FindNamedList("TrackLinkObjects");
    m_actorList = g_pSysInterface->m_engine->GeomPtrToRef(list);
    EnableMovePool(true);
    m_updateParent = false;
    m_lastUpdate = g_pSysInterface->m_frameTime;
    MYSTR name(objectName(Parent()));
    m_status = name;
}

int ZActor::GetActorSoundSet()
{
    return g_pSysInterface->m_sound ? m_soundSet : 0;
}

void ZActor::OnCameraEnter()
{
    UpdateGeometry(true);
    if (m_state)
    {
        float matrix[9], pos[3];
        GetRootTM(matrix, pos);
        ShootIntoGround(pos, true);
        SetRootTM(matrix, pos);
        m_groundY = m_previousGroundY = pos[1];
        m_groundDistance = -1.0f;
    }
}

inline void ZActor::SetInView(bool visible)
{
    if (!(m_pBaseGeom->Control() & BaseGeomControl::Hidden))
        Hide(!visible);
    if (g_pSysInterface->m_sound)
    {
        if (visible)
            g_pSysInterface->m_sound->ActorRegister(this);
        else
            g_pSysInterface->m_sound->ActorRemove(this);
    }
}

void ZActor::OnViewEnter()
{
    if (!m_viewCount++)
        SetInView(true);
}

void ZActor::OnViewLeave()
{
    if (!--m_viewCount)
        SetInView(false);
}

int ZActor::ClassCommand(unsigned short command, void* data)
{
    if (command == CameraCommand::Enter)
        OnCameraEnter();
    else if (command == m_viewEnter)
    {
        OnViewEnter();
        return 0;
    }
    else if (command == m_viewLeave)
    {
        OnViewLeave();
        return 0;
    }
    else if (command == m_pathResponse)
    {
        OnPathFound(static_cast<SPathResponse*>(data));
        return 0;
    }
    else if (command == m_damageInfo)
        ProcessDamageInfo(static_cast<SDamageInfo*>(data));
    else if (command == m_projectileHit)
    {
        ProcessProjectileHit(static_cast<SHitInfo*>(data));
        return 0;
    }
    else if (command == m_canPenetrate)
    {
        SPenetrationQuery* query = static_cast<SPenetrationQuery*>(data);
        ZItemWeapon* weapon = static_cast<ZItemWeapon*>(query->weapon);
        ZItemTemplateAmmo* info = weapon->GetWeaponTemplate()->GetAmmoTemplate(0);
        if (info)
        {
            unsigned int type = info->GetAmmoType();
            if (type >= ZItemTemplateAmmo::Ammo556
                && (type <= ZItemTemplateAmmo::AmmoMG || type == ZItemTemplateAmmo::AmmoSniper))
                query->allowed = true;
        }
    }
    if (!GetCutSequence())
        ZLNKWHANDS::ClassCommand(command, data);
    return 0;
}

// Each path has its own function-local timer and counter.
static inline void AdvanceUpdatePhase(TIMETYPE& dOldFrameTime, unsigned int& lCount)
{
    if (dOldFrameTime.secs != g_pSysInterface->m_frameTime.secs)
    {
        dOldFrameTime = g_pSysInterface->m_frameTime;
        if (++lCount == 8)
            lCount = 0;
    }
}

void ZActor::ClassFrameUpdate()
{
    ZROOM* room = m_pBaseGeom->GetOwnerRoom();
    if (room)
        m_currentRoom = g_pSysInterface->m_engine->GeomPtrToRef(room);
    else
        m_currentRoom = g_pSysInterface->m_engine->GeomPtrToRef(g_pSysInterface->m_engine->m_pRoot);
    m_boneModifier->ResetFrames();

    if (!GetCutSequence() && GetActorState())
    {
        if (m_pBaseGeom->Control() & BaseGeomControl::Hidden)
        {
            static TIMETYPE dOldFrameTime;
            static unsigned int lCount = 0;
            AdvanceUpdatePhase(dOldFrameTime, lCount);
            if (m_updatePhase != lCount)
                return;
        }
        else if (!(m_pBaseGeom->Control() & BaseGeomControl::InDrawSet))
        {
            static TIMETYPE dOldFrameTime;
            static unsigned int lCount = 0;
            AdvanceUpdatePhase(dOldFrameTime, lCount);
            if ((m_updatePhase & 1) != (lCount & 1))
                return;
        }

        UpdateAnimationsAndGroundLink();
        if (m_pBaseGeom->Control() & BaseGeomControl::InDrawSet)
            UpdatePosition();
        else
            UpdatePositionOffScreen();
        UpdateAction();
        UpdateTargets();
        UpdateFootDust();

        if (!(m_pBaseGeom->Control() & BaseGeomControl::Hidden) && (m_pBaseGeom->Control() & BaseGeomControl::InDrawSet))
        {
            ZGEOM* target = g_pSysInterface->m_engine->GeomRefToPtr(m_lookAt);
            if (target)
            {
                float point[3] = {0, 0, 0};
                float current[3] = {0, 0, 0};
                target->GetRootPoint(point);
                GetRootPoint(current);
                float distance = vdist(point, current);
                if (distance < 300.0f)
                {
                    if (!(m_flags & HeadTarget))
                        SetHeadTarget(m_lookAt);
                }
                else if (distance > 400.0f && (m_flags & HeadTarget))
                    SetHeadTarget(0);
            }
        }
        if (!(m_pBaseGeom->Control() & BaseGeomControl::Hidden) && (m_pBaseGeom->Control() & BaseGeomControl::InDrawSet)
            && !m_aim.IsEnabled() && !CheckActionQueue(-1))
        {
            AnimHeader* anim = GetCurrentUBAnim();
            if (anim)
            {
                const ZBoneMotionState* const& motion = GetBoneMotion(0);
                ZBoneAnim* link = motion->link;
                float phase = 0.0f;
                if (link)
                    phase = BoneAnimPhase(link, link->m_playbackFrame, link->m_firstFrame);
                SetBoneFrameBlend(anim, phase, 0.0f, false, BoneFrame::Override);
            }
        }
        if (!(m_pBaseGeom->Control() & BaseGeomControl::Hidden) && (m_pBaseGeom->Control() & BaseGeomControl::InDrawSet))
            UpdateGeometry(false);
        m_reverse = false;
        if (m_aim.IsEnabled())
        {
            float aim[3];
            vcpy(aim, m_aim.Pos());
            ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(m_aim.Geom());
            if (geom)
            {
                geom->GetRootPoint(aim);
                GetLocalPoint(aim);
            }
            aim[1] = 0.0f;
            vnorm(aim);
            if (m_useMoveFrom)
            {
                float move[3];
                vcpy(move, m_moveFrom);
                GetLocalPoint(move);
                move[1] = 0.0f;
                vnorm(move);
                if (vdot(move, aim) < -0.5f)
                    m_reverse = false;
            }
            ZItemWeapon* weapon = GetRHandWeapon();
            if (weapon)
            {
                bool blocked = true;
                float forward[3] = {0, 0, -1};
                if (!(vdot(aim, forward) < -0.707f))
                    blocked = false;
                weapon->SetFireBlocked(blocked);
                GetRootVect(aim);
                float point[3] = {0, 100, 0};
                GetRootPoint(point);
            }
        }
        m_lastUpdate = g_pSysInterface->m_frameTime;
    }
    else
    {
        RemoveHeadTarget();
        DisableIK();
        if (!GetActorState())
        {
            UpdateAnimationsAndGroundLink();
            UpdatePosition();
        }
        else
            ZIKLNKOBJ::ClassFrameUpdate();
    }
}

void ZActor::GetRootPoint(float* point) const
{
    if (m_movePool)
    {
        vmmul(point, m_movePool->matrix);
        vadd(point, m_movePool->position);
    }
    else
        ZGEOM::GetRootPoint(point);
}

void ZActor::GetLocalPoint(float* point) const
{
    if (m_movePool)
    {
        vsub(point, m_movePool->position);
        vmtmul(point, m_movePool->matrix);
    }
    else
        ZGEOM::GetLocalPoint(point);
}

void ZActor::GetRootVect(float* vector) const
{
    if (m_movePool)
        vmmul(vector, m_movePool->matrix);
    else
        ZGEOM::GetRootVect(vector);
}

void ZActor::GetLocalVect(float* vector) const
{
    if (m_movePool)
        vmtmul(vector, m_movePool->matrix);
    else
        ZGEOM::GetLocalVect(vector);
}

void ZActor::GetRootTM(float* matrix, float* position) const
{
    if (m_movePool)
    {
        mcpy(matrix, m_movePool->matrix);
        vcpy(position, m_movePool->position);
    }
    else
        ZGEOM::GetRootTM(matrix, position);
}

void ZActor::MoveToMatPos(const float* matrix, const float* position)
{
    SetRootTM(matrix, position);
    if (!GetCutSequence())
        vcpy(m_moveFrom, position);
}

void ZActor::SetRootTM(const float* matrix, const float* position)
{
    if (m_movePool)
    {
        vcpy(m_movePool->position, position);
        mcpy(m_movePool->matrix, matrix);
        if (m_updateParent || GetCutSequence())
        {
            vcpy(m_movePool->lastPosition, m_movePool->position);
            Parent()->SetRootTM(matrix, position);
        }
    }
    else
        Parent()->SetRootTM(matrix, position);
}

void ZActor::Hide(bool hide)
{
    if (hide)
        ZGEOM::Hide(true);
    else
    {
        ZGEOM::Hide(false);
        if (m_viewCount)
            OnCameraEnter();
    }
}

ZActor::ACTORSTATE ZActor::SetActorState(ACTORSTATE state)
{
    ACTORSTATE previous = m_state;
    m_state = state;
    return previous;
}

ZActor::ACTORSTATE ZActor::GetActorState() const
{
    return m_state;
}

static inline REFTAB* GetActorMovePool()
{
    unsigned int ref = ReadSceneCom("lPoolRefTab");
    return reinterpret_cast<REFTAB*>(ref);
}

void ZActor::EnableMovePool(bool enable)
{
    if (enable)
    {
        if (m_movePool)
            return;
        REFTAB* pool = GetActorMovePool();
        if (pool)
        {
            m_movePool = reinterpret_cast<MovePoolEntry*>(pool->Add(g_pSysInterface->m_engine->GeomPtrToRef(Parent())));
            vset(m_movePool->lastPosition, 1.0e38f, 1.0e38f, 1.0e38f);
            m_movePool->radius = m_radius;
            m_movePool->weight = m_weight;
            m_movePool->active = true;
            if (m_pBaseGeom->Size()[1] < 30.0f)
                m_movePool->active = false;
            Parent()->GetRootTM(m_movePool->matrix, m_movePool->position);
        }
    }
    else
    {
        m_movePool = 0;
        REFTAB* pool = GetActorMovePool();
        if (pool)
            pool->RemoveIfExists(g_pSysInterface->m_engine->GeomPtrToRef(Parent()));
    }
}

void ZActor::SetPathFinder3(void* finder)
{
    m_pathFinder = finder;
}

void* ZActor::GetPathFinder3() const
{
    return m_pathFinder;
}

void ZActor::EnablePathFinder(bool enable)
{
    m_usePathFinder = enable;
}

void ZActor::FindPath(const float* from, const float* to)
{
    if (!GetActorState())
    {
        static_cast<char*>(CalcTotalName(true));
        return;
    }
    if (!m_usePathFinder)
    {
        CChkPntLst* path = new CChkPntLst(2);
        float delta[3];
        vsub(delta, to, from);
        const float length = vlen(delta);
        path->m_length = length;
        path->m_vertices[0].length = 0.0f;
        path->m_vertices[1].length = length;
        vcpy(path->m_vertices[0].pos, from);
        vcpy(path->m_vertices[1].pos, to);

        SPathResponse* response = new SPathResponse;
        response->m_path = path;
        m_requestId = 1;
        response->m_requestId = 1;
        OnPathFound(response);
    }
    else if (m_pathFinder)
    {
        m_requestId = 0x12345678;
        m_requestId = static_cast<ZPathfinder3*>(m_pathFinder)->RequestPath(
            g_pSysInterface->m_engine->GeomPtrToRef(this), from, to, false);
    }
}

static inline ZROOM* PathRoot()
{
    return g_pSysInterface->m_engine->m_pRoot;
}

inline void ZActor::ClearPathLines(RefRun& it)
{
    if (m_pathLines)
    {
        m_pathLines->RunInitNxtRef(&it);
        unsigned int line = m_pathLines->RunNxtRef(&it);
        while (it._RunPtr)
        {
            PathRoot()->RemoveLine(line);
            line = m_pathLines->RunNxtRef(&it);
        }
    }
    m_pathLines->Clear();
}

static inline unsigned int PathColor(const float* rgb)
{
    return 0xff000000 | (int((rgb[0] + 1.0f) * 255.0f * 0.5f) << 16)
        | (int((rgb[1] + 1.0f) * 255.0f * 0.5f) << 8) | int((rgb[2] + 1.0f) * 255.0f * 0.5f);
}

inline void ZActor::ClearPathLines()
{
    RefRun it;
    ClearPathLines(it);
}

void ZActor::OnPathFound(SPathResponse* response)
{
    if (m_requestId != 0x12345678 && m_requestId != response->m_requestId)
    {
        delete response->m_path;
        delete response;
        return;
    }
    m_requestId = 0;
    CChkPntLst* path = response->m_path;
    // Both builds release the response before the failed-path debug display
    // uses its endpoints. Preserve this original lifetime error.
    delete response;
    if (!path)
    {
        if (m_fShowPath != 0.0f)
        {
            ClearPathLines();
            float color[3];
            vrand(color);
            PathLines()->Add(PathRoot()->AddLine(
                response->m_from, response->m_to, PathColor(color)));
        }
        Parent();
        OnPathError(0);
        return;
    }
    if (m_stopDistance != 0.0f)
    {
        m_hasEndDir = false;
        if (m_stopDistance >= path->m_length)
        {
            Parent();
            m_stopDistance = 0.0f;
            delete path;
            OnPathError(0);
            return;
        }
        int i;
        for (i = path->m_count - 1; i >= 0; --i)
            if (path->m_vertices[i].length < path->m_length - m_stopDistance)
                break;
        if (i < 0 || i > path->m_count - 2)
        {
            m_stopDistance = 0.0f;
            delete path;
            OnPathError(0);
            return;
        }
        path->m_count = i + 2;
        float delta[3];
        vsub(delta, path->m_vertices[i + 1].pos, path->m_vertices[i].pos);
        vnorm(delta);
        vscalar(delta, path->m_length - m_stopDistance - path->m_vertices[i].length);
        vadd(path->m_vertices[i + 1].pos, path->m_vertices[i].pos, delta);
        path->m_vertices[i + 1].length = path->m_length - m_stopDistance;
        path->m_length -= m_stopDistance;
        m_stopDistance = 0.0f;
    }
    if (!m_useMoveFrom)
        StopAllAnims();
    if (m_path)
        RemovePath(PathCanceled);
    m_path = path;

    {
        RefRun it;
        ClearPathLines(it);
        if (m_fShowPath != 0.0f)
        {
            float color[3];
            vrand(color);
            for (int j = 1; j < m_path->m_count; ++j)
            {
                vrand(color);
                CChkPntLst::Vertex* vert = &m_path->m_vertices[j];
                PathLines()->Add(PathRoot()->AddLine(
                    m_path->m_vertices[j - 1].pos, vert->pos, PathColor(color)));
            }
        }
    }

    if (m_path->m_length > 100000.0f)
        Parent();
    if (!m_shootIntoGround)
    {
        Parent();
        m_shootIntoGround = true;
    }
    m_pathDistance = 0.0f;
    m_useMoveFrom = true;
    m_lockedDoor = 0;
    FindNextBlocker();
}

void ZActor::SetEndDir(const float* direction)
{
    if (direction)
    {
        vcpy(m_endDir, direction);
        vnorm(m_endDir);
        m_hasEndDir = true;
    }
    else
        m_hasEndDir = false;
}

void ZActor::FindNextBlocker()
{
    m_blocker = 0;
    if (m_path && m_path->m_flags)
    {
        for (int i = 0; i < m_path->m_count; ++i)
        {
            if (m_path->m_flags[i])
            {
                m_blockerDistance = m_path->m_vertices[i].length;
                m_blocker = m_path->m_flags[i];
                m_path->m_flags[i] = 0;
                return;
            }
        }
    }
}

inline bool ZActor::CheckGroundHeight(float* point)
{
    if (!g_pSysInterface->m_engine->m_pRoot->ChkLineColi(&m_ground,
            GT_StdObjs, m_groundFlags, -1, true, m_shootIntoDynamic))
        return false;
    point[1] = m_ground.cp[1];
    m_groundMiss = false;
    return true;
}

void ZActor::ShootIntoGround(float* point, bool force)
{
    if (GetCutSequence() || (!(m_pBaseGeom->Control() & BaseGeomControl::InDrawSet) && !force))
        return;
    if (m_shootIntoGround)
    {
        m_ground.ColiRef = 0;
        m_ground.m_bBothSides = false;
        vcpy(m_ground.lp, point);
        m_ground.lp[1] += 100.0f;
        vset(m_ground.ln, 0.0f, -250.0f, 0.0f);
        m_ground.t = 1.0f;
        if (!CheckGroundHeight(point))
        {
            float offset[3];
            offset[0] = g_pSysInterface->FRand1(REH2_SOURCE_FILE, 1438);
            offset[1] = 0.0f;
            offset[2] = g_pSysInterface->FRand1(REH2_SOURCE_FILE, 1438);
            if (vnorm(offset) == 0.0f)
                vset(offset, 0.0f, 0.0f, 1.0f);
            vaddscalar(m_ground.lp, offset, 10.0f);
            if (!CheckGroundHeight(point))
            {
                vcpy(m_ground.lp, point);
                m_ground.lp[1] += 100.0f;
                vset(m_ground.ln, 0.0f, -5000.0f, 0.0f);
                if (!CheckGroundHeight(point))
                {
                    if (m_fShowPath != 0.0f)
                    {
                        float end[3];
                        vadd(end, m_ground.lp, m_ground.ln);
                        g_pSysInterface->m_engine->m_pRoot->AddLine(m_ground.lp, end, 0xff0000);
                        Parent();
                    }
                    m_groundMiss = true;
                }
            }
        }
    }

    if (m_shootIntoGround && !m_groundMiss)
    {
        ZBaseGeom* geom = g_pSysInterface->m_engine->GeomRefToBasePtr(m_ground.ColiRef);
        if (!geom)
            return;
        ZBaseGeom* parent = geom->Parent();
        while (parent && parent->GetType() != ZROOM::TypeID)
            parent = parent->Parent();
        if (parent)
        {
            ZROOM* room = static_cast<ZROOM*>(parent->m_pExtraGeom);
            ZGEOM* owner = Parent();
            owner->m_pBaseGeom->SetMainRoom(room);
        }

        ZMaterialDesc* material = GroundMaterial(&m_ground.m_HitCache);
        if (material)
        {
            SetGroundMaterial(material->m_groundMaterial);
            SetGroundDust(material);
        }
    }
}

ZBoneAnim* ZActor::ActivateAnimSegment(AnimHeader* anim, int flags, float first, float last, float speed)
{
    if (!anim)
        return 0;
    if (m_useMoveFrom && (anim->Control & AnimHeader::CancelMoveFrom))
    {
        Parent();
        RemovePath(PathCanceled);
        m_useMoveFrom = false;
        SendPathDone();
    }
    return ZLNKOBJ::ActivateAnimSegment(anim, flags, first, last, speed);
}

bool ZActor::IsRightLeg()
{
    float phase = FloatRemainder(m_phase, 1.0f);
    if (phase >= 0.25f && phase <= 0.75f)
        return false;
    return true;
}

float ZActor::UpdateTrackObj(float* point, const float* current, float distance)
{
    float delta[3];
    if (m_path)
    {
        int first = m_path->GetVertAtLen(m_pathDistance);
        while (!(m_pathDistance > m_path->m_length) &&
               m_path->GetVertAtLen(m_pathDistance) == first)
        {
            if (m_moveSetChangeDistance > 0.0f &&
                m_path->m_length - m_pathDistance < m_moveSetChangeDistance)
            {
                m_moveSetChangeDistance = -1.0f;
                SetActiveMoveSet(SMoveSet::Walk);
            }
            m_path->GetPosAtLen(point, m_pathDistance);
            vsub(delta, point, current);
            delta[1] = 0.0f;
            float length = vlen(delta);
            if (length < m_pathTightness - 10.0f)
                m_pathDistance += 10.0f;
            else
            {
                if (length < m_pathTightness + 10.0f)
                    m_pathDistance += distance;
                break;
            }
        }
        int next = m_path->GetVertAtLen(m_pathDistance);
        if (first != next)
        {
            float corner[3] = {0, 0, 0};
            float before[3] = {0, 0, 1};
            float after[3] = {1, 0, 0};
            vcpy(corner, m_path->m_vertices[next].pos);
            m_path->GetDirAtVert(before, first);
            m_path->GetDirAtVert(after, next);
            before[1] = after[1] = 0.0f;
            vnorm(before);
            vnorm(after);
            float normal[3], cross[3];
            vadd(normal, before, after);
            vcross(cross, after, before);
            vcross(normal, normal, cross);
            vnorm(normal);
            COLI collision;
            vcpy(collision.lp, corner);
            collision.lp[1] += 10.0f;
            vscalar(collision.ln, normal, m_longestStop);
            bool hit = false;
            if (g_pSysInterface->m_engine->m_pRoot->ChkLineColi(
                &collision, GT_StdObjs, GeomCollision::Background, -1, true, false))
            {
                hit = true;
                m_pathTightness = collision.t * 100.0f;
            }
            else
                m_pathTightness = 100.0f;
            if (m_pathTightness < 20.0f)
                m_pathTightness = 20.0f;
            if (m_fShowPath != 0.0f)
            {
                float start[3], end[3];
                vcpy(start, corner);
                vaddscalar(end, corner, normal, m_pathTightness);
                if (hit)
                    m_pathLines->Add(PathRoot()->AddLine(start, end, 0xff0000));
                else
                    m_pathLines->Add(PathRoot()->AddLine(start, end, 0xff00));
            }
        }
        m_path->GetPosAtLen(m_moveFrom, m_pathDistance);
        m_path->GetDirAtLen(m_direction, m_pathDistance);
        vnorm(m_direction);
        if (m_pathDistance > m_path->m_length)
            RemovePath(PathFinished);
    }
    float remaining;
    if (current[0] == m_moveFrom[0] && current[2] == m_moveFrom[2])
        remaining = 0.0f;
    else
    {
        vsub(m_trackDirection, m_moveFrom, current);
        m_trackDirection[1] = 0.0f;
        remaining = vnorm(m_trackDirection);
    }
    if (distance < remaining)
    {
        vaddscalar(point, current, m_trackDirection, distance);
        remaining -= distance;
    }
    else
    {
        remaining = 0.0f;
        vcpy(point, m_moveFrom);
    }
    if (m_fShowPath != 0.0f)
    {
        float matrix[9];
        createmat(matrix, m_direction, 0);
    }
    return remaining;
}

void ZActor::UpdateDirection(float* result, const float* current, float speed)
{
    const float dt = g_pSysInterface->m_frameDelta;
    const float pi = 3.14159265f;
    if (speed > pi)
        speed = pi;
    else if (speed < pi / 2)
        speed = pi / 2;

    float target[3];
    target[0] = m_direction[0];
    target[2] = m_direction[2];
    target[1] = 0.0f;
    if (vnorm(target) == 0.0f)
        vcpy(target, current);
    if (m_reverse)
        vneg(target);
    if (SameVector(current, target))
    {
        if (m_turnBlend > 0.0f)
        {
            m_turnBlend -= dt * speed;
            if (m_turnBlend < 0.0f)
                m_turnBlend = 0.0f;
        }
        else if (m_turnBlend < 0.0f)
        {
            m_turnBlend += dt * speed;
            if (m_turnBlend > 0.0f)
                m_turnBlend = 0.0f;
        }
        vcpy(result, target);
        return;
    }

    const float blendStep = dt * speed;
    float step = dt * speed;
    // Both targets call the cosine helper here and discard its result.
    fast_cos(step);
    float dot = vdot(target, current);
    float angle;
    if (fast_cos(2.0f * pi / 180.0f) < dot)
    {
        angle = 0.0f;
        vcpy(result, target);
    }
    else
    {
        angle = ACOS(dot);
        if (step > angle)
            step = angle;
        float cross[3];
        vcross(cross, target, current);
        if (cross[1] > 0.0f)
        {
            step = -step;
            angle = -angle;
        }
        float rotation[3];
        vset(rotation, 0.0f, step, 0.0f);
        vcpy(result, current);
        vrot(result, rotation);
    }
    float blend = angle * (2.0f / pi);
    if (blend > 1.0f)
        blend = 1.0f;
    else if (blend < -1.0f)
        blend = -1.0f;
    if (blend > m_turnBlend)
    {
        m_turnBlend += blendStep;
        if (m_turnBlend > blend)
            m_turnBlend = blend;
    }
    else if (blend < m_turnBlend)
    {
        m_turnBlend -= blendStep;
        if (m_turnBlend < blend)
            m_turnBlend = blend;
    }
}

// MoveTypeTable names all but ID 10. UpdatePosition selects that
// animation for a turn of more than 170 degrees while moving.
namespace ActorMove
{
    enum
    {
        Start = 1, Stop, StopLeftLeg, StopRightLeg,
        StairsUp, StairsDown, Forward, ForwardTurnLeft, ForwardTurnRight,
        ReverseTurn, Backward,
        TurnLeft45, TurnLeft90, TurnLeft135,
        TurnRight45, TurnRight90, TurnRight135, Turn180
    };
}

void ZActor::UpdateBaseMoveFrame(float)
{
    const SMoveType* type = GetActiveMove(m_baseMove);
    if (!type)
        return;
    AnimHeader* anim = type->GetAnimHeader();
    float phase = FloatRemainder(m_phase, 1.0f);
    if (m_turnBlend != 0.0f && m_baseMove == ActorMove::Forward)
    {
        AnimHeader* turn = 0;
        float weight;
        if (m_turnBlend > 0.0f)
        {
            type = GetActiveMove(ActorMove::ForwardTurnRight);
            if (type)
                turn = type->GetAnimHeader();
            weight = m_turnBlend;
        }
        else
        {
            type = GetActiveMove(ActorMove::ForwardTurnLeft);
            if (type)
                turn = type->GetAnimHeader();
            weight = -m_turnBlend;
        }
        if (turn)
        {
            SetDualFrame(anim, phase, turn, phase, weight, m_blendTime);
            return;
        }
    }
    SetBoneFrameBlend(anim, phase, m_blendTime, false, 0);
}

static inline float BaseMoveSpeed(const AnimHeader* anim)
{
    return vlen(anim->CycleDist) * anim->FPS / (AnimFrameSpan(anim) + 1);
}

bool ZActor::ActivateBaseMove(unsigned int move)
{
    if (m_baseMove == move)
        return true;
    m_baseMove = move;
    const SMoveType* type = GetActiveMove(move);
    if (!type)
    {
        m_failedBaseMove = move;
        return false;
    }
    unsigned int flags = type->flags;
    AnimHeader* anim = type->GetAnimHeader();
    m_cycleTime = (anim->AnimEnd + 1.0f - anim->AnimStart) / anim->FPS;
    m_blendTime = anim->GetBlendTime();
    if (flags & SMoveType::SyncPhase)
        m_phase = FloatRemainder(m_phase, 1.0f);
    else
        m_phase = 0.0f;
    m_startPhase = m_phase;
    m_moveSpeed = BaseMoveSpeed(anim);
    if (move == ActorMove::Forward)
        m_forwardSpeed = BaseMoveSpeed(anim);
    return true;
}

void ZActor::UpdateBlockers()
{
    bool activate = true;
    if (m_blocker && m_blockerDistance - m_pathDistance < 100.0f)
    {
        CDoorBlocker* blocker = static_cast<ZPathfinder3*>(m_pathFinder)->GetDoorBlockerPtr(m_blocker);
        if (blocker)
        {
            CPathUserProfile profile(this);
            if (m_forceLock)
                profile.m_forceLock = m_forceLock;
            else if (m_forceOpen)
                profile.m_forceOpen = m_forceOpen;
            else if (blocker->GetType() == 1)
            {
                int open = 0;
                if (blocker->GetDoor())
                    blocker->GetDoor()->SendCommand(m_isOpen, &open, 0);
                if (!open && !profile.CanOpenDoor(blocker->GetDoor()))
                {
                    activate = false;
                    m_lockedDoor = ConvPtr(blocker->GetDoor());
                    RemovePath(PathCanceledLockedDoor);
                }
            }
            if (activate)
            {
                if (blocker->GetType() == 1)
                    SendCommand(m_pathOpenDoor,
                        (void*)g_pSysInterface->m_engine->GeomPtrToRef(blocker->GetDoor()), 0);
                blocker->Activate(&profile);
                FindNextBlocker();
            }
        }
    }
}

inline int ZActor::FindActorSound(const char* name) const
{
    return FindSoundSetMember(m_soundSet, name);
}

inline SREF ZActor::PlayClothesSound()
{
    int wave = FindActorSound("Clothes_Xlow");
    return PlaySoundAtFoot(wave);
}

void ZActor::UpdateFootSteps()
{
    if (!g_pSysInterface->m_sound || m_moveState != ActorPath::FollowingPath)
        return;
    const SMoveType* type = GetActiveMove(m_baseMove);
    if (!type)
        return;
    AnimHeader* anim = type->GetAnimHeader();
    float right = 7.0f;
    float left = 20.0f;
    if (GetActiveMoveSet() == SMoveSet::Run)
    {
        right = 6.0f;
        left = 14.0f;
    }
    if (anim->AnimEnd == 99)
    {
        right = m_rightStep ? 57.0f : 12.0f;
        left = m_leftStep ? 78.0f : 38.0f;
    }
    float length = anim->AnimEnd + 1.0f - anim->AnimStart;
    float frame = length * m_phase;
    float scale = 1.0 / length;
    float oldRight = float_floor((m_lastStepFrame - right) * scale);
    float newRight = float_floor((frame - right) * scale);
    float oldLeft = float_floor((m_lastStepFrame - left) * scale);
    float newLeft = float_floor((frame - left) * scale);
    SREF ref = 0;
    if (m_clothesSound)
    {
        const float firstOffset = 0.0f;
        float secondOffset = 14.0f;
        if (GetActiveMoveSet() == SMoveSet::Run)
            secondOffset = 10.0f;
        float oldFirst = float_floor((m_lastStepFrame - firstOffset) * scale);
        float newFirst = float_floor((frame - firstOffset) * scale);
        float oldSecond = float_floor((m_lastStepFrame - secondOffset) * scale);
        float newSecond = float_floor((frame - secondOffset) * scale);
        if (m_soundSet)
        {
            if (oldFirst != newFirst)
                ref = PlayClothesSound();
            else if (oldSecond != newSecond)
                ref = PlayClothesSound();
        }
    }
    if (oldRight != newRight)
    {
        m_rightStep = !m_rightStep;
        ref = PlaySoundFootStep(true);
    }
    else if (oldLeft != newLeft)
    {
        m_leftStep = !m_leftStep;
        ref = PlaySoundFootStep(false);
    }
    if (ref)
    {
        ZSoundObject* sound = REH2_RESOLVE_SOUND(ref);
        if (sound)
        {
            sound->SetPitch((int)((g_pSysInterface->FRand(REH2_SOURCE_FILE, 1949) - 0.5) * 50.0));
            if (GetActiveMoveSet() != SMoveSet::Run)
                sound->m_level *= 0.66f;
        }
    }
    m_lastStepFrame = frame;
}

bool ZActor::IsForwardMove(unsigned int move) const
{
    return move == ActorMove::Forward || move == ActorMove::StairsUp || move == ActorMove::StairsDown;
}

float ZActor::UpdateTrackObjOffScreen(float* point, const float* current, float distance)
{
    if (m_path)
    {
        m_pathDistance += distance;
        m_path->GetPosAtLen(m_moveFrom, m_pathDistance);
        m_path->GetPosAtLen(point, m_pathDistance - m_pathTightness);
        if (m_path->m_length != 0.0f)
            m_path->GetDirAtLen(m_trackDirection, m_pathDistance - m_pathTightness);
        if (m_pathDistance > m_path->m_length)
            RemovePath(PathFinished);
        return m_pathTightness;
    }

    float remaining;
    if (current[0] == m_moveFrom[0] && current[2] == m_moveFrom[2])
        remaining = 0.0f;
    else
    {
        vsub(m_trackDirection, m_moveFrom, current);
        m_trackDirection[1] = 0.0f;
        remaining = vnorm(m_trackDirection);
    }
    if (distance < remaining)
    {
        vaddscalar(point, current, m_trackDirection, distance);
        return remaining - distance;
    }
    vcpy(point, m_moveFrom);
    return 0.0f;
}

enum { GroundSampleDistance = 25 };

inline bool ZActor::NeedsGroundUpdate() const
{
    return m_groundDistance < 0.0f || m_groundMiss || m_forceGroundUpdate;
}

inline void ZActor::UpdateGroundHeight(float* point)
{
    if (GetActorState())
    {
        m_groundDistance -= vlen(m_groundPosition);
        if (NeedsGroundUpdate())
        {
            ShootIntoGround(point, true);
            m_groundY = point[1];
            m_previousGroundY = point[1];
            m_groundDistance = GroundSampleDistance;
        }
    }
}

inline void ZActor::ApplyGroundMotion(float* matrix, float* point, const float* pos)
{
    vcpy(point, m_groundPosition);
    vmmul(point, matrix);
    vadd(point, pos);
    mmmul(matrix, m_groundMatrix);
}

void ZActor::UpdatePositionOffScreen()
{
    float matrix[9], pos[3], previous[3], point[3], direction[3];
    GetRootTM(matrix, pos);
    vneg(previous, matrix);
    float elapsed = (g_pSysInterface->m_frameTime.secs - m_lastUpdate.secs) / 1024.0f;
    if (m_useMoveFrom)
    {
        float step = elapsed * m_forwardSpeed;
        step *= m_moveSpeedMultiplier;
        if (UpdateTrackObjOffScreen(point, pos, step) > 0.0f)
        {
            direction[0] = m_trackDirection[0];
            direction[1] = 0.0f;
            direction[2] = m_trackDirection[2];
            if (m_reverse)
                vneg(direction);
            m_moveState = ActorPath::FollowingPath;
            ActivateBaseMove(ActorMove::Forward);
            if (m_cycleTime == 0.0f)
                m_phase += elapsed * m_moveSpeedMultiplier;
            else
                m_phase += elapsed / m_cycleTime * m_moveSpeedMultiplier;
        }
        else
        {
            vcpy(point, pos);
            ShootIntoGround(point, true);
            if (m_hasEndDir)
                vcpy(direction, m_endDir);
            else
                vcpy(direction, previous);
            m_useMoveFrom = false;
            m_moveState = ActorPath::ChooseStart;
            SendPathDone();
        }
        UpdateBlockers();
        UpdateFootSteps();
    }
    else
    {
        ApplyGroundMotion(matrix, point, pos);
        vneg(direction, matrix);
        UpdateGroundHeight(point);
    }
    vneg(direction);
    if (direction[0] != previous[0] || direction[1] != previous[1] || direction[2] != previous[2])
        createmat(matrix, direction, 0);
    SetRootTM(matrix, point);
}

static const struct MoveName
{
    const char* name;
    unsigned int id;
} MoveTypeTable[] =
{
    { "Start", ActorMove::Start },
    { "Stop", ActorMove::Stop },
    { "StopLeftLeg", ActorMove::StopLeftLeg },
    { "StopRightLeg", ActorMove::StopRightLeg },
    { "StairsUp", ActorMove::StairsUp },
    { "StairsDown", ActorMove::StairsDown },
    { "Forward", ActorMove::Forward },
    { "ForwardTurnLeft", ActorMove::ForwardTurnLeft },
    { "ForwardTurnRight", ActorMove::ForwardTurnRight },
    { "Backward", ActorMove::Backward },
    { "TurnLeft45", ActorMove::TurnLeft45 },
    { "TurnLeft90", ActorMove::TurnLeft90 },
    { "TurnLeft135", ActorMove::TurnLeft135 },
    { "TurnRight45", ActorMove::TurnRight45 },
    { "TurnRight90", ActorMove::TurnRight90 },
    { "TurnRight135", ActorMove::TurnRight135 },
    { "Turn180", ActorMove::Turn180 }
};

// SLUS stores eight pairs per side with the last four zeroed. Windows
// stores four. UpdatePosition only considers the first three on both.
// The ActorTurn type and field names remain provisional.
struct ActorTurn
{
    float angle;
    unsigned int move;
};

// Retain the two native data blocks separately for the comparison link.
ActorTurn TurnLeft[4] = {
    {45.0f, ActorMove::TurnLeft45}, {90.0f, ActorMove::TurnLeft90},
    {135.0f, ActorMove::TurnLeft135}, {180.0f, ActorMove::Turn180}
};
ActorTurn TurnRight[4] = {
    {45.0f, ActorMove::TurnRight45}, {90.0f, ActorMove::TurnRight90},
    {135.0f, ActorMove::TurnRight135}, {180.0f, ActorMove::Turn180}
};

void ZActor::UpdatePosition()
{
    float matrix[9], pos[3], previous[3], point[3], direction[3], result[9];
    GetRootTM(matrix, pos);
    vneg(previous, matrix);
    m_moveStep = 0.0f;
    if (m_useMoveFrom)
    {
        vcpy(direction, previous);
        float step;
        switch (m_baseMove)
        {
        case ActorMove::Start:
            step = m_forwardSpeed * m_phase * g_pSysInterface->m_frameDelta;
            break;
        case ActorMove::Forward:
        case ActorMove::ForwardTurnLeft:
        case ActorMove::ForwardTurnRight:
            step = m_forwardSpeed * m_moveSpeedMultiplier * g_pSysInterface->m_frameDelta;
            break;
        case ActorMove::ReverseTurn:
            step = m_forwardSpeed * m_phase * g_pSysInterface->m_frameDelta;
            break;
        case ActorMove::StairsUp:
        case ActorMove::StairsDown:
            step = m_moveSpeed * m_moveSpeedMultiplier * g_pSysInterface->m_frameDelta;
            break;
        case ActorMove::Stop:
        case ActorMove::StopLeftLeg:
        case ActorMove::StopRightLeg:
            step = (1.0f - m_phase) * m_forwardSpeed * g_pSysInterface->m_frameDelta;
            break;
        default:
            step = 0.0f;
            break;
        }
        m_moveStep = step;
        float remaining = UpdateTrackObj(point, pos, step);
        float dt = g_pSysInterface->m_frameDelta;
        // Start, forward, stop and final turn each enter the next state
        // immediately unless their animation still has frames to play.
        switch (m_moveState)
        {
        case ActorPath::ChooseStart:
            if (GetActiveMove(ActorMove::Start))
                ActivateBaseMove(ActorMove::Start);
            else
                ActivateBaseMove(ActorMove::Forward);
            m_moveState = ActorPath::Starting;
        case ActorPath::Starting:
            if (m_cycleTime != 0.0f)
                m_phase += dt / m_cycleTime;
            if (m_phase < 1.0f)
            {
                if (remaining == 0.0f)
                    m_moveState = ActorPath::ChooseFinalTurn;
                else
                    UpdateDirection(direction, previous, 3.14159265f * 10.0f);
                break;
            }
            m_moveState = ActorPath::ChooseForward;
        case ActorPath::ChooseForward:
            if (!IsForwardMove(m_baseMove))
                ActivateBaseMove(ActorMove::Forward);
            m_moveState = ActorPath::FollowingPath;
        case ActorPath::FollowingPath:
        {
            float dot = vdot(previous, m_trackDirection);
            if (dot < fast_cos(170.0f * 3.14159265f / 180.0f) && GetActiveMove(ActorMove::ReverseTurn))
            {
                vcpy(m_turnStartDir, previous);
                ActivateBaseMove(ActorMove::ReverseTurn);
                m_moveState = ActorPath::Reversing;
                break;
            }
            UpdateDirection(direction, previous, m_forwardSpeed * 0.01f);
            m_phase += dt / m_cycleTime * m_moveSpeedMultiplier;
            if (remaining <= m_longestStop && !m_path)
            {
                float stop;
                unsigned int move;
                if (IsRightLeg())
                {
                    stop = m_stopRight;
                    move = ActorMove::StopRightLeg;
                }
                else
                {
                    stop = m_stopLeft;
                    move = ActorMove::StopLeftLeg;
                }
                if (stop == 0.0f)
                {
                    stop = m_stop;
                    move = ActorMove::Stop;
                    if (!GetActiveMove(move))
                    {
                        m_stop = 20.0f;
                        move = ActorMove::Forward;
                        m_phase = 0.0f;
                        m_cycleTime = 1.0f;
                    }
                }
                if (remaining <= stop)
                {
                    if (GetActiveMove(move))
                        ActivateBaseMove(move);
                    else
                        ActivateBaseMove(ActorMove::Forward);
                    m_moveState = ActorPath::BeginStop;
                }
            }
            break;
        }
        case ActorPath::BeginStop:
            m_moveState = ActorPath::Stopping;
        case ActorPath::Stopping:
            m_phase += dt / m_cycleTime;
            if (m_path)
            {
                m_moveState = ActorPath::ChooseForward;
                break;
            }
            if (m_phase < 1.0f && remaining != 0.0f)
            {
                UpdateDirection(direction, previous, 3.14159265f);
                break;
            }
            m_moveState = ActorPath::ChooseFinalTurn;
        case ActorPath::ChooseFinalTurn:
            if (m_hasEndDir && !SameVector(previous, m_endDir))
            {
                float angle = ACOS(vdot(previous, m_endDir));
                float cross[3];
                vcross(cross, m_endDir, previous);
                ActorTurn* turns = cross[1] > 0.0f ? TurnLeft : TurnRight;
                unsigned int move = 0;
                float best = -180.0f;
                for (int i = 0; i < 3; ++i)
                {
                    if (fast_fabs(angle - turns[i].angle * 0.017453292f) < fast_fabs(angle - best)
                        && GetActiveMove(turns[i].move))
                    {
                        best = turns[i].angle * 0.017453292f;
                        move = turns[i].move;
                    }
                }
                if (move)
                {
                    vcpy(m_turnStartDir, previous);
                    ActivateBaseMove(move);
                    m_moveState = ActorPath::Turning;
                    break;
                }
            }
            m_moveState = ActorPath::Finishing;
            break;
        case ActorPath::Turning:
            m_phase += dt / m_cycleTime;
            if (m_path)
            {
                m_moveState = ActorPath::ChooseStart;
                break;
            }
            if (m_phase < 1.0f)
            {
                float phase = m_phase;
                const float* from = m_turnStartDir;
                const float* to = m_endDir;
                float dot = vdot(to, from);
                float cross[3], angles[3];
                vcross(cross, to, from);
                if (cross[1] < 0.0f)
                    angles[1] = ACOS(dot) * phase;
                else
                    angles[1] = -ACOS(dot) * phase;
                angles[0] = 0.0f;
                angles[2] = 0.0f;
                vcpy(direction, from);
                vrot(direction, angles);
                break;
            }
            m_moveState = ActorPath::Finishing;
        case ActorPath::Finishing:
            if (m_hasEndDir)
                vcpy(direction, m_endDir);
            m_useMoveFrom = false;
            m_moveState = ActorPath::ChooseStart;
            m_baseMove = 0;
            SendPathDone();
            break;
        case ActorPath::Reversing:
            m_phase += dt / m_cycleTime * m_moveSpeedMultiplier;
            if (m_phase > 1.0f)
            {
                ActivateBaseMove(ActorMove::Forward);
                m_moveState = ActorPath::ChooseForward;
                break;
            }
            else
            {
                float angle = ACOS(vdot(m_trackDirection, m_turnStartDir));
                float cross[3], angles[3];
                vcross(cross, m_trackDirection, m_turnStartDir);
                if (cross[1] > 0.0f)
                    angle = 6.2831853f - angle;
                vset(angles, 0.0f, -angle * m_phase, 0.0f);
                vrot(direction, m_turnStartDir, angles);
            }
            break;
        }
        UpdateBlockers();
        m_groundDistance -= step;
        if (NeedsGroundUpdate())
        {
            m_groundDistance = GroundSampleDistance;
            m_previousGroundY = m_groundY;
            if (m_path)
            {
                float sample[3], tangent[3], ground[3];
                m_path->GetPosAtLen(sample, m_pathDistance - m_pathTightness);
                m_path->GetDirAtLen(tangent, m_pathDistance - m_pathTightness);
                vnorm(tangent);
                if (tangent[1] > 0.3f)
                    m_slope = 1;
                else if (-tangent[1] > 0.3f)
                    m_slope = -1;
                else
                    m_slope = 0;
                vcpy(ground, sample);
                ShootIntoGround(ground, false);
                m_groundY = ground[1];
                if (m_fShowPath != 0.0f)
                {
                    m_pathLines->Add(PathRoot()->AddLine(sample, ground, 0xff0000));
                    m_pathLines->Add(PathRoot()->AddLine(point, ground, 0xff0000));
                }
            }
            else
                m_groundY = m_moveFrom[1];
        }
        point[1] = m_previousGroundY + (m_groundY - m_previousGroundY)
            * (GroundSampleDistance - m_groundDistance) / GroundSampleDistance;
        if (m_moveState == ActorPath::FollowingPath)
        {
            if (m_slope > 0)
                ActivateBaseMove(ActorMove::StairsUp);
            else if (m_slope < 0)
                ActivateBaseMove(ActorMove::StairsDown);
            else if (m_reverse && GetActiveMove(ActorMove::Backward))
                ActivateBaseMove(ActorMove::Backward);
            else
                ActivateBaseMove(ActorMove::Forward);
        }
        UpdateBaseMoveFrame(dt);
        UpdateFootSteps();
    }
    else
    {
        ApplyGroundMotion(matrix, point, pos);
        vcpy(direction, matrix);
        vneg(direction);
        UpdateGroundHeight(point);
    }
    vneg(direction);
    direction[1] = 0.0f;
    createmat(result, direction, 0);
    SetRootTM(result, point);
}

void ZActor::RemovePath(unsigned int result)
{
    m_requestId = 0;
    m_pathResult = result;
    if (m_path)
    {
        delete m_path;
        m_path = 0;
        if (m_pathResult != PathFinished)
            m_hasEndDir = false;
        else
            OnPathRequest(0);
        ShootIntoGround(m_moveFrom, true);
    }
    if (!m_useMoveFrom)
        SendPathDone();
}

void ZActor::SendPathDone()
{
    switch (m_pathResult)
    {
    case PathFinished:
        if (!m_path)
            OnPathFinished(0);
        break;
    case PathCanceled:
        OnPathCanceled(0);
        break;
    case PathCanceledLockedDoor:
        OnPathCanceledLockedDoor(m_lockedDoor);
        break;
    case PathError:
        OnPathError(0);
        break;
    }

    if (!m_path)
    {
        float matrix[9], point[3];
        m_useMoveFrom = false;
        GetRootTM(matrix, point);
        ShootIntoGround(point, true);
        vcpy(m_moveFrom, point);
        SetRootTM(matrix, point);
    }
    m_baseMove = 0;
    m_moveState = ActorPath::ChooseStart;
}

void ZActor::OnPathRequest(unsigned int id)
{
    SendCommand(m_pathRequest, (void*)id, 0);
}

void ZActor::OnPathFinished(unsigned int id)
{
    SendCommand(m_pathFinished, (void*)id, 0);
}

void ZActor::OnPathCanceled(unsigned int id)
{
    SendCommand(m_pathCanceled, (void*)id, 0);
}

void ZActor::OnPathCanceledLockedDoor(unsigned int id)
{
    SendCommand(m_pathCanceledLockedDoor, (void*)id, 0);
}

void ZActor::OnPathError(unsigned int id)
{
    SendCommand(m_pathError, (void*)id, 0);
}

static inline unsigned int MoveAnimOffset(AnimHeader* anim)
{
    if (!anim)
        return 0;
    return PackedAnimOffset(anim);
}

unsigned int ZActor::GetAnimOffset(const char* name)
{
    return MoveAnimOffset(GetAnim(name));
}

unsigned int ZActor::GetAnimOffset(AnimHeader* anim)
{
    return MoveAnimOffset(anim);
}

void ZActor::SetMoveSet(const SMoveSet* set)
{
    m_moveSets[set->id] = set;
}

const ZActor::SMoveType* ZActor::GetActiveMove(unsigned int type) const
{
    if (!m_activeMoveSet)
    {
        Parent();
        return 0;
    }
    for (unsigned int i = 0; i < 4; ++i)
    {
        if (m_replacements[i].move.offset && m_replacements[i].set == m_activeMoveSet
            && m_replacements[i].type == type)
            return &m_replacements[i].move;
    }
    return m_moveSets[m_activeMoveSet]->GetMove(type);
}

void ZActor::ReplaceMove(unsigned int set, unsigned int type, unsigned int offset, unsigned int flags)
{
    m_movesChanged = true;
    if (m_moveSets[set])
    {
        const SMoveType* original = m_moveSets[set]->GetMove(type);
        if (original && original->offset == offset && original->flags == flags)
        {
            original->GetAnimHeader();
            Parent();
            offset = 0;
        }
    }

    // The existing override is selected by the active set, even when
    // the requested set is different. Only a new entry takes the supplied ID.
    MoveOverride* entry = 0;
    for (unsigned int i = 0; i < 4; ++i)
    {
        if (m_replacements[i].set == m_activeMoveSet && m_replacements[i].type == type)
        {
            entry = &m_replacements[i];
            break;
        }
    }
    if (!entry)
    {
        for (i = 0; i < 4; ++i)
        {
            if (!m_replacements[i].move.offset)
            {
                entry = &m_replacements[i];
                entry->set = set;
                entry->type = type;
                break;
            }
        }
        if (i == 4)
            ModuleDebugBreak();
    }
    entry->move.offset = offset;
    entry->move.flags = flags;
}

bool ZActor::SetActiveMoveSet(unsigned int set)
{
    if (m_activeMoveSet == set && !m_movesChanged)
        return true;
    m_movesChanged = false;
    if (!m_moveSets[set])
        return false;
    m_activeMoveSet = set;
    m_stop = 0.0f;
    m_stopLeft = 0.0f;
    m_stopRight = 0.0f;
    m_longestStop = 0.0f;
    m_baseMove = 0;
    const SMoveType* move = GetActiveMove(ActorMove::Stop);
    if (move)
        m_stop = vlen(move->GetAnimHeader()->CycleDist);
    move = GetActiveMove(ActorMove::StopLeftLeg);
    if (move)
        m_stopLeft = vlen(move->GetAnimHeader()->CycleDist);
    move = GetActiveMove(ActorMove::StopRightLeg);
    if (move)
        m_stopRight = vlen(move->GetAnimHeader()->CycleDist);
    m_longestStop = __max(__max(m_stopRight, m_stopLeft), m_stop);
    m_forwardSpeed = 10.0f;
    move = GetActiveMove(ActorMove::Forward);
    if (move)
    {
        float fps = move->GetAnimHeader()->FPS;
        m_forwardSpeed = vlen(move->GetAnimHeader()->CycleDist)
            / double(move->GetAnimHeader()->AnimEnd - move->GetAnimHeader()->AnimStart + 1) * fps;
    }
    return true;
}

unsigned int ZActor::GetMoveFlags(unsigned int type) const
{
    switch (type)
    {
    // VC6 shares these returns after emitting the direct jump table.
    case ActorMove::Start: return SMoveType::DefaultFlags;
    case ActorMove::Stop: return SMoveType::DefaultFlags;
    case ActorMove::StopLeftLeg: return SMoveType::DefaultFlags;
    case ActorMove::StopRightLeg: return SMoveType::DefaultFlags;
    case ActorMove::StairsUp: case ActorMove::StairsDown: case ActorMove::Forward:
    case ActorMove::ForwardTurnLeft: case ActorMove::ForwardTurnRight: return SMoveType::CycleFlags;
    // Script replacements use the default here. Packed Backward moves carry CycleFlags.
    case ActorMove::Backward: return SMoveType::DefaultFlags;
    case ActorMove::TurnLeft45: return SMoveType::DefaultFlags;
    case ActorMove::TurnLeft90: return SMoveType::DefaultFlags;
    case ActorMove::TurnLeft135: return SMoveType::DefaultFlags;
    case ActorMove::TurnRight45: return SMoveType::DefaultFlags;
    case ActorMove::TurnRight90: return SMoveType::DefaultFlags;
    case ActorMove::TurnRight135: return SMoveType::DefaultFlags;
    case ActorMove::Turn180: return SMoveType::DefaultFlags;
    }
    return SMoveType::DefaultFlags;
}

unsigned int ZActor::GetMoveSetId(const char* name) const
{
    if (!stricmp(name, "Walk"))
        return SMoveSet::Walk;
    if (!stricmp(name, "Run"))
        return SMoveSet::Run;
    if (!striwcmp(name, "User*"))
        return atol(name + strlen("User")) + SMoveSet::User0;
    return 0;
}

unsigned int ZActor::GetMoveTypeId(const char* name) const
{
    for (unsigned int i = 0; i < sizeof(MoveTypeTable) / sizeof(MoveTypeTable[0]); ++i)
    {
        if (!stricmp(name, MoveTypeTable[i].name))
            return MoveTypeTable[i].id;
    }
    return 0;
}

void ZActor::InitDefaultMoveSets()
{
    m_defaultUpperBody = GetAnim("UB_Hold_Rifle");
}

void ZActor::GetMoveFromPos(float* pos) const
{
    float point[3] = { 0.0f, 0.0f, 0.0f };
    GetRootPoint(point);
    if (m_useMoveFrom)
        vcpy(pos, m_moveFrom);
    else
    {
        vset(pos, 0.0f, 0.0f, 0.0f);
        GetRootPoint(pos);
    }
}

void ZActor::MoveToPosition(const float* pos, const float* direction)
{
    float from[3];
    float matrix[9];
    GetMoveFromPos(from);
    SetEndDir(direction);
    FindPath(from, pos);
    createmat(matrix, direction, 0);
}

void ZActor::SetStopDistance(float distance)
{
    m_stopDistance = distance;
}

void ZActor::SetMoveSetChangeDistance(float distance)
{
    m_moveSetChangeDistance = distance;
}

float ZActor::GetDistanceToPathEnd()
{
    return m_path ? m_path->m_length - m_pathDistance : 0.0f;
}

AnimHeader* ZActor::GetCurrentUBAnim() const
{
    ZItem* item = GetRHandItem();
    if (item && item->IsDerivedFrom(ZItemWeapon::TypeID))
    {
        int type = static_cast<ZItemWeapon*>(item)->GetWeaponTemplate()->GetWeaponType();
        if (type == ZItemTemplateWeapon::SubMachineGun ||
            (type > ZItemTemplateWeapon::MachineGun && type <= ZItemTemplateWeapon::ShotGun))
            return m_defaultUpperBody;
    }
    return 0;
}

void ZActor::LookAt(REF target)
{
    m_lookAt = target;
    if (m_flags & HeadTarget)
        SetHeadTarget(target);
}

// Provisional Windows payloads and field names, shared by both hit paths.
struct SDamageInfo
{
    float point[3];
    float direction[3];
    unsigned int source;
    float damage;
    bool useBone;
};

void ZActor::ProcessDamageInfo(SDamageInfo* info)
{
    g_pSysInterface->m_engine->GeomRefToPtr(info->source);
    ActorHit hit;
    hit.source = info->source;
    hit.type = 0;
    SIKBoneCollision bone = GetBoneCollision(info->point, info->direction);
    if (info->useBone)
        hit.damage = int(GetDamageMultForBone(bone.bodyPart) * info->damage);
    else
        hit.damage = int(info->damage);
    hit.SetPart(bone.bodyPart);
    bool big = hit.damage > 50;
    const char* name = GetAnimNameFromCollision(&bone, big, 0);
    hit.CopyAnimation(name);
    vcpy(hit.direction, info->direction);
    vcpy(hit.point, info->point);
    SendCommand(m_seProjectileHit, &hit, 0);
}

void ZActor::ProcessProjectileHit(SHitInfo* info)
{
    ZGEOM* source = g_pSysInterface->m_engine->GeomRefToPtr(info->source);
    if (!source)
        return;
    ZItemWeapon* item = static_cast<ZItemWeapon*>(
        g_pSysInterface->m_engine->GeomRefToPtr(info->item));
    ZItemTemplateWeapon* weapon = static_cast<ZItemTemplateWeapon*>(
        g_pSysInterface->m_engine->GeomRefToPtr(info->weapon));
    if (!weapon)
        return;

    ActorHit hit;
    // The Windows type 9 and null-contact type 8 branches leave this untouched.
    SIKBoneCollision bone;
    bool big = false;
    float point[3] = {0, 0, 0};
    GetRootPoint(point);
    float origin[3] = {0, 0, 0};
    source->GetRootPoint(origin);
    vsub(point, origin);
    hit.source = info->source;
    switch (weapon->GetWeaponType())
    {
    case ZItemTemplateWeapon::Knife:
        if (!info->collision)
        {
            big = true;
            vset(hit.point, 0.0f, 0.0f, 0.0f);
            vset(hit.direction, 0.0f, 0.0f, 0.0f);
            hit.damage = -2;
            hit.type = -1;
        }
        else
        {
            bone = GetBoneCollision(info->collision->cp, info->collision->ln);
            vcpy(hit.point, info->collision->cp);
            vcpy(hit.direction, info->collision->ln);
            hit.damage = int(GetDamageMultForBone(bone.bodyPart));
            hit.type = -2;
        }
        break;
    case ZItemTemplateWeapon::Piano:
        vset(hit.point, 0.0f, 0.0f, 0.0f);
        vset(hit.direction, 0.0f, 0.0f, 0.0f);
        hit.damage = -1;
        hit.type = -1;
        break;
    default:
        bone = GetBoneCollision(info->collision->cp, info->collision->ln);
        vcpy(hit.point, info->collision->cp);
        vcpy(hit.direction, info->collision->ln);
        float damage = weapon->CalcDamage(item, vlen(point));
        hit.damage = int(GetDamageMultForBone(bone.bodyPart) * damage);
        hit.type = 0;
        ZItemTemplateAmmo* ammo = weapon->GetAmmoTemplate(0);
        if (ammo && int(ammo->GetAmmoType()) >= ZItemTemplateAmmo::Ammo762)
        {
            big = true;
            hit.type = 0x2fa;
        }
        if (hit.damage > 9)
            big = true;
        break;
    }
    const char* name = GetAnimNameFromCollision(&bone, big, weapon);
    hit.SetPart(bone.bodyPart);
    hit.CopyAnimation(name);
    SendCommand(m_seProjectileHit, &hit, 0);
}

bool ZActor::ActivateRagdoll(bool enable, bool timeout, bool special)
{
    if (enable)
    {
        if (m_useMoveFrom)
        {
            if (m_path)
                RemovePath(PathCanceled);
            SendPathDone();
        }
        RemoveAllActions();
    }
    return ZIKLNKOBJ::ActivateRagdoll(enable, timeout, special);
}

void ZActor::Die()
{
    if (g_pSysInterface->m_sound)
        g_pSysInterface->m_sound->ActorRemove(this);
    if (GetActorState())
    {
        EnableMovePool(false);
        SetActorState(Inactive);
        CancelPathOnDeath();
        RemoveAllActions();
    }
}

void ZActor::Resurrect()
{
    SetActorState(Active);
    EnableMovePool(true);
}

void ZActor::DieByForce(const float*, const float*, float, unsigned int)
{
    Die();
}

void ZActor::OnSound(REFTAB* sounds)
{
    ActorSoundMessage message;

    if (!sounds)
        return;
    RefRun it;
    sounds->RunInitNxtRef(&it);
    CEVENTCONTROLLER::Notification* sound;
    while ((sound = reinterpret_cast<CEVENTCONTROLLER::Notification*>(sounds->RunNxtRefPtr(&it))) != 0)
    {
        MYSTR name;
        ZGEOM* source = g_pSysInterface->m_engine->GeomRefToPtr(sound->source);
        if (source == this)
            continue;
        switch (sound->type)
        {
        case SoundEvent::Shot:
            name = "Msg_Sound_Shot";
            break;
        case SoundEvent::Empty:
            name = "Msg_Sound_Empty";
            break;
        case SoundEvent::Die:
            name = "Msg_Sound_Die";
            break;
        case SoundEvent::Pain:
            name = "Msg_Sound_Pain";
            break;
        case SoundEvent::FootStep:
            name = "Msg_Sound_FootStep";
            if (m_extendedFootstepRange)
            {
                if (sound->distance > 1200.0f)
                    continue;
            }
            else if (sound->distance > 700.0f)
                continue;
            if (SuppressesFootsteps(source))
                continue;
            break;
        case SoundEvent::Door:
            name = "Msg_Sound_Door";
            if (sound->distance > 1000.0f)
                continue;
            break;
        case SoundEvent::Impact:
            name = "Msg_Sound_Impact";
            if (sound->distance > 1500.0f)
                continue;
            break;
        case SoundEvent::Strangulated:
            name = "Msg_Sound_Strangulated";
            if (sound->distance > 700.0f)
                continue;
            break;
        case SoundEvent::SilentShot:
            name = "Msg_Sound_SilentShot";
            if (sound->distance > 700.0f)
                continue;
            break;
        case SoundEvent::SilentShot10:
            name = "Msg_Sound_SilentShot";
            if (sound->distance > 700.0f)
                continue;
            // Type 10 falls through to the same early return as an unknown type.
        default:
            return;
        }
        message.Set(sound);
        SendCommand(REH2_REGISTER_MESSAGE(name, 3206), &message, 0);
    }
}

SREF ZActor::PlaySound(char* name)
{
    if (g_pSysInterface->m_sound && m_soundSet && name)
        return PlayLinkSound(this, m_soundSet, name);
    return 0;
}

SREF ZActor::PlaySoundSpeech(char* name, unsigned int event)
{
    if (g_pSysInterface->m_sound && m_soundSet)
    {
        int wave = FindActorSound(name);
        if (wave)
            return ZIKLNKOBJ::PlaySoundSpeech(wave, event, m_voicePitch);
    }
    return 0;
}

bool ZActor::ShouldEmitFootDust() const
{
    if (!ZIKLNKOBJ::ShouldEmitFootDust())
        return false;
    if (GetActiveMoveSet() != SMoveSet::Run)
        return false;
    if (m_moveStep < 1.0f)
        return false;
    return true;
}
