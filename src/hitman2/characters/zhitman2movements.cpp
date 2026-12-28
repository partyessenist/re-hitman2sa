#include "hitman2/characters/zhitman2movements.h"
#include "engine/zstdlib/zbonecontrol.h"
#include "hitman2/characters/zhitman2.h"
#include <string.h>
#include "engine/geomsbase/zshape.h"
#include "engine/geomsbase/zroom.h"
#include "engine/geomsbase/zstdobj.h"
#include "engine/drawing/zcollisionbox.h"
#include "engine/enginedata/enginedatabase.h"
#include "engine/enginedata/savegame.h"
#include "engine/enginedata/loadgame.h"
#include "engine/geomsbase/zgeom_inline.h"
#include "engine/geomsbase/zlist_inline.h"
#include "engine/shared/vehicles/car.h"
#include "engine/system/sysinterface.h"
#include "engine/system/cconfiguration.h"
#include "engine/geomsbase/zsndobj.h"
#include "engine/timetype_math.inl"
#include "engine/zstdlib/zstring.h"
#include "engine/zstdlib/zanimfile.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zmath_inline.h"
#include "engine/geomsextend/zmovement_inline.h"
#include "engine/geomsextend/zbonemotion.h"

ZHM2MovementBaseMove::ZHM2MovementBaseMove(ZHITMAN2* player, ZMOVEMENTS id)
    : ZMovementBaseMove(player, id)
{
    m_owner = player;
}

ZHM2MovementBaseMove::~ZHM2MovementBaseMove()
{
}

bool ZHM2MovementBaseMove::Save(ZSaveGame* game)
{
    ZMovementBaseMove::Save(game);
    m_crouch.Save(game);
    return true;
}

bool ZHM2MovementBaseMove::Load(ZLoadGame* game)
{
    ZMovementBaseMove::Load(game);
    m_crouch.Load(game);
    return true;
}

bool ZHM2MovementBaseMove::WantControl(const float*, const float*, const float*)
{
    int flags = m_player->m_flags;
    if (!(flags & MoveLean))
    {
        if (flags & MoveTravel)
            return true;
        if ((m_owner->m_hm2Movement & HM2Crouch) && (flags & MoveWalk))
            return true;
        return m_owner->m_turnSign ? true : false;
    }
    return false;
}

inline bool ZHM2MovementBaseMove::PrepareDimensions(ZHITMAN2* const& owner,
    int flags, unsigned int state, float* size, const float* oldSize)
{
    vset(size, 40.0f, 95.0f, 40.0f);
    if (state & HM2Crouch)
        size[1] = 60.0f;
    else if (flags & MoveSneak)
        size[1] = 82.0f;
    if (size[0] == oldSize[0] && size[1] == oldSize[1] && size[2] == oldSize[2])
    {
        owner->m_lastMoveFlags = flags;
        owner->m_lastHM2Movement = state;
        return false;
    }
    return true;
}

inline void ZHM2MovementBaseMove::ApplyDimensions(ZHITMAN2* const& owner, bool blocked, int flags, unsigned int state)
{
    if (blocked)
    {
        if (owner->m_lastHM2Movement & HM2Crouch)
            owner->m_blockedPose |= HM2KeepCrouch;
        else if (owner->m_lastMoveFlags & MoveSneak)
            owner->m_blockedPose |= HM2KeepSneak;
        else
            owner->m_blockedPose = 0;
    }
    else
    {
        owner->m_blockedPose = 0;
        owner->m_lastMoveFlags = flags;
        owner->m_lastHM2Movement = state;
    }
}

static inline bool CheckDimensions(const ZMovementBase* active, float* adjusted, float* size,
                                   const float* position, const float* oldSize)
{
    vcpy(adjusted, position);
    adjusted[1] += size[1] - oldSize[1];
    adjusted[1] += 1.0f;
    float matrix[9];
    mreset(matrix);
    return active->m_collision->CheckSphereCollision(matrix, adjusted, size);
}

bool ZHM2MovementBaseMove::ChangeDimensions(float* adjusted, float* size, const float* position,
    const float* oldSize) const
{
    int flags = m_player->m_flags;
    unsigned int state = m_owner->m_hm2Movement;
    if (!PrepareDimensions(m_owner, flags, state, size, oldSize))
        return false;
    bool blocked = CheckDimensions(this, adjusted, size, position, oldSize);
    ApplyDimensions(m_owner, blocked, flags, state);
    return !blocked;
}

// The truck guide and ordinary movement use the same animation lists, but the
// guide writes the active entry and stop speed into its own base object.
static inline void StrafeAnim(ZMovementBaseMove* active, ZAnimDefsList* list, int flags,
    const float* matrix, float* move)
{
    if (flags & MoveStrafeLeft)
    {
        active->m_current = list->GetAnim(ANIMTYPE_LEFT);
        vadd(move, matrix + 6);
    }
    else if (flags & MoveStrafeRight)
    {
        active->m_current = list->GetAnim(ANIMTYPE_RIGHT);
        vsub(move, matrix + 6);
    }
}

static inline void WalkAnim(ZMovementBaseMove* active, ZAnimDefsList* list, int flags,
    const float* matrix, float* move)
{
    if (flags & MoveBackward)
    {
        if (flags & MoveStrafeLeft)
            active->m_current = list->GetAnim(ANIMTYPE_BACKWARD_LEFT);
        else if (flags & MoveStrafeRight)
            active->m_current = list->GetAnim(ANIMTYPE_BACKWARD_RIGHT);
        else
        {
            active->m_current = list->GetAnim(ANIMTYPE_BACKWARD);
            if (flags & MoveStairsUp)
                active->m_current = list->GetAnim(ANIMTYPE_BACKWARD_STAIRS_UP);
            else if (flags & MoveStairsDown)
                active->m_current = list->GetAnim(ANIMTYPE_BACKWARD_STAIRS_DOWN);
        }
        vadd(move, matrix);
    }
    else
    {
        if (flags & MoveStrafeLeft)
            active->m_current = list->GetAnim(ANIMTYPE_FORWARD_LEFT);
        else if (flags & MoveStrafeRight)
            active->m_current = list->GetAnim(ANIMTYPE_FORWARD_RIGHT);
        else
        {
            active->m_current = list->GetAnim(ANIMTYPE_FORWARD);
            if (flags & MoveStairsUp)
                active->m_current = list->GetAnim(ANIMTYPE_STAIRS_UP);
            else if (flags & MoveStairsDown)
                active->m_current = list->GetAnim(ANIMTYPE_STAIRS_DOWN);
        }
        vsub(move, matrix);
    }
}

static inline void RunAnim(ZMovementBaseMove* active, ZHM2MovementBaseMove* base, unsigned int state, int flags,
    const float* matrix, float* move)
{
    if (!(state & HM2RunLeft) && !(state & HM2RunRight))
    {
        if (flags & MoveBackward)
        {
            if (flags & MoveStrafeLeft)
                active->m_current = &base->m_runBack[0];
            else if (flags & MoveStrafeRight)
                active->m_current = &base->m_runBack[1];
            else
                active->m_current = &base->m_runDefs[3];
            vadd(move, matrix);
        }
        else
        {
            if (flags & MoveStrafeLeft)
                active->m_current = &base->m_runDefs[1];
            else if (flags & MoveStrafeRight)
                active->m_current = &base->m_runDefs[2];
            else
            {
                active->m_current = &base->m_runDefs[0];
                if (flags & MoveStairsUp)
                    active->m_current = &base->m_runDefs[4];
                else if (flags & MoveStairsDown)
                    active->m_current = &base->m_runDefs[5];
            }
            vsub(move, matrix);
        }
    }
    else if (state & HM2RunLeft)
    {
        active->m_current = &base->m_runStrafe[0];
        vadd(move, matrix + 6);
    }
    else if (state & HM2RunRight)
    {
        active->m_current = &base->m_runStrafe[1];
        vsub(move, matrix + 6);
    }
}

