#define REH2_SOURCE_FILE "Z:\\code\\engine\\geomsextend\\ziklnkobj.cpp"

#include "ziklnkobj.h"
#include "engine/zstdlib/zbonecontrol.h"
#include "engine/drawing/zcollisionbase.h"
#include "engine/zstdlib/zanimfile.h"
#include "engine/zstdlib/treecommon.h"
#include "engine/geomsbase/zparticle_inline.h"
#include "engine/geomsbase/soundstop_inline.h"
#include "engine/geomsbase/zlist_inline.h"
#include "engine/geomsbase/zroom.h"
#include "engine/audio/audio.h"
#include "engine/audio/soundevent.h"
#include "engine/system/module_debug.h"
#include "engine/zstdlib/ccom.h"
#include "engine/geomsbase/zgroup.h"
#include "engine/drawing/renderbasedll.h"
#include "engine/drawing/zprimcontrolbase.h"
#include "engine/zstdlib/dblk.h"
#include "engine/zstdlib/reftab.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zmath_inline.h"
#include "engine/geomsbase/geomorigin.h"
#include "engine/drawing/zbonemodifybase_inline.h"
#include "engine/timetype_math.inl"
#include "engine/system/_wintel/sysinterfacewintel.h"
#include "engine/enginedata/enginedatabase.h"
#include "engine/enginedata/savegame.h"
#include "engine/enginedata/loadgame.h"

__declspec(dllexport) ZGEOMCLASSINFO ZIKLNKOBJ_ClassInfo("ZIKLNKOBJ", sizeof(ZIKLNKOBJ), "ZLNKOBJ", ZIKLNKOBJ::TypeID, 0, 0,
    ZGEOMAllocator<ZIKLNKOBJ>::AllocOne);

ZTARGET::ZTARGET(const ZIKLNKOBJ*)
{
    Clear();
}

void ZTARGET::Clear()
{
    mreset(m_matrix);
    vset(m_position, 0.0f, 0.0f, 0.0f);
    m_geom = 0;
    m_time = 0.0f;
    m_start = TIMETYPE();
    m_callback = 0;
    m_enabled = false;
}

bool ZTARGET::Save(ZSaveGame* game, const ZIKLNKOBJ* owner)
{
    *game << m_enabled;
    *game << m_matrix;
    *game << m_position;
    *game << m_time;
    *game << m_start;
    *game << m_geom;
    unsigned int id = 0;
    if (m_callback)
        id = owner->IKTargetCallBackToId(m_callback);
    *game << id;
    return false;
}

bool ZTARGET::Load(ZLoadGame* game, const ZIKLNKOBJ* owner)
{
    *game >> m_enabled;
    *game >> m_matrix;
    *game >> m_position;
    *game >> m_time;
    *game >> m_start;
    *game >> m_geom;
    unsigned int id;
    *game >> id;
    m_callback = owner->IKTargetIdToCallBack(id);
    return false;
}

void ZTARGET::Update(ZIKLNKOBJ* owner)
{
    if (IsEnabled())
        CallBackIfTime(owner);
}

void ZTARGET::SetMatPosGeom(const float* matrix, const float* position, unsigned int geom)
{
    SetMatPos(matrix, position);
    m_geom = geom;
}

void ZTARGET::SetMatPos(const float* matrix, const float* position)
{
    // A missing transform uses the same first-word sentinel on both platforms.
    if (!matrix)
        *reinterpret_cast<int*>(m_matrix) = 0x7fffffff;
    else
        mcpy(m_matrix, matrix);
    if (!position)
        *reinterpret_cast<int*>(m_position) = 0x7fffffff;
    else
        vcpy(m_position, position);
}

void ZTARGET::SetTime(float time, bool remove)
{
    float progress = GetTimePrc();
    m_time = time;
    if (progress != 1.0f)
    {
        if (remove)
            m_start = TIMETYPE() - g_pSysInterface->m_frameTime -
                TIMETYPE::FromSeconds((1.0f - progress) * -time);
        else
            m_start = g_pSysInterface->m_frameTime - TIMETYPE::FromSeconds(progress * time);
    }
    else if (remove)
        m_start = TIMETYPE() - g_pSysInterface->m_frameTime;
    else
        m_start = g_pSysInterface->m_frameTime;
}

void ZTARGET::SetCallBack(CallBack callback)
{
    m_callback = callback;
}