static inline void StopRun(ZMovementBaseMove* active, float& speed, float elapsed,
    const float* matrix, float* move)
{
    if (elapsed < 0.4f)
    {
        float phase = elapsed * 2.5f;
        vsub(move, matrix);
        speed = (1.0f - phase * phase) * active->m_runDefs[0].speed;
    }
    else
    {
        vset(move, 0.0f, 0.0f, 0.0f);
        speed = 1.0f;
    }
}

void ZHM2MovementBaseMove::CalcNewSpeed(const float* matrix, const float*, float* move, float* turn)
{
    int flags = m_player->m_flags;
    unsigned int state = m_owner->m_hm2Movement;
    vset(move, 0.0f, 0.0f, 0.0f);
    vset(turn, 0.0f, 0.0f, 0.0f);
    float speed = m_owner->m_turnSpeed * (3.14159265f / 180.0f);
    m_current = 0;
    if (flags & MoveTurnLeft)
        turn[1] = -speed;
    else if (flags & MoveTurnRight)
        turn[1] = speed;
    // The original checks both conditions even though the current entry was just cleared.
    if (m_owner->m_turnSign || bool(m_owner->IsDraggingBody()))
        m_current = 0;

    ZAnimDefsList* list = GetActiveWalkDefsList();
    StrafeAnim(this, list, flags, matrix, move);
    if (flags & MoveWalk)
        WalkAnim(this, list, flags, matrix, move);
    else if (flags & MoveRun)
        RunAnim(this, this, state, flags, matrix, move);
    else if (flags & MoveStopRun)
    {
        float elapsed = (FrameTime() - m_owner->m_moveStart).secs * (1.0f / 1024.0f);
        StopRun(this, m_runStop.speed, elapsed, matrix, move);
        m_current = &m_runStop;
    }

    float length = 1.0f;
    if (m_current)
        length = m_current->speed;
    vsetlen(move, length);
}

template<class Movement>
inline void SelectTurnDefs(Movement* active, ZHM2MovementBaseMove* movement, int sign)
{
    if (sign < 0)
    {
        if (active->Owner()->IsSneaking())
            active->m_current = &movement->m_sneakTurns[0];
        else if (active->Owner()->QuietDoorFlags())
            active->m_current = &movement->m_crouchDefs[2];
        else if (bool(active->Owner()->IsDraggingBody()))
            active->m_current = &movement->m_dragTurns[0];
        else
            active->m_current = &movement->m_turnDefs[0];
    }
    else
    {
        if (active->Owner()->IsSneaking())
            active->m_current = &movement->m_sneakTurns[1];
        else if (active->Owner()->QuietDoorFlags())
            active->m_current = &movement->m_crouchDefs[1];
        else if (bool(active->Owner()->IsDraggingBody()))
            active->m_current = &movement->m_dragTurns[1];
        else
            active->m_current = &movement->m_turnDefs[1];
    }
}

static inline float MovementPhase(const TIMETYPE& time, const TIMETYPE& start)
{
    float elapsed = (time - start).secs * (1.0f / 1024.0f);
    return elapsed * (1.0f / 1.2f);
}

template<class Movement>
inline float ActiveMoveAnim(Movement* active, ZHM2MovementBaseMove* base, AnimHeader** anim,
    const float* matrix, const float* position, const float* newMatrix, const float* newPosition)
{
    if (!active->m_current)
    {
        SelectTurnDefs(active, base, active->Owner()->TurnSign());
        *anim = active->m_current->anim;
        active->m_animTime = 1.0f - active->Owner()->TurnAngle() * (2.0f / 3.14159265f);
        return active->m_animTime;
    }
    float phase = active->ZMovementBaseMove::GetActiveAnim(anim, matrix, position, newMatrix, newPosition);
    if (active->m_player->IsMoveBlocked(*anim, matrix, position, newMatrix, newPosition))
        *anim = base->GetAmbientAnim(&phase);
    return phase;
}

float ZHM2MovementBaseMove::GetActiveAnim(AnimHeader** anim, const float* matrix, const float* position,
    const float* newMatrix, const float* newPosition)
{
    if ((m_player->m_flags & MoveStopRun) && !(m_player->m_flags & MoveWalk))
    {
        *anim = m_current->anim;
        return MovementPhase(FrameTime(), m_owner->m_moveStart);
    }
    return ActiveMoveAnim(this, this, anim, matrix, position, newMatrix, newPosition);
}

AnimHeader* ZHM2MovementBaseMove::GetAmbientAnim(float* phase)
{
    AnimHeader* anim = m_ambient[0].anim;
    if (m_owner->IsSneaking())
        anim = m_ambient[2].anim;
    else if (bool(m_owner->IsDraggingBody()))
        anim = m_ambient[1].anim;
    else if (m_owner->QuietDoorFlags())
        anim = m_ambient[3].anim;
    if (anim)
    {
        float ticks = g_pSysInterface->m_frameTime.secs;
        float time = ticks / 1024.0f;
        unsigned int frames = (unsigned int)anim->AnimEnd - anim->AnimStart;
        *phase = FloatRemainder(time * 25.0f / frames, 1.0f);
    }
    return anim;
}

ZAnimDefsList* ZHM2MovementBaseMove::GetActiveWalkDefsList()
{
    ZAnimDefsList* list = &m_walk;
    if ((m_owner->m_hm2Movement & HM2Crouch) || (m_owner->m_blockedPose & HM2KeepCrouch))
        list = &m_crouch;
    if (!m_player->GetDialog() && ((m_player->m_flags & MoveSneak) ||
        (m_owner->m_blockedPose & HM2KeepSneak)))
        list = &m_sneak;
    if (m_player->m_flags & MoveDragBody)
        list = &m_drag;
    return list;
}

void ZHM2MovementBaseMove::GetAnims()
{
    ZMovementBaseMove::GetAnims();

    m_walkDiagonals[0].anim = FindBestAnim("Walk_Forward_45Deg_Left");
    m_walkDiagonals[1].anim = FindBestAnim("Walk_Forward_45Deg_Right");
    m_walkDiagonals[3].anim = FindBestAnim("Walk_Backward_45Deg_Left");
    m_walkDiagonals[2].anim = FindBestAnim("Walk_Backward_45Deg_Right");
    GetSettingsFromAnim(&m_walkDiagonals[0]);
    GetSettingsFromAnim(&m_walkDiagonals[1]);
    GetSettingsFromAnim(&m_walkDiagonals[3]);
    GetSettingsFromAnim(&m_walkDiagonals[2]);
    m_walk.Add(&m_walkDiagonals[0], ANIMTYPE_FORWARD_LEFT, 1.0f);
    m_walk.Add(&m_walkDiagonals[1], ANIMTYPE_FORWARD_RIGHT, 1.0f);
    m_walk.Add(&m_walkDiagonals[3], ANIMTYPE_BACKWARD_LEFT, 1.0f);
    m_walk.Add(&m_walkDiagonals[2], ANIMTYPE_BACKWARD_RIGHT, 1.0f);
    m_walk.Add(&m_walkDefs[4], ANIMTYPE_STAIRS_UP, 1.0f);
    m_walk.Add(&m_walkDefs[5], ANIMTYPE_STAIRS_DOWN, 1.0f);
    m_walk.Add(&m_walkDefs[1], ANIMTYPE_BACKWARD_STAIRS_UP, 1.0f);
    m_walk.Add(&m_walkDefs[1], ANIMTYPE_BACKWARD_STAIRS_DOWN, 1.0f);

    m_runStrafe[0].anim = FindBestAnim("Run_Strafe_Left");
    m_runStrafe[1].anim = FindBestAnim("Run_Strafe_Right");
    m_runDefs[1].anim = FindBestAnim("Run_Forward_45Deg_Left");
    m_runDefs[2].anim = FindBestAnim("Run_Forward_45Deg_Right");
    m_runStop.anim = FindBestAnim("Run_Stop");
    m_runBack[0].anim = FindBestAnim("Run_Backward_45Deg_Left");
    m_runBack[1].anim = FindBestAnim("Run_Backward_45Deg_Right");
    GetSettingsFromAnim(&m_runStrafe[0]);
    GetSettingsFromAnim(&m_runStrafe[1]);
    GetSettingsFromAnim(&m_runDefs[1]);
    GetSettingsFromAnim(&m_runDefs[2]);
    GetSettingsFromAnim(&m_runStop);
    GetSettingsFromAnim(&m_runBack[0]);
    GetSettingsFromAnim(&m_runBack[1]);

    m_sneakDiagonals[0].anim = FindBestAnim("Sneak_Forward_45Deg_Left");
    m_sneakDiagonals[1].anim = FindBestAnim("Sneak_Forward_45Deg_Right");
    m_sneakDiagonals[2].anim = FindBestAnim("Sneak_Backward_45Deg_Right");
    m_sneakDiagonals[3].anim = FindBestAnim("Sneak_Backward_45Deg_Left");
    m_sneakTurns[1].anim = FindBestAnim("Sneak_Turn90_Right");
    m_sneakTurns[0].anim = FindBestAnim("Sneak_Turn90_Left");
    GetSettingsFromAnim(&m_sneakTurns[0]);
    GetSettingsFromAnim(&m_sneakTurns[1]);
    GetSettingsFromAnim(&m_sneakDiagonals[0]);
    GetSettingsFromAnim(&m_sneakDiagonals[1]);
    GetSettingsFromAnim(&m_sneakDiagonals[2]);
    GetSettingsFromAnim(&m_sneakDiagonals[3]);
    m_sneak.Add(&m_sneakDiagonals[0], ANIMTYPE_FORWARD_LEFT, 1.0f);
    m_sneak.Add(&m_sneakDiagonals[1], ANIMTYPE_FORWARD_RIGHT, 1.0f);
    m_sneak.Add(&m_sneakDiagonals[2], ANIMTYPE_BACKWARD_RIGHT, 1.0f);
    m_sneak.Add(&m_sneakDiagonals[3], ANIMTYPE_BACKWARD_LEFT, 1.0f);
    m_sneak.Add(&m_sneakDefs[0], ANIMTYPE_STAIRS_UP, 1.0f);
    m_sneak.Add(&m_sneakDefs[0], ANIMTYPE_STAIRS_DOWN, 1.0f);
    m_sneak.Add(&m_sneakDefs[1], ANIMTYPE_BACKWARD_STAIRS_UP, 1.0f);
    m_sneak.Add(&m_sneakDefs[1], ANIMTYPE_BACKWARD_STAIRS_DOWN, 1.0f);

    m_crouchDefs[0].anim = FindBestAnim("Crouch_Forward");
    m_crouchDefs[2].anim = FindBestAnim("Crouch_Turn90_Left");
    m_crouchDefs[1].anim = FindBestAnim("Crouch_Turn90_Right");
    m_crouchDefs[3].anim = FindBestAnim("Crouch_Strafe_Left");
    m_crouchDefs[4].anim = FindBestAnim("Crouch_Strafe_Right");
    m_crouchDefs[5].anim = FindBestAnim("Crouch_Backwards");
    m_crouchDefs[6].anim = FindBestAnim("Crouch_Forward_45Deg_Left");
    m_crouchDefs[7].anim = FindBestAnim("Crouch_Forward_45deg_Right");
    m_crouchDefs[8].anim = FindBestAnim("Crouch_Backward_45deg_Right");
    m_crouchDefs[9].anim = FindBestAnim("Crouch_Backward_45deg_Left");
    GetSettingsFromAnim(&m_crouchDefs[0]);
    GetSettingsFromAnim(&m_crouchDefs[5]);
    GetSettingsFromAnim(&m_crouchDefs[2]);
    GetSettingsFromAnim(&m_crouchDefs[1]);
    GetSettingsFromAnim(&m_crouchDefs[3]);
    GetSettingsFromAnim(&m_crouchDefs[4]);
    GetSettingsFromAnim(&m_crouchDefs[6]);
    GetSettingsFromAnim(&m_crouchDefs[7]);
    GetSettingsFromAnim(&m_crouchDefs[8]);
    GetSettingsFromAnim(&m_crouchDefs[9]);
    m_crouch.Add(&m_crouchDefs[0], ANIMTYPE_FORWARD, 1.0f);
    m_crouch.Add(&m_crouchDefs[6], ANIMTYPE_FORWARD_LEFT, 1.0f);
    m_crouch.Add(&m_crouchDefs[7], ANIMTYPE_FORWARD_RIGHT, 1.0f);
    m_crouch.Add(&m_crouchDefs[3], ANIMTYPE_LEFT, 1.0f);
    m_crouch.Add(&m_crouchDefs[4], ANIMTYPE_RIGHT, 1.0f);
    m_crouch.Add(&m_crouchDefs[5], ANIMTYPE_BACKWARD, 1.0f);
    m_crouch.Add(&m_crouchDefs[8], ANIMTYPE_BACKWARD_RIGHT, 1.0f);
    m_crouch.Add(&m_crouchDefs[9], ANIMTYPE_BACKWARD_LEFT, 1.0f);
    m_crouch.Add(&m_crouchDefs[0], ANIMTYPE_STAIRS_UP, 1.0f);
    m_crouch.Add(&m_crouchDefs[0], ANIMTYPE_STAIRS_DOWN, 1.0f);
    m_crouch.Add(&m_crouchDefs[5], ANIMTYPE_BACKWARD_STAIRS_UP, 1.0f);
    m_crouch.Add(&m_crouchDefs[5], ANIMTYPE_BACKWARD_STAIRS_DOWN, 1.0f);

    m_dragDiagonals[0].anim = FindBestAnim("Drag_Forward_45Deg_Left");
    m_dragDiagonals[1].anim = FindBestAnim("Drag_Forward_45Deg_Right");
    m_dragDiagonals[2].anim = FindBestAnim("Drag_Backward_45Deg_Right");
    m_dragDiagonals[3].anim = FindBestAnim("Drag_Backward_45Deg_Left");
    m_dragTurns[0].anim = FindBestAnim("Drag_Left*");
    m_dragTurns[1].anim = FindBestAnim("Drag_Right*");
    GetSettingsFromAnim(&m_dragDiagonals[0]);
    GetSettingsFromAnim(&m_dragDiagonals[1]);
    GetSettingsFromAnim(&m_dragDiagonals[2]);
    GetSettingsFromAnim(&m_dragDiagonals[3]);
    m_drag.Add(&m_dragDiagonals[0], ANIMTYPE_FORWARD_LEFT, 1.0f);
    m_drag.Add(&m_dragDiagonals[1], ANIMTYPE_FORWARD_RIGHT, 1.0f);
    m_drag.Add(&m_dragDiagonals[2], ANIMTYPE_BACKWARD_RIGHT, 1.0f);
    m_drag.Add(&m_dragDiagonals[3], ANIMTYPE_BACKWARD_LEFT, 1.0f);
    m_drag.Add(&m_dragDefs[0], ANIMTYPE_STAIRS_UP, 1.0f);
    m_drag.Add(&m_dragDefs[0], ANIMTYPE_STAIRS_DOWN, 1.0f);
    m_drag.Add(&m_dragDefs[1], ANIMTYPE_BACKWARD_STAIRS_UP, 1.0f);
    m_drag.Add(&m_dragDefs[1], ANIMTYPE_BACKWARD_STAIRS_DOWN, 1.0f);

    m_ambient[0].anim = FindBestAnim("Stand_Do_Nothing");
    m_ambient[1].anim = FindBestAnim("Drag_Ambient");
    m_ambient[2].anim = FindBestAnim("Sneak_Ambient");
    m_ambient[3].anim = FindBestAnim("Crouch_Ambient");
}