ZTARGET::CallBack ZTARGET::GetCallBack() const
{
    return m_callback;
}

float ZTARGET::GetTimePrc() const
{
    float elapsed = (g_pSysInterface->m_frameTime - StartTime()).secs * (1.0f / 1024.0f);
    if (Removing())
    {
        if (elapsed > m_time)
            return 0.0f;
        if (m_time == 0.0f)
            return 0.0f;
        return 1.0f - elapsed / m_time;
    }
    if (elapsed < m_time)
        return elapsed / m_time;
    return 1.0f;
}

inline float* ZTARGET::Mat()
{
    return *reinterpret_cast<int*>(m_matrix) == 0x7fffffff ? 0 : m_matrix;
}

float* ZTARGET::Pos()
{
    return *reinterpret_cast<int*>(m_position) == 0x7fffffff ? 0 : m_position;
}

bool ZTARGET::GetPos(float* position) const
{
    if (*reinterpret_cast<const int*>(m_position) == 0x7fffffff)
        return false;
    vcpy(position, m_position);
    return true;
}

void ZTARGET::SetGeom(unsigned int geom)
{
    m_geom = geom;
}

unsigned int ZTARGET::Geom()
{
    return m_geom;
}

void ZTARGET::SetStartTime(TIMETYPE time)
{
    m_start = time;
}

TIMETYPE ZTARGET::StartTime() const
{
    return TIMETYPE::FromSeconds(fabs(m_start.secs * (1.0f / 1024.0f)));
}

bool ZTARGET::IsEnabled() const
{
    return m_enabled;
}

bool ZTARGET::Enable(bool enabled)
{
    bool previous = m_enabled;
    m_enabled = enabled;
    return previous;
}

inline float ZTARGET::Time() const
{
    return m_time;
}

bool ZTARGET::Removing() const
{
    return m_start.secs < 0 ? true : false;
}

void ZTARGET::CallBackIfTime(ZIKLNKOBJ* owner)
{
    float progress = GetTimePrc();
    if (progress != 0.0f && progress != 1.0f)
        return;
    CallBack callback = 0;
    if (Removing())
    {
        if (progress == 0.0f)
        {
            m_enabled = false;
            callback = GetCallBack();
        }
    }
    else if (progress == 1.0f)
        callback = GetCallBack();
    if (callback)
    {
        SetCallBack(0);
        (owner->*callback)();
    }
}

void ZTARGET::CallBackAndRemove(ZIKLNKOBJ* owner)
{
    CallBack callback = GetCallBack();
    if (callback)
    {
        SetCallBack(0);
        (owner->*callback)();
        CallBackAndRemove(owner);
    }
}

void ZTARGET::Remove(ZIKLNKOBJ* owner, float time, CallBack callback)
{
    CallBackAndRemove(owner);
    SetCallBack(callback);
    if (time == 0.0f)
    {
        SetTime(0.0f, true);
        CallBackIfTime(owner);
    }
    else if (!Removing())
        SetTime(time, true);
}