ZHM2MovementStand::ZHM2MovementStand(ZHITMAN2* player, ZMOVEMENTS id)
    : ZMovementStand(player, id)
{
    m_owner = player;
    m_returnRight = false;
    m_returnLeft = false;
    m_distance = 0.0f;
}

ZHM2MovementStand::~ZHM2MovementStand()
{
}

bool ZHM2MovementStand::WantControl(const float* matrix, const float* position, const float* speed)
{
    int flags = m_player->m_flags;
    if (m_owner->m_turnSign)
        return false;
    if (m_returnRight || m_returnLeft)
        return true;
    if ((m_owner->m_hm2Movement & HM2Crouch) && !(flags & MoveWalk))
        return true;
    if (flags & MoveStopRun)
        return false;
    if ((flags & MoveLeanLeft) || (flags & MoveLeanRight))
    {
        m_blocked = CheckLean(matrix, position, speed);
        if (!m_blocked)
        {
            if (m_owner->m_modes[0] != ZHITMAN2::FirstPerson)
                m_owner->m_cameraToggleBlocked = true;
            if (flags & MoveLeanLeft)
                m_owner->m_cameraPose = ZHITMAN2::CameraLeanLeft;
            else
                m_owner->m_cameraPose = ZHITMAN2::CameraLeanRight;
            return true;
        }
        return false;
    }
    if ((m_owner->m_lastMoveFlags & MoveLeanShoot) && !(flags & MoveLeanShoot))
    {
        if (m_owner->m_lastMoveFlags & MoveLeanRight)
            m_returnRight = true;
        else if (m_owner->m_lastMoveFlags & MoveLeanLeft)
            m_returnLeft = true;
        m_owner->m_leanStart = g_pSysInterface->m_frameTime;
        return true;
    }
    if (flags & MoveSneak)
        return true;
    m_distance = 0.0f;
    m_blocked = false;
    m_owner->m_cameraToggleBlocked = false;
    return ZMovementBase::WantControl(matrix, position, speed);
}

int ZHM2MovementStand::GetLeanActive()
{
    if (!m_blocked && (m_player->m_flags & MoveLean))
        return 1;
    return 0;
}

bool ZHM2MovementStand::ChangeDimensions(float* adjusted, float* size, const float* position,
    const float* oldSize) const
{
    int flags = m_player->m_flags;
    unsigned int state = m_owner->m_hm2Movement;
    if (!ZHM2MovementBaseMove::PrepareDimensions(m_owner, flags, state, size, oldSize))
        return false;
    bool blocked = CheckDimensions(this, adjusted, size, position, oldSize);
    ZHM2MovementBaseMove::ApplyDimensions(m_owner, blocked, flags, state);
    return !blocked;
}

inline float ZHM2MovementStand::LoopLean(const ZAnimDefs& defs, float first, float cycle)
{
    if (m_animTime > first)
        m_animTime = FloatRemainder(m_animTime - first, cycle) + first;
    m_animTime /= AnimFrameSpan(defs.anim);
    return m_animTime;
}

inline int ZHM2MovementStand::LeanFrameTicks(const TIMETYPE& time, const ZAnimDefs& defs) const
{
    TIMETYPE elapsed;
    elapsed.secs = time.secs - m_owner->m_leanStart.secs;
    return MultiplyTime(elapsed, TIMETYPE(defs.anim->FPS)).secs;
}

float ZHM2MovementStand::GetActiveAnim(AnimHeader** anim, const float* matrix, const float* position,
                                       const float* newMatrix, const float* newPosition)
{
    int flags = m_player->m_flags;
    unsigned int state = m_owner->m_hm2Movement;
    unsigned int blocked = m_owner->m_blockedPose;
    if (!m_player->GetDialog() && ((m_player->m_flags & MoveSneak) || (blocked & HM2KeepSneak)))
    {
        return AdvanceStand(m_sneak, anim, m_animTime);
    }
    if (((state & HM2Crouch) && !(flags & MoveWalk)) || (blocked & HM2KeepCrouch))
    {
        *anim = m_crouch.anim;
        m_animTime = MultiplyTime(FrameTime() - m_owner->m_crouchStart,
                                        TIMETYPE(25)).secs * (1.0f / 1024.0f);
        m_animTime = FloatRemainder(m_animTime, 100.0f);
        m_animTime /= AnimFrameSpan(m_crouch.anim);
        return m_animTime;
    }
    if (!m_blocked && (flags & MoveLeanLeft) && !(flags & MoveLeanShoot))
    {
        *anim = m_lean[LeanLeft].anim;
        m_animTime = LeanFrameTicks(FrameTime(), m_lean[LeanLeft]) * (1.0f / 1024.0f);
        return LoopLean(m_lean[LeanLeft], 32.0f, 54.0f);
    }
    if (!m_blocked && (flags & MoveLeanRight) && !(flags & MoveLeanShoot))
    {
        *anim = m_lean[LeanRight].anim;
        m_animTime = LeanFrameTicks(FrameTime(), m_lean[LeanRight]) * (1.0f / 1024.0f);
        return LoopLean(m_lean[LeanRight], 32.0f, 54.0f);
    }
    if (!m_blocked && (flags & MoveLeanLeft) && (flags & MoveLeanShoot))
    {
        *anim = m_lean[LeanShootLeft].anim;
        m_animTime = LeanFrameTicks(FrameTime(), m_lean[LeanShootLeft]) * (1.0f / 1024.0f);
        return LoopLean(m_lean[LeanShootLeft], 15.0f, 30.0f);
    }
    if (!m_blocked && (flags & MoveLeanRight) && (flags & MoveLeanShoot))
    {
        *anim = m_lean[LeanShootRight].anim;
        m_animTime = LeanFrameTicks(FrameTime(), m_lean[LeanShootRight]) * (1.0f / 1024.0f);
        return LoopLean(m_lean[LeanShootRight], 15.0f, 30.0f);
    }
    if (m_returnLeft)
    {
        *anim = m_lean[LeanShootLeft].anim;
        m_animTime = LeanFrameTicks(FrameTime(), m_lean[LeanShootLeft]) * (1.0f / 1024.0f) + 45.0f;
        m_animTime /= AnimFrameSpan(m_lean[LeanShootLeft].anim);
        return m_animTime;
    }
    if (m_returnRight)
    {
        *anim = m_lean[LeanShootRight].anim;
        m_animTime = LeanFrameTicks(FrameTime(), m_lean[LeanShootRight]) * (1.0f / 1024.0f) + 45.0f;
        m_animTime /= AnimFrameSpan(m_lean[LeanShootRight].anim);
        return m_animTime;
    }
    if (m_owner->m_modes[0] == ZHITMAN2::FirstPerson && (!(m_owner->m_flags & MoveDragBody) ||
        m_player->GetDialog() || !(m_player->m_flags & MoveSneak)))
    {
        AdvanceStand(m_standList, anim, m_animTime);
        m_standList.UpdateEnd();
        return m_animTime;
    }
    return ZMovementStand::GetActiveAnim(anim, matrix, position, newMatrix, newPosition);
}

static inline float LeanSpeed(float elapsed, float rate, float scale)
{
    // VC6 pops the squared phase before the single-precision subtraction.
    double t = elapsed * rate;
    return (1.0f - float(t * t)) * scale;
}

void ZHM2MovementStand::CalcNewSpeed(const float* matrix, const float* position, float* move, float* turn)
{
    vset(move, 0.0f, 0.0f, 0.0f);
    vset(turn, 0.0f, 0.0f, 0.0f);
    int flags = m_player->m_flags;
    if (!(flags & MoveLeanShoot) && !m_returnLeft && !m_returnRight)
    {
        ZMovementBase::CalcNewSpeed(matrix, position, move, turn);
        float speed = m_owner->m_turnSpeed * (3.14159265f / 180.0f);
        if (flags & MoveTurnLeft)
            turn[1] = -speed;
        else if (flags & MoveTurnRight)
            turn[1] = speed;
        return;
    }
    bool returning = false;
    if (m_returnRight)
    {
        vadd(move, matrix + 6);
        returning = true;
    }
    else if (m_returnLeft)
    {
        vsub(move, matrix + 6);
        returning = true;
    }
    else if (flags & MoveLeanRight)
        vsub(move, matrix + 6);
    else
        vadd(move, matrix + 6);
    float elapsed = (g_pSysInterface->m_frameTime - m_owner->m_leanStart).secs
                  * (1.0f / 1024.0f);
    if (!returning && elapsed < 0.8f)
    {
        float length = LeanSpeed(elapsed, 1.25f, 2.2f);
        vsetlen(move, length);
        m_distance += length;
    }
    else if (returning && elapsed < 0.2f && m_distance > 0.0f)
    {
        float length = LeanSpeed(elapsed, 5.0f, 8.0f);
        vsetlen(move, length);
        m_distance -= length;
    }
    else
    {
        vset(move, 0.0f, 0.0f, 0.0f);
        m_returnRight = false;
        m_returnLeft = false;
    }
}

void ZHM2MovementStand::GetAnims()
{
    m_crawl[0].anim = FindBestAnim("Crawl_begin");
    m_crawl[1].anim = FindBestAnim("Crawl_end");
    m_crouch.anim = FindBestAnim("Crouch_Ambient");
    m_lean[LeanLeft].anim = FindBestAnim("Lean_Out_Left");
    m_lean[LeanRight].anim = FindBestAnim("Lean_Out_Right");
    m_lean[LeanShootLeft].anim = FindBestAnim("LeanOut_Left_Shoot");
    m_lean[LeanShootRight].anim = FindBestAnim("LeanOut_Right_Shoot");
    GetSettingsFromAnim(&m_crawl[0]);
    GetSettingsFromAnim(&m_crawl[1]);
    GetSettingsFromAnim(&m_crouch);
    GetSettingsFromAnim(&m_lean[LeanLeft]);
    GetSettingsFromAnim(&m_lean[LeanRight]);
    GetSettingsFromAnim(&m_lean[LeanShootLeft]);
    GetSettingsFromAnim(&m_lean[LeanShootRight]);
    ZMovementStand::GetAnims();
    m_standList.Add(&m_stand[1], ANIMTYPE(0), 1.0f);
    m_standList.Add(&m_stand[2], ANIMTYPE(1), 0.1f);
    m_standList.Add(&m_stand[3], ANIMTYPE(2), 0.1f);
    m_standList.Add(&m_stand[5], ANIMTYPE(3), 0.2f);
}

bool ZHM2MovementStand::Save(ZSaveGame* game)
{
    ZMovementStand::Save(game);
    m_standList.Save(game);
    return true;
}

bool ZHM2MovementStand::Load(ZLoadGame* game)
{
    ZMovementStand::Load(game);
    m_standList.Load(game);
    return true;
}

void ZHM2MovementStand::Move(const float* matrix, const float* position, float* newMatrix, float* newPosition, float* speed)
{
    ZMovementBase::Move(matrix, position, newMatrix, newPosition, speed);
}

bool ZHM2MovementStand::CheckLean(const float* matrix, const float* position, const float*)
{
    float local[9], point[3], target[3];
    mcpy(local, matrix);
    vcpy(point, position);
    vcpy(target, point);
    int flags = m_player->m_flags;
    if (flags & MoveLeanLeft)
        vaddscalar(target, local + 6, 75.0f);
    else if (flags & MoveLeanRight)
        vaddscalar(target, local + 6, -75.0f);
    COLI hit;
    vcpy(hit.lp, position);
    vsub(hit.ln, target, position);
    hit.ColiRef = 0;
    hit.m_bBothSides = false;
    return g_pSysInterface->m_engine->m_pRoot->ChkLineColi(
        &hit, GT_StdObjs, GeomCollision::Background, ZSTDOBJ::TypeID, true, false);
}

ZHM2MovementAction::ZHM2MovementAction(ZHITMAN2* player, ZMOVEMENTS id)
    : ZMovementAction(player, id)
{
    m_owner = player;
    m_checkCollision = true;
    m_endFrame = 0.0f;
}

ZHM2MovementAction::~ZHM2MovementAction()
{
}

bool ZHM2MovementAction::WantControl(const float* matrix, const float* position, const float* speed)
{
    if (m_active)
        return true;
    if (m_owner->m_hm2Movement & HM2ClimbWindow)
    {
        m_owner->DragBody(0);
        m_owner->m_climbActive = true;
        ExecuteWindowAction(matrix, position, speed, m_owner->m_climbGeom);
        return true;
    }
    if (m_owner->m_hm2Movement & HM2ClimbWall)
    {
        m_owner->DragBody(0);
        m_owner->m_climbActive = true;
        ExecuteWallAction(matrix, position, speed, m_owner->m_climbGeom);
        return true;
    }
    bool result = ZMovementAction::WantControl(matrix, position, speed);
    m_owner->m_hm2Movement &= ~HM2ClimbWindow;
    m_owner->m_hm2Movement &= ~HM2ClimbWall;
    return result;
}

static inline void ClimbTarget(float* direction, const float* position, float* facing, float* destination)
{
    createmat(facing, direction, 0);
    vneg(direction);
    vaddscalar(destination, position, direction, 150.0f);
}

inline void ZHM2MovementAction::StartClimb(const float* matrix, const float* position,
                                          const float* facing, const float* destination, bool window)
{
    vcpy(m_position, destination);
    mcpy(m_matrix, facing);
    m_active = true;
    m_player->ActivateAnim(window ? m_window.anim : m_wall.anim,
        ZBoneAnim::StartNow | ZBoneAnim::BlockMovementAnim | ZBoneAnim::NotifyMovement);
    m_player->SetActiveAnimDestination(matrix, position, 10.0f);
    m_sent = false;
    m_checkCollision = false;
    m_endFrame = (window ? m_window.anim : m_wall.anim)->AnimEnd;
    m_start = FrameTime();
}

void ZHM2MovementAction::ExecuteWindowAction(const float* matrix, const float*, const float*, ZGEOM* window)
{
    float center[3], basis[9], size[3], position[3];
    vcpy(center, window->m_pBaseGeom->Cen());
    window->GetRootTM(basis, center);
    vcpy(size, window->m_pBaseGeom->Size());
    vcpy(position, center);
    position[1] -= size[1];
    float direction[3], facing[9], destination[3];
    vcpy(direction, matrix);
    ClimbTarget(direction, position, facing, destination);
    StartClimb(matrix, position, facing, destination, true);
    m_owner->m_climbingWindow = true;
}

void ZHM2MovementAction::ExecuteWallAction(const float* matrix, const float*, const float*, ZGEOM* wall)
{
    float center[3], basis[9], size[3], position[3];
    vcpy(center, wall->m_pBaseGeom->Cen());
    wall->GetRootTM(basis, center);
    vcpy(size, wall->m_pBaseGeom->Size());
    bool wide = false;
    if (size[0] > size[2])
        wide = true;
    vzero(position);
    m_owner->GetRootPoint(position);
    wall->GetLocalPoint(position);
    if (!wide)
        position[0] = 0.0f;
    else
        position[2] = 0.0f;
    wall->GetRootPoint(position);
    position[1] = center[1] + size[1];
    float direction[3], facing[9], destination[3];
    vcpy(direction, matrix);
    ClimbTarget(direction, position, facing, destination);
    StartClimb(matrix, position, facing, destination, false);
}

float ZHM2MovementAction::GetActiveAnim(AnimHeader**, const float*, const float*, const float*, const float*)
{
    return 0.0f;
}

void ZHM2MovementAction::Move(const float* matrix, const float* position, float* newMatrix,
                              float* newPosition, float* speed)
{
    CheckAnimationFrameNumber();
    CalcNewPosAndSpeed(matrix, position, newMatrix, newPosition, speed);
    GetActiveAnimMovement(matrix, position, newMatrix, newPosition);
    vsub(speed, newPosition, position);
    if (m_checkCollision)
        CheckCollision(matrix, position, newMatrix, newPosition, speed);
}