ZIKLNKOBJ::ZIKLNKOBJ(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZLNKOBJ(info, name, base), m_facing(this), m_head(this)
{
    m_footDust = 0;
    m_nextDust = TIMETYPE();
    m_facingDisabled = false;
    m_focalHeight = 160.0f;
    m_actions = 0;
    m_dispatcher = new ZActionDispatcher(this);
    m_flags = 0;
    m_onAdd = REH2_REGISTER_MESSAGE("ObjectVisibleAdd", 312);
    m_onRemove = REH2_REGISTER_MESSAGE("ObjectVisibleRemove", 313);
    m_cutSequenceEnd = REH2_REGISTER_MESSAGE("CutSequence_End", 314);
    m_cutSequenceRef = 0;
    m_defaultMaterial = 0;
    m_groundMaterial = 0;
    m_lastGroundMaterial = 0;
    m_shoeMaterial = 0;
    m_speech = 0;
    m_unknown_0134 = 0;
    m_clothesSound = false;
    m_notifyFootstep = false;
    m_extendedFootstepRange = 0;
    m_turnAround = 0;
    m_turnPositive = 0;
    m_turnNegative = 0;
    m_turnSmallPositive = 0;
    m_turnSmallNegative = 0;
    m_useToeBones = false;
}

bool ZIKLNKOBJ::Save(ZSaveGame* game)
{
    if (!ZLNKOBJ::Save(game))
        return false;
    *game << m_cutSequenceRef;
    *game << m_facingDisabled;
    *game << m_savedFlags;
    *game << m_flags;
    *game << m_focalHeight;
    *game << m_shoeMaterial;
    m_facing.Save(game, this);
    m_head.Save(game, this);

    if (m_actions && m_actions->Count())
    {
        *game << m_actions->Count();
        if (m_actions)
        {
            RefRun run;
            m_actions->RunInitNxtRef(&run);
            for (unsigned int ref = m_actions->RunNxtRef(&run); run.link; ref = m_actions->RunNxtRef(&run))
            {
                ZLnkAction* action = reinterpret_cast<ZLnkAction*>(ref);
                *game << action->GetActionId();
                action->Save(*game);
            }
        }
    }
    else
        *game << 0u;
    return true;
}

bool ZIKLNKOBJ::Load(ZLoadGame* game)
{
    if (!ZLNKOBJ::Load(game))
        return false;
    CalcAnimRemapNames();
    *game >> m_cutSequenceRef;
    *game >> m_facingDisabled;
    *game >> m_savedFlags;
    *game >> m_flags;
    *game >> m_focalHeight;
    *game >> m_shoeMaterial;
    m_facing.Load(game, this);
    m_head.Load(game, this);

    unsigned int count;
    *game >> count;
    if (count)
    {
        m_actions = new LINKREFTAB(8, 0);
        while (count--)
        {
            unsigned int id;
            *game >> id;
            ZLnkAction* action = CreateLnkAction(id);
            action->Load(*game);
            m_actions->Add(reinterpret_cast<unsigned int>(action));
        }
        m_dispatcher->SetCurrent(reinterpret_cast<ZLnkAction*>(m_actions->GetRefNr(0)));
    }
    return true;
}

void ZIKLNKOBJ::CopyDataBlock(DBLK* block)
{
    ZLNKOBJ::CopyDataBlock(block);
    block->NextBlock();
}

int ZIKLNKOBJ::HeadBoneIndex() const
{
    return GetBoneNrFromId(BoneId::HEAD);
}

int ZIKLNKOBJ::NeckBoneIndex() const
{
    return GetBoneNrFromId(BoneId::NECK);
}

int ZIKLNKOBJ::PelvisBoneIndex() const
{
    return GetBoneNrFromId(BoneId::PELVIS);
}

int ZIKLNKOBJ::LHandBoneIndex() const
{
    return GetBoneNrFromId(BoneId::LEFT_HAND);
}

int ZIKLNKOBJ::RHandBoneIndex() const
{
    return GetBoneNrFromId(BoneId::RIGHT_HAND);
}

int ZIKLNKOBJ::LToeBoneIndex() const
{
    return GetBoneNrFromId(BoneId::LEFT_TOE);
}

int ZIKLNKOBJ::RToeBoneIndex() const
{
    return GetBoneNrFromId(BoneId::RIGHT_TOE);
}

unsigned int ZIKLNKOBJ::IKTargetCallBackToId(ZTARGET::CallBack callback) const
{
    if (callback == &ZIKLNKOBJ::CallBackActionTarget)
        return 2;
    return 0;
}

ZTARGET::CallBack ZIKLNKOBJ::IKTargetIdToCallBack(unsigned int id) const
{
    switch (id)
    {
    case 2:
        return &ZIKLNKOBJ::CallBackActionTarget;
    default:
        return 0;
    }
}

ZIKLNKOBJ::~ZIKLNKOBJ()
{
    ZEngineDataBase* engine = g_pSysInterface->m_engine;
    if (engine->m_pRoot && !engine->GetPackTime())
    {
        ZLIST* objects = static_cast<ZLIST*>(engine->m_pRoot->FindGeom("TrackLinkObjects", 0));
        if (objects)
        {
            unsigned int ref = g_pSysInterface->m_engine->GeomPtrToRef(this);
            objects->RemoveNotifyGeom(ref);
            bool removed = objects->m_refs->RemoveIfExists(ref);
            // Earlier Windows passes the whole MYSTR to a warning here
            // (ziklnkobj.cpp line 393). SLUS and retail keep its lifetime.
            if (!removed)
                CalcTotalName(true);
        }
    }
    delete m_actions;
    delete m_dispatcher;
}

bool ZIKLNKOBJ::GetIKBoneMatPos(int index, float* matrix, float* position) const
{
    return m_boneModifier->GetIKBoneMatPos(matrix, position, index, this);
}

bool ZIKLNKOBJ::GetIKBoneMat(int index, float* matrix) const
{
    float position[3];
    return m_boneModifier->GetIKBoneMatPos(matrix, position, index, this);
}

bool ZIKLNKOBJ::GetIKBonePos(int index, float* position) const
{
    float matrix[9];
    return m_boneModifier->GetIKBoneMatPos(matrix, position, index, this);
}

bool ZIKLNKOBJ::ActivateRagdoll(bool enable, bool timeout, bool special)
{
    bool activated = m_boneModifier->ActivateRagdoll(this, enable, timeout, special) != 0;
    if (activated)
        StopAllAnims();
    return activated;
}

void ZIKLNKOBJ::HitRagdoll(const float* position, const float* direction, float force)
{
    m_boneModifier->HitRagdoll(position, direction, force);
}

void ZIKLNKOBJ::AddActionToQueue(ZLnkAction* action)
{
    if (!m_actions)
        m_actions = new LINKREFTAB(8, 0);
    m_actions->Add(reinterpret_cast<unsigned int>(action));
    if (m_actions->Count() == 1)
        DispatchNextAction();
}

void ZIKLNKOBJ::DispatchNextAction()
{
    if (m_actions && m_actions->Count())
    {
        RefRun run;
        // Count() above is expected to guarantee a valid first entry.
        ZLnkAction** entry = 0;
        if (m_actions)
        {
            m_actions->RunInitNxtRef(&run);
            entry = reinterpret_cast<ZLnkAction**>(m_actions->RunNxtRefPtr(&run));
        }
        ZLnkAction* action = *entry;
        m_flags |= action->GetActionId();
        m_dispatcher->Execute(action);
    }
}

void ZIKLNKOBJ::RemoveAction(ZLnkAction* action)
{
    if (m_actions)
    {
        RefRun run;
        m_actions->RunInitNxtRef(&run);
        // Removal checks only the head of the queue.
        ZLnkAction** entry = reinterpret_cast<ZLnkAction**>(m_actions->RunNxtRefPtr(&run));
        if (entry && action == *entry)
        {
            m_flags &= ~action->GetActionId();
            m_actions->RunDelRef(&run);
            delete action;
        }
    }
}

void ZIKLNKOBJ::RemoveAllActions()
{
    if (m_actions)
    {
        RefRun run;
        m_actions->RunInitNxtRef(&run);
        ZLnkAction** entry;
        while ((entry = reinterpret_cast<ZLnkAction**>(m_actions->RunNxtRefPtr(&run))) != 0)
        {
            ZLnkAction* action = *entry;
            if (action)
            {
                m_actions->RunDelRef(&run);
                delete action;
            }
        }
    }
    m_dispatcher->DropAction();
}

void ZIKLNKOBJ::UpdateAction()
{
    if (!m_dispatcher->Current())
        DispatchNextAction();
    m_dispatcher->Update();
}

void ZIKLNKOBJ::CallBackActionTarget()
{
    m_dispatcher->CallBack();
}

bool ZIKLNKOBJ::CallBackActionBone(ZBoneAnim*, float, float, unsigned int)
{
    m_dispatcher->CallBack();
    return true;
}

bool ZIKLNKOBJ::CheckActionQueue(int id) const
{
    if (id == -1)
    {
        if (m_actions)
            return static_cast<bool>(m_actions->Count());
        return false;
    }
    if (m_actions)
    {
        RefRun run;
        m_actions->RunInitNxtRef(&run);
        for (unsigned int ref = m_actions->RunNxtRef(&run); run.link; ref = m_actions->RunNxtRef(&run))
            if (reinterpret_cast<ZLnkAction*>(ref)->GetActionId() == id)
                return true;
    }
    return false;
}

void ZIKLNKOBJ::DebugActionQueue()
{
    if (m_actions)
    {
        RefRun run;
        m_actions->RunInitNxtRef(&run);
        for (unsigned int ref = m_actions->RunNxtRef(&run); run.link; ref = m_actions->RunNxtRef(&run))
            reinterpret_cast<ZLnkAction*>(ref)->GetActionId();
    }
}

ZIKLNKOBJ::SIKBoneCollision ZIKLNKOBJ::GetBoneCollision(const float* point, const float* direction)
{
    float local[3];
    vcpy(local, point);
    GetLocalPoint(local);
    int index = GetBoneFromPoint(local);
    SIKBoneCollision result;
    if (index != -1)
    {
        const SBoneDefinition* definitions = GetBoneDefinitions();
        result.bodyPart = definitions[index].BodyPart;
    }
    else
        result.bodyPart = BodyPart::Unassigned;
    result.positive = true;
    float axis[3];
    vcpy(axis, m_pBaseGeom->Mat());
    GetRootVect(axis);
    if (vdot(axis, direction) < 0.0f)
        result.positive = false;
    return result;
}

float ZIKLNKOBJ::GetOwnerMoveSpeed() const
{
    CCom data;
    ZGROUP* owner = m_pBaseGeom->GetOwner(true);
    owner->SendCommand(REH2_REGISTER_MESSAGE("MSG_CANMOVE", 703), &data, 0);
    float speed = 0.0f;
    data.GetVal("fcmpersecond", &speed);
    return speed;
}

void ZIKLNKOBJ::Reset()
{
    RemoveAllActions();
    ResetTargets();
    m_facing.Clear();
    m_flags = 0;
}

void ZIKLNKOBJ::GetRootCenter(float* matrix, float* position) const
{
    float root[3];
    GetIKBoneMatPos(0, matrix, root);
    vset(position, 0.0f, 115.0f, 0.0f);
    vadd(position, root);
    vset(matrix + 3, 0.0f, 1.0f, 0.0f);
    vcross(matrix, matrix + 6, matrix + 3);
    vnorm(matrix);
    vcross(matrix + 6, matrix + 3, matrix);
    vnorm(matrix + 6);
    GetRootMatPos(matrix, position);
}

void ZIKLNKOBJ::CalcShadowProjectPlane(float* plane, const float* matrix, const float* position) const
{
    if (!m_boneModifier->CalcShadowProjectPlane(this, plane, matrix, position))
        ZLNKOBJ::CalcShadowProjectPlane(plane, matrix, position);
}

void ZIKLNKOBJ::CalcTightCenSize(float* center, float* size) const
{
    if (!m_boneModifier->CalcTightCenSize(this, center, size))
        ZLNKOBJ::CalcTightCenSize(center, size);
}

inline void ZIKLNKOBJ::BeginHeadTarget(const float* matrix, const float* position, unsigned int geom)
{
    if (HeadBoneIndex() == -1 || NeckBoneIndex() == -1)
        return;
    m_head.SetMatPosGeom(matrix, position, geom);
    if (!(m_flags & HeadTarget) || m_head.Removing())
        m_head.SetTime(0.8f, false);
    m_flags |= HeadTarget;
}

void ZIKLNKOBJ::SetHeadTarget(unsigned int geom)
{
    if (!geom)
    {
        RemoveHeadTarget();
        return;
    }
    BeginHeadTarget(0, 0, geom);
}

void ZIKLNKOBJ::SetHeadTarget(const float* matrix, const float* position)
{
    BeginHeadTarget(matrix, position, 0);
}

void ZIKLNKOBJ::RemoveHeadTarget()
{
    if (!m_head.Removing())
        m_head.SetTime(0.8f, true);
}

void ZIKLNKOBJ::UpdateHead()
{
    if (!(m_flags & HeadTarget))
        return;
    float weight = m_head.GetTimePrc();
    m_head.CallBackIfTime(this);
    unsigned int geom = m_head.Geom();
    float point[3];
    if (geom)
    {
        ZGEOM* target = g_pSysInterface->m_engine->GeomRefToPtr(geom);
        // The Windows fallthrough assumes a nonzero reference resolves.
        if (target)
        {
            if (target->IsDerivedFrom(ZIKLNKOBJ::TypeID))
            {
                float root[9];
                static_cast<ZIKLNKOBJ*>(target)->GetRootCenter(root, point);
                vaddscalar(point, root + 3, 40.0f);
            }
            else
            {
                OriginInRoot(point, target);
            }
            GetLocalPoint(point);
        }
    }
    else
    {
        float* position = m_head.Pos();
        if (!position)
            return;
        vcpy(point, position);
    }
    if (!InCutSequence())
        m_boneModifier->SetHeadTarget(weight, point);
}

void ZIKLNKOBJ::ForceFacing(const float* target)
{
    float position[3], direction[3], matrix[9];
    OriginInRoot(position, this);
    vsub(direction, target, position);
    direction[1] = 0.0f;
    vneg(direction);
    createmat(matrix, direction, 0);
    MoveToMatPos(matrix, position);
}

void ZIKLNKOBJ::SetFacingTarget(unsigned int geom, float time, ZTARGET::CallBack callback)
{
    if (m_facingDisabled)
        return;
    if (!m_facing.Removing() && m_facing.Geom() == geom)
        return;
    m_facing.SetMatPosGeom(0, 0, geom);
    m_facing.SetCallBack(callback);
    if (!(m_flags & FacingTarget) || m_facing.Removing())
        m_facing.SetTime(time, false);
    m_flags |= FacingTarget;
}

void ZIKLNKOBJ::RemoveFacingTarget(float, ZTARGET::CallBack callback)
{
    if (m_facingDisabled)
        return;
    m_facing.CallBackAndRemove(this);
    m_facing.SetCallBack(callback);
    m_flags &= ~FacingTarget;
    m_facing.SetTime(0.0f, true);
    UpdateFacing();
}

void ZIKLNKOBJ::UpdateFacing()
{
    if (!(m_flags & FacingTarget))
        return;
    unsigned int geom = m_facing.Geom();
    if (!geom)
        return;
    ZGEOM* target = g_pSysInterface->m_engine->GeomRefToPtr(geom);
    if (!target)
        return;
    if (CheckBoneMotion(0) && !(GetBoneControl(0) & ZBoneAnim::AllowFacing))
        return;
    float point[3];
    OriginInLocal(point, target, this);

    float distance = sqrt(point[0] * point[0] + (point[1] * point[1] + point[2] * point[2]));
    float speed = 1.0f;
    if (distance < 200.0f)
    {
        if (distance < 100.0f)
            speed = 2.0f;
        else
            speed = 1.0f + (1.0f - (distance - 100.0f) * 0.01f);
    }
    float angle = GetAngle(-point[2], -point[0]);
    if (angle > 3.14159265f)
        angle -= 6.28318531f;

    AnimHeader* anim;
    if (angle > 2.61799383f || angle < -2.61799383f)
        anim = m_turnAround;
    else if (angle > 1.17809725f)
        anim = m_turnPositive;
    else if (angle > 0.39269909f)
        anim = m_turnSmallPositive;
    else if (angle < -1.17809725f)
        anim = m_turnNegative;
    else if (angle < -0.39269909f)
        anim = m_turnSmallNegative;
    else
        return;
    if (anim)
        ActivateAnimSegment(anim, ZBoneAnim::StartNow, 0.0f, -1.0f, speed);
}

void ZIKLNKOBJ::DisableFacing()
{
    RemoveFacingTarget(0.0f, 0);
    m_facingDisabled = true;
}

void ZIKLNKOBJ::EnableFacing()
{
    m_facingDisabled = false;
}

bool ZIKLNKOBJ::DisplayGround(bool display)
{
    return DisplayBone(0, display);
}

void ZIKLNKOBJ::PushState()
{
    m_savedFlags = m_flags;
    m_flags &= ~IKEnabled;
    ZLNKOBJ::PushState();
}

void ZIKLNKOBJ::PopState()
{
    if (m_savedFlags & IKEnabled)
        EnableIK();
    else
        DisableIK();
    ZLNKOBJ::PopState();
}

void ZIKLNKOBJ::MoveToMatPos(const float* matrix, const float* position)
{
    Parent()->SetRootTM(matrix, position);
}

void ZIKLNKOBJ::EnableIK()
{
    m_flags |= IKEnabled;
}

void ZIKLNKOBJ::DisableIK()
{
    m_flags &= ~IKEnabled;
}

void ZIKLNKOBJ::GetFocalPoint(float* point)
{
    vset(point, 0.0f, m_focalHeight, 0.0f);
    GetRootPoint(point);
}

void ZIKLNKOBJ::ClassFrameUpdate()
{
    UpdateTargets();
    ZLNKOBJ::ClassFrameUpdate();
}

AnimHeader* ZIKLNKOBJ::FindBestAnim(const char* name) const
{
    return GetAnim(name);
}

void ZIKLNKOBJ::CalcAnimRemapNames()
{
    m_turnAround = FindBestAnim("Turn_180_Quick");
    m_turnPositive = FindBestAnim("Turn_90_Quick_Right");
    m_turnNegative = FindBestAnim("Turn_90_Quick_Left");
    m_turnSmallPositive = FindBestAnim("Turn_45_Quick_Right");
    m_turnSmallNegative = FindBestAnim("Turn_45_Quick_Left");
}

void ZIKLNKOBJ::ClassInit()
{
    const ZBaseGeom* geom = Parent()->m_pBaseGeom;
    while (geom)
    {
        const_cast<ZBaseGeom*>(geom)->SetControl(0, 0x2001d);
        Parent()->RecurGetNext(&geom);
    }
    ZLNKOBJ::ClassInit();
    if (g_pSysInterface->m_sound)
    {
        m_defaultMaterial = g_pSysInterface->m_sound->FindMaterial("default");
        m_shoeMaterial = g_pSysInterface->m_sound->FindMaterial("shoe");
        m_groundMaterial = m_defaultMaterial;
    }
    ZLIST* objects = FindNamedList("TrackLinkObjects");
    objects->AddGeom(this);
    CalcAnimRemapNames();
    float position[3];
    GetIKBonePos(HeadBoneIndex(), position);
    m_focalHeight = position[1] + 40.0f;
}

void ZIKLNKOBJ::CopyGeometryFrom(ZGEOM* source)
{
    ZLNKOBJ::CopyGeometryFrom(source);
    UpdateGeometry(true);
}

void ZIKLNKOBJ::UpdateTargets()
{
    UpdateFacing();
    UpdateHead();
}

void ZIKLNKOBJ::ResetTargets()
{
}

void ZIKLNKOBJ::RemoveTargets()
{
}

void ZIKLNKOBJ::ClassInit2()
{
    ZGEOM::ClassInit2();
    ZLIST* objects = FindNamedList("TrackLinkObjects");
    if (!objects)
        ModuleDebugBreak();
    objects->AddNotifyGeom(g_pSysInterface->m_engine->GeomPtrToRef(this),
        m_onAdd, m_onRemove);
}

bool ZIKLNKOBJ::CanPlayAnimSegment(AnimHeader* anim, float, float, const float* matrix,
                                   const float* position, float, float)
{
    float start[3], end[3], direction[3];
    vmmul(direction, anim->CycleDist, matrix);
    direction[1] = 0.0f;
    float length = vlen(direction);
    if (length < 0.01f)
        return true;
    length += 30.0f;
    vsetlen(direction, length);
    vcpy(start, position);
    vadd(end, start, direction);
    unsigned int steps = (unsigned int)(length * 0.04f + 1.0f);
    float step[3], axes[9], center[3], size[3];
    vscalar(step, direction, 1.0f / steps);
    createmat(axes, direction, 0);
    vscalar(center, direction, 0.5f);
    vadd(center, start);
    center[1] += 90.0f;
    vset(size, 30.0f, steps * 25 + 90, length * 0.5f);
    char buffer[0x18000];
    ZCollisionBox* box = g_pSysInterface->m_renderer->m_collision->LockCollisionBox(
        buffer, sizeof(buffer));
    box->SetBox(axes, center, size);
    box->GetStrips(GeomCollision::Hero);
    float point[3], down[3] = {0.0f, -50.0f, 0.0f};
    vcpy(point, start);
    point[1] += 25.0f;
    float highest = point[1];
    SExtendedImpactInfo impact;
    for (unsigned int i = 0; i != steps + 1; ++i)
    {
        impact.fPercent = 1.0f;
        if (!box->CalcLineCollision(&impact, point, down, false))
        {
            float failed[3];
            vadd(failed, point, down);
            g_pSysInterface->m_renderer->m_collision->UnlockCollisionBox(box);
            return false;
        }
        point[1] = impact.vPosition[1] + 25.0f;
        if (highest < point[1])
            highest = point[1];
        vadd(point, step);
    }
    center[1] = highest + 115.0f;
    size[1] = 65.0f;
    if (box->CheckBoxCollision(axes, center, size))
    {
        g_pSysInterface->m_renderer->m_collision->UnlockCollisionBox(box);
        return false;
    }
    g_pSysInterface->m_renderer->m_collision->UnlockCollisionBox(box);
    return true;
}

SREF ZIKLNKOBJ::PlaySoundFootStep(bool right)
{
    if (!g_pSysInterface->m_sound || !m_shoeMaterial)
        return 0;
    float matrix[9], position[3];
    if (m_useToeBones)
    {
        if (right)
            GetIKBoneMatPos(RToeBoneIndex(), matrix, position);
        else
            GetIKBoneMatPos(LToeBoneIndex(), matrix, position);
    }
    else
    {
        mcpy(matrix, m_pBaseGeom->Mat());
        vcpy(position, m_pBaseGeom->Pos());
    }
    vaddscalar(position, matrix, 10.0f);
    int wave = g_pSysInterface->m_sound->GetMapping(GetGroundIdx(), m_shoeMaterial);
    if (!wave)
        return 0;
    if (m_notifyFootstep)
        return static_cast<ZGROUP*>(Parent())->AddSound3d(matrix, position, wave, SoundEvent::FootStep,
            g_pSysInterface->m_engine->GeomPtrToRef(this), 0);
    return static_cast<ZGROUP*>(Parent())->AddSound3d(matrix, position, wave, SoundEvent::Suppress, 0, 0);
}

SREF ZIKLNKOBJ::PlaySoundSpeech(unsigned int wave, unsigned int event, int pitch)
{
    if (!g_pSysInterface->m_sound)
        return 0;
    if (m_speech)
    {
        DeleteSoundObject(m_speech);
        m_speech = 0;
    }
    float matrix[9], position[3];
    GetIKBoneMatPos(HeadBoneIndex(), matrix, position);
    m_speech = static_cast<ZGROUP*>(Parent())->AddSound3d(matrix, position, wave, event,
        g_pSysInterface->m_engine->GeomPtrToRef(this), 0);
    ZSoundObject* sound = REH2_RESOLVE_SOUND(m_speech);
    if (sound)
    {
        sound->m_group = SoundGroup::Speech;
        sound->SetPitch(pitch);
        int index = sound->m_wave;
        if (g_pSysInterface->m_sound->IsWave(index))
        {
            sound->m_volume = 80.0f;
            sound->SetMinDistance(1.5f);
        }
    }
    return m_speech;
}

SREF ZIKLNKOBJ::PlaySoundAtFoot(unsigned int wave)
{
    if (g_pSysInterface->m_sound && wave)
        return static_cast<ZGROUP*>(Parent())->AddSound3d(m_pBaseGeom->Mat(), m_pBaseGeom->Pos(),
            wave, 0, 0, 0);
    return 0;
}

bool ZIKLNKOBJ::ShouldEmitFootDust() const
{
    if (!m_footDust || !m_nextDust.secs || !(m_pBaseGeom->Control() & BaseGeomControl::InDrawSet) ||
        m_boneModifier->GetDepth() > 2000.0f)
        return false;
    return true;
}

void ZIKLNKOBJ::UpdateFootDust()
{
    if (!ShouldEmitFootDust())
        m_nextDust = g_pSysInterface->m_frameTime;
    else
    {
        TIMETYPE next = m_nextDust;
        while (g_pSysInterface->m_frameTime.secs > next.secs)
        {
            EmitFootDustParticle(next);
            m_nextDust.secs += TIMETYPE::FromSeconds(m_dustInterval).secs;
            next.secs = m_nextDust.secs;
        }
    }
}

void ZIKLNKOBJ::EmitFootDustParticle(TIMETYPE time)
{
    ZParticleTemplate* particle = static_cast<ZParticleTemplate*>(
        g_pSysInterface->m_engine->GeomRefToPtr(m_footDust));
    if (particle)
    {
        REF ref;
        unsigned int index;
        particle->GetController(&ref, &index);
        ZParticleController* controller = ParticleController(ref);
        float position[3], velocity[3];
        GetIKBonePos(RToeBoneIndex(), position);
        // Keep only the toe height before transforming to root space.
        position[0] = position[2] = 0.0f;
        GetRootPoint(position);
        velocity[0] = (g_pSysInterface->FRand(REH2_SOURCE_FILE, 1339) - 0.5f) * 200.0f;
        velocity[1] = 5.0f;
        velocity[2] = (g_pSysInterface->FRand(REH2_SOURCE_FILE, 1339) - 0.5f) * 200.0f;
        controller->CreateParticle(index, position, velocity, time, time);
    }
}