void ZHM2MovementAction::CheckAnimationFrameNumber()
{
    int index = m_player->GetBoneNrFromId(BoneId::GROUND);
    if (m_player->CheckBoneMotion(index) &&
        m_player->GetBoneMotion(index)->link->m_playbackFrame > 10.0f && !m_sent)
    {
        m_player->SetActiveAnimDestination(m_matrix, m_position, m_endFrame);
        m_sent = true;
    }
}

void ZHM2MovementAction::AnimEnd()
{
    m_checkCollision = true;
    m_sent = false;
    m_endFrame = 0.0f;
    m_active = false;
    m_owner->m_hm2Movement &= ~HM2ClimbWindow;
    m_owner->m_hm2Movement &= ~HM2ClimbWall;
    m_owner->m_climbingWindow = false;
    m_owner->m_climbActive = false;
}

void ZHM2MovementAction::GetAnims()
{
    m_window.anim = FindBestAnim("Climb_TableOn");
    m_wall.anim = FindBestAnim("Climb_TableOn");
    ZMovementAction::GetAnims();
}

inline void ZHM2MovementAction::SendActorListMessage(unsigned short message)
{
    ZLIST* actors = FindNamedList("TrackLinkObjects");
    if (actors)
        actors->SendCommandRecursive(message, static_cast<void*>(0), 0);
}

// SLUS and the earlier PC image keep this specialization. Its movement
// uses the displacement directly, without scaling by frame duration.
inline ZHM2MovementAnimation::ZHM2MovementAnimation(ZHITMAN2* player, unsigned int id)
    : ZMovementAnimation(player, id)
{
    m_owner = player;
}

inline ZHM2MovementAnimation::~ZHM2MovementAnimation()
{
}

inline void ZHM2MovementAnimation::Move(const float* matrix, const float* position, float* newMatrix,
                                       float* newPosition, float* speed)
{
    GetActiveAnimMovement(matrix, position, newMatrix, newPosition);
    vsub(speed, newPosition, position);
    CheckCollision(matrix, position, newMatrix, newPosition, speed);
}

inline void ZHM2MovementAnimation::AnimEnd()
{
    m_owner->m_flags &= ~MoveAction;
}

// SLUS and the earlier PC image retain the jump class. The release
// serializes the acceptance flag without constructing this movement.
inline ZHM2MovementJump::ZHM2MovementJump(ZHITMAN2* player, unsigned int id)
    : ZHM2MovementBaseMove(player, static_cast<ZMOVEMENTS>(id)), m_active(false), m_takeoff(true)
{
    m_retry = TIMETYPE();
}

inline ZHM2MovementJump::~ZHM2MovementJump()
{
}

inline bool ZHM2MovementJump::WantControl(const float*, const float* position, const float*)
{
    m_owner->m_jumpAccepted = false;
    if (m_active && FrameTime() - m_start > TIMETYPE(3))
    {
        m_active = false;
        return false;
    }
    if (m_active)
        return true;
    if (!(m_owner->m_hm2Movement & HM2Jump))
        return false;
    if (!m_player->GetGroundContact())
        return false;
    if (m_retry > FrameTime())
        return false;
    m_owner->m_jumpAccepted = true;
    m_height = position[1];
    return true;
}

inline void ZHM2MovementJump::GotControl()
{
    m_start = FrameTime();
    m_active = true;
    m_takeoff = true;
    m_landed = false;
}

inline bool ZHM2MovementJump::TerminateControl()
{
    return !m_active;
}

inline float ZHM2MovementJump::GetActiveAnim(AnimHeader** anim, const float*, const float*, const float*,
                                           const float* newPosition)
{
    *anim = m_jump.anim;
    float fps = m_jump.anim->FPS;
    float frame;
    if (!m_landed)
    {
        frame = AsSeconds((FrameTime() - m_start) * TIMETYPE::FromSeconds(fps)) + 1.0f;
        if (frame > 6.0f)
            frame = 6.0f;
    }
    else
    {
        frame = AsSeconds((FrameTime() - m_land) * TIMETYPE::FromSeconds(fps)) + 6.0f;
        float last = AnimFrameSpan(m_jump.anim);
        if (frame > last)
        {
            m_active = false;
            frame = last;
            m_retry = FrameTime() + 0.75f;
        }
    }
    float phase = frame / m_jump.frames;
    if (newPosition[1] < m_height - 100.0f)
        m_active = false;
    return phase;
}

inline void ZHM2MovementJump::Move(const float* matrix, const float* position, float* newMatrix,
                                  float* newPosition, float* speed)
{
    if (m_takeoff && FrameTime() > m_start + 0.04f)
    {
        m_takeoff = false;
        speed[1] = 15.0f;
    }
    CalcNewPosAndSpeed(matrix, position, newMatrix, newPosition, speed);
    CheckCollision(matrix, position, newMatrix, newPosition, speed);
    if (!m_landed && !m_takeoff && m_player->GetGroundContact())
    {
        m_landed = true;
        m_land = AsSeconds(FrameTime());
    }
}

inline void ZHM2MovementJump::GetAnims()
{
    ZHM2MovementBaseMove::GetAnims();
    m_jump.anim = FindBestAnim("Run");
    GetSettingsFromAnim(&m_jump);
}

ZHM2MovementGuideToMatPos::ZHM2MovementGuideToMatPos(ZHITMAN2* player, unsigned int id)
    : ZMovementBase(player, id), m_owner(player)
{
    m_active = false;
    m_checkCollision = true;
}

ZHM2MovementGuideToMatPos::~ZHM2MovementGuideToMatPos()
{
}

bool ZHM2MovementGuideToMatPos::WantControl(const float*, const float*, const float*)
{
    return m_active ? true : false;
}

void ZHM2MovementGuideToMatPos::Move(const float* matrix, const float* position,
    float* newMatrix, float* newPosition, float* speed)
{
    GetActiveAnimMovement(matrix, position, newMatrix, newPosition);
    vsub(speed, newPosition, position);
    if (m_checkCollision)
        CheckCollision(matrix, position, newMatrix, newPosition, speed);
}

void ZHM2MovementGuideToMatPos::AnimEnd()
{
    m_active = false;
    if (m_completed)
        *m_completed = true;
}

void ZHM2MovementGuideToMatPos::GuideToMatPos(float* matrix, float* position, AnimHeader* anim,
    bool* completed, float time)
{
    m_active = true;
    mcpy(m_matrix, matrix);
    vcpy(m_position, position);
    m_anim = anim;
    float frames = time > 0.0f ? time : (float)AnimFrameSpan(anim);
    m_owner->ActivateAnimSegment(anim,
        ZBoneAnim::StartNow | ZBoneAnim::BlockMovementAnim | ZBoneAnim::NotifyMovement, 0.0f, frames, 1.0f);
    m_owner->SetActiveAnimDestination(m_matrix, m_position, frames);
    m_completed = completed;
}

ZHM2MovementFall::ZHM2MovementFall(ZHITMAN2* player, unsigned int id)
    : ZHM2MovementBaseMove(player, (ZMOVEMENTS)id), m_active(false), m_falling(false),
      m_peak(0.0f)
{
    m_safeHeight = 400.0f;
    m_highFall = 630.0f;
    m_damageScale = 60.0f / (m_highFall - m_safeHeight);
    vzero(m_speed);
}

ZHM2MovementFall::~ZHM2MovementFall()
{
}

void ZHM2MovementFall::GetAnims()
{
    ZMovementBase::GetAnims();
    m_fallingAnim = FindBestAnim("Falling");
    m_hardLand = FindBestAnim("Jump_Land");
    m_softLand = FindBestAnim("Jump_Land_Soft");
}

bool ZHM2MovementFall::WantControl(const float*, const float* position, const float* speed)
{
    if (m_active)
        return true;
    if (!m_owner->GetGroundContact() && !m_owner->IsOnGuide())
    {
        if (!m_falling)
        {
            m_falling = true;
            m_peak = position[1];
            vcpy(m_speed, speed);
            m_speed[1] = 0.0f;
        }
        else if (position[1] > m_peak)
            m_peak = position[1];
        m_owner->m_hm2Movement |= HM2Falling;
        return true;
    }
    m_falling = false;
    m_owner->m_hm2Movement &= ~HM2Falling;
    return false;
}

void ZHM2MovementFall::GotControl()
{
    m_start = FrameTime();
    m_active = true;
    m_landed = false;
}

bool ZHM2MovementFall::TerminateControl()
{
    return !m_active;
}

void ZHM2MovementFall::CalcNewSpeed(const float* matrix, const float*, float* move, float* turn)
{
    int flags = m_owner->m_flags;
    float speed = m_owner->m_turnSpeed;
    speed *= g_pSysInterface->GetConfiguration()->GetMouseSpeed() * (3.14159265f / 180.0f);
    vset(move, 0.0f, 0.0f, 0.0f);
    vset(turn, 0.0f, 0.0f, 0.0f);
    if (flags & MoveTurnLeft)
        turn[1] = -speed;
    else if (flags & MoveTurnRight)
        turn[1] = speed;
    if (flags & MoveStrafeLeft)
        vadd(move, matrix + 6);
    else if (flags & MoveStrafeRight)
        vsub(move, matrix + 6);
    if (flags & MoveWalkOrRun)
    {
        if (flags & MoveBackward)
            vadd(move, matrix);
        else
            vsub(move, matrix);
    }
    if (m_landed && (m_landing == 0 || m_landing == 1))
        vsetlen(move, 1.5f);
    else
        vsetlen(move, 4.0f);
}

static inline void PlayLandingSounds(ZHM2MovementBaseMove* movement, float volume)
{
    ZSoundObject* sound = REH2_RESOLVE_SOUND(movement->Owner()->PlaySoundFootStep(false));
    if (sound)
        sound->m_volume = volume;
    sound = REH2_RESOLVE_SOUND(movement->Owner()->PlaySoundFootStep(true));
    if (sound)
    {
        sound->m_delay = 0.075f;
        sound->m_volume = volume;
    }
}

float ZHM2MovementFall::GetActiveAnim(AnimHeader** anim, const float*, const float*, const float*,
                                      const float* newPosition)
{
    if (m_falling && m_owner->GetGroundContact())
    {
        m_falling = false;
        m_landed = true;
        m_land = FrameTime();
        float height = m_peak - newPosition[1];
        float damage = height - m_safeHeight;
        damage = damage > 0.0f ? damage : 0.0f;
        damage *= m_damageScale;
        float volume;
        if (damage > 0.0f)
        {
            volume = height * 0.1f;
            if (volume > 90.0f)
                volume = 90.0f;
            m_owner->TakeDamageBase(damage);
            m_owner->PlayHMSound("*Fall*");
            PlayLandingSounds(this, volume);
            m_landing = 0;
        }
        else
        {
            if (height >= 40.0f)
            {
                volume = height * 0.1f;
                if (volume > 90.0f)
                    volume = 90.0f;
                PlayLandingSounds(this, volume);
            }
            if (height >= 150.0f)
                m_landing = 1;
            else
                m_landing = 2;
        }
    }
    if (m_falling)
    {
        if (newPosition[1] > m_peak)
            m_peak = newPosition[1];
        float elapsed = (FrameTime() - m_start).secs * (1.0f / 1024.0f);
        *anim = m_fallingAnim;
        float fps = 25.0f;
        float frames = 1.0f;
        if (m_fallingAnim)
        {
            fps = m_fallingAnim->FPS;
            frames = AnimFrameSpan(m_fallingAnim) + 1;
        }
        float frame = elapsed * fps;
        return (frame < frames ? frame : frames) / fps;
    }
    if (m_landed)
    {
        if (m_landing == 0)
            *anim = m_hardLand;
        else if (m_landing == 1)
            *anim = m_softLand;
        else
        {
            m_active = false;
            return 0.0f;
        }
        float elapsed = (FrameTime() - m_land).secs * (1.0f / 1024.0f);
        float fps = 25.0f;
        float frames = 1.0f;
        if (*anim)
        {
            fps = (*anim)->FPS;
            frames = AnimFrameSpan(*anim);
        }
        if (elapsed * fps > frames)
            m_active = false;
        return elapsed;
    }
    return 0.0f;
}

void ZHM2MovementFall::Move(const float* matrix, const float* position, float* newMatrix,
                             float* newPosition, float* speed)
{
    CalcNewPosAndSpeed(matrix, position, newMatrix, newPosition, speed);
    if (!m_landed)
    {
        float zero[3] = {0.0f, 0.0f, 0.0f};
        vadd(speed, m_speed);
        vpul(m_speed, m_speed, zero, 0.5f);
    }
    CheckCollision(matrix, position, newMatrix, newPosition, speed);
}

ZHM2MovementDialog::ZHM2MovementDialog(ZHITMAN2* player, unsigned int id)
    : ZMovementStand(player, id), m_owner(player)
{
}

bool ZHM2MovementDialog::WantControl(const float*, const float*, const float*)
{
    return m_owner->GetDialog() ? true : false;
}

void ZHM2MovementDialog::Move(const float*, const float* position, float* newMatrix,
    float* newPosition, float* speed)
{
    vcpy(newPosition, position);
    float direction[3];
    vsub(direction, position, m_facing);
    direction[1] = 0.0f;
    createmat(newMatrix, direction, 0);
    speed[0] = speed[1] = speed[2] = 0.0f;
}

ZHM2MovementGuide::ZHM2MovementGuide(ZHITMAN2* player, unsigned int id)
    : ZMovementGuide(player, id), m_owner(player)
{
    m_truckRef = 0;
    m_active = false;
    m_inTruck = false;
    m_skipNextControl = false;
    m_truckExitEnabled = false;
    m_passedTruckThreshold = false;
}

bool ZHM2MovementGuide::Save(ZSaveGame* game)
{
    ZMovementGuide::Save(game);
    *game << m_active;
    *game << m_inTruck;
    *game << m_skipNextControl;
    *game << m_passedTruckThreshold;
    *game << m_truckExitEnabled;
    *game << m_truckRef;
    return true;
}

bool ZHM2MovementGuide::Load(ZLoadGame* game)
{
    ZMovementGuide::Load(game);
    *game >> m_active;
    *game >> m_inTruck;
    *game >> m_skipNextControl;
    *game >> m_passedTruckThreshold;
    *game >> m_truckExitEnabled;
    *game >> m_truckRef;
    return true;
}

bool ZHM2MovementGuide::WantControl(const float* matrix, const float* position, const float* speed)
{
    if (m_skipNextControl)
    {
        m_skipNextControl = false;
        return false;
    }
    if (m_owner->IsScopeMode())
        return false;
    bool active = ZMovementGuide::WantControl(matrix, position, speed);
    if (m_guide && !stricmp(objectName(m_guide),
        "Ladder_C2-2_Bomb_T1-Guide01") && position[1] >= -100.0)
        return false;
    if (active && m_guide &&
        !striwcmp(objectName(m_guide), "Truck*"))
    {
        if (!m_inTruck)
        {
            ZBaseGeom* parent = m_guide->m_pBaseGeom->GetDynamicParent();
            if (parent && parent->IsDerivedFrom(ZCar::TypeID))
            {
                ZCar* truck = static_cast<ZCar*>(parent->m_pExtraGeom);
                m_truckRef = g_pSysInterface->m_engine->GeomPtrToRef(truck);
                truck->forceDynamics = true;
            }
        }
        m_inTruck = true;
    }
    if (!m_inTruck && active && m_onLadder &&
        m_owner->m_modes[0] == ZHITMAN2::FirstPerson && !m_suppressLadderLook)
    {
        m_owner->ForceLookAroundMode();
        m_owner->m_turnToCamera = true;
    }
    if (active && !m_active && !m_onLadder)
    {
        if (!m_inTruck)
            m_owner->ForceLookAroundMode();
        m_owner->DragBody(0);
        if (bool(m_owner->IsDraggingBody()))
            m_owner->DragBody(0);
    }
    else if (!m_inTruck && !active && m_active && !m_onLadder)
    {
        m_owner->ReleaseLookAroundMode();
        m_owner->m_turnToCamera = true;
    }
    m_active = active;
    m_skipNextControl = false;
    return active;
}

bool ZHM2MovementGuide::DisableUpperBody()
{
    return m_inTruck ? false : true;
}

void ZHM2MovementGuide::Move(const float* matrix, const float* position, float* newMatrix,
    float* newPosition, float* speed)
{
    if (m_inTruck)
    {
        MoveInTruck(matrix, position, newMatrix, newPosition, speed);
        return;
    }
    m_player->m_flags &= ~MoveRun;
    if (m_guide && !stricmp(objectName(m_guide),
        "Ladder_C2-2_Bomb_T1-Guide01") && position[1] >= -130.0f && !(m_player->m_flags & MoveBackward))
    {
        vset(speed, 0.0f, 0.0f, 0.0f);
        vcpy(newPosition, position);
        newPosition[1] = -130.0f;
        mcpy(newMatrix, matrix);
        RunGuide(position, newMatrix, newPosition, speed);
        return;
    }
    ZMovementGuide::Move(matrix, position, newMatrix, newPosition, speed);
}

void ZHM2MovementGuide::GotControl()
{
    ZMovementGuide::GotControl();
}

void ZHM2MovementGuide::RemoveControl()
{
    ZMovementGuide::RemoveControl();
    if (m_inTruck)
    {
        ZCar* truck = static_cast<ZCar*>(g_pSysInterface->m_engine->GeomRefToPtr(m_truckRef));
        if (truck)
            truck->forceDynamics = false;
        m_truckRef = 0;
        m_owner->OnExitTruck();
    }
    else
        m_owner->m_lookAround = false;
    m_inTruck = false;
}

void ZHM2MovementGuide::GetAnims()
{
    ZMovementGuide::GetAnims();
    m_climbTruck = FindBestAnim("Climb_Truck");
}

void ZHM2MovementGuide::MoveInTruck(const float* matrix, const float* position, float* newMatrix,
    float* newPosition, float*)
{
    float scale = DeltaTime() * 60.0f;
    float move[3], turn[3];
    CalcNewSpeedInTruck(matrix, position, move, turn);
    ApplyMovementTurn(newMatrix, matrix, turn, scale);
    RunGuideInTruck(position, newMatrix, newPosition, move);
}

void ZHM2MovementGuide::RunGuideInTruck(const float* position, float* newMatrix, float* newPosition, float* move)
{
    if (!m_guide)
        return;

    float point[3], velocity[3], start[3], end[3], facing[3];
    vset(m_guideOffset, 0.0f, 0.0f, 0.0f);
    if (vlen2(move) < REH2_GUIDE_EPSILON)
        m_guide->GetSplinePosVelocity(point, velocity, m_splineTime);
    else
    {
        float local[3];
        vcpy(local, move);
        REH2_GUIDE_ADVANCE(m_guide, m_splineTime, point, velocity, local);
    }
    m_guide->GetRootPoint(point);
    point[1] -= 82.0f;
    vcpy(newPosition, point);
    m_guide->GetRootVect(velocity);
    float direction[3];
    vsub(direction, newPosition, position);
    vnorm(direction);
    vnorm(velocity);
    if (fast_fabs(velocity[1]) < 0.7f)
    {
        if (m_onLadder && m_splineTime < 0.4f)
        {
            vset(m_guideOffset, 0.0f, 0.0f, 0.0f);
            m_splineTime = 0.0f;
            m_skipNextControl = true;
        }
        m_onLadder = false;
    }
    else
    {
        float* segment = m_guide->GetSegment(m_splineTime, 0);
        REH2_GUIDE_SEGMENT(m_guide, segment, start, end, velocity);
        if (start[1] < end[1])
        {
            vneg(velocity);
            SwapGuideEnds(start, end);
        }
        vcpy(m_ladderTop, start);
        if (velocity[1] * newMatrix[1] + (velocity[0] * newMatrix[0] + velocity[2] * newMatrix[2]) > 0.0f)
        {
            vangpul(facing, newMatrix, velocity, 10.0f * (3.14159265f / 180.0f));
            vcpy(newMatrix, facing);
            vnorm(newMatrix);
            GuideFacing(newMatrix);
            m_onLadder = true;
        }
    }

    REH2_GUIDE_DECAY(m_guideOffset, velocity);
    vadd(newPosition, m_guideOffset);
    newPosition[1] += 82.0f;
    if (m_splineTime >= 1.0f)
        m_splineTime = 1.0f;
    else if (m_splineTime <= 0.0f)
    {
        m_splineTime = 0.0f;
        m_guide = 0;
    }
    if (m_truckExitEnabled)
    {
        if (!m_passedTruckThreshold && m_splineTime > 0.75f)
            m_passedTruckThreshold = true;
        else if (m_passedTruckThreshold && m_splineTime < 0.75f)
            m_splineTime = 0.75f;
    }
}

void ZHM2MovementGuide::CalcNewSpeedInTruck(const float* matrix, const float*, float* move, float* turn)
{
    int flags = m_player->m_flags;
    unsigned int state = m_owner->m_hm2Movement;
    vset(move, 0.0f, 0.0f, 0.0f);
    vset(turn, 0.0f, 0.0f, 0.0f);
    ZHM2MovementBaseMove* base = static_cast<ZHM2MovementBaseMove*>(m_owner->m_baseMove);
    float speed = m_owner->m_turnSpeed * (3.14159265f / 180.0f);
    m_current = 0;
    if (flags & MoveTurnLeft)
        turn[1] = -speed;
    else if (flags & MoveTurnRight)
        turn[1] = speed;
    if (m_owner->m_turnSign || bool(m_owner->IsDraggingBody()))
        m_current = 0;

    ZAnimDefsList* list = base->GetActiveWalkDefsList();
    StrafeAnim(this, list, flags, matrix, move);
    if (flags & MoveWalk)
        WalkAnim(this, list, flags, matrix, move);
    else if (flags & MoveRun)
        RunAnim(this, base, state, flags, matrix, move);
    else if (flags & MoveStopRun)
    {
        float elapsed = (FrameTime() - m_owner->m_moveStart).secs * (1.0f / 1024.0f);
        StopRun(this, m_runDefs[6].speed, elapsed, matrix, move);
        m_current = &m_runDefs[6];
    }

    float length = 1.0f;
    if (m_current)
        length = m_current->speed;
    vsetlen(move, length);
}

float ZHM2MovementGuide::GetActiveAnim(AnimHeader** anim, const float* matrix, const float* position,
    const float* newMatrix, const float* newPosition)
{
    if (!m_inTruck)
        return ZMovementGuide::GetActiveAnim(anim, matrix, position, newMatrix, newPosition);
    if (m_onLadder && m_climbTruck)
    {
        float positionInCycle = (m_ladderTop[1] - newPosition[1]) / m_climbTruck->CycleDist[1];
        if (positionInCycle < 0.0f)
            positionInCycle = 0.0f;
        else if (positionInCycle > 1.0f)
            positionInCycle = 1.0f;
        *anim = m_climbTruck;
        positionInCycle = 1.0f - positionInCycle;
        return positionInCycle;
    }
    if ((m_player->m_flags & MoveStopRun) && !(m_player->m_flags & MoveWalk))
    {
        *anim = m_current->anim;
        return MovementPhase(FrameTime(), m_owner->m_moveStart);
    }
    ZHM2MovementBaseMove* base = static_cast<ZHM2MovementBaseMove*>(m_owner->m_baseMove);
    return ActiveMoveAnim(this, base, anim, matrix, position, newMatrix, newPosition);
}
