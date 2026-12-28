#include "zmovement.h"
#include <string.h>
#include "engine/geomsbase/zshape.h"
#include "engine/geomsbase/zlist.h"
#include "engine/zstdlib/reftab.h"
#include "engine/audio/audio.h"
#include "zplayer.h"
#include "engine/geomsbase/zroom.h"
#include "engine/system/module_debug.h"
#include "engine/drawing/zcollisionbase.h"
#include "engine/drawing/zprimcontrolbase.h"
#include "engine/enginedata/enginedatabase.h"
#include "engine/geomsbase/zsndobj.h"
#include "engine/enginedata/savegame.h"
#include "engine/enginedata/loadgame.h"
#include "engine/system/sysinterface.h"
#include "engine/zstdlib/zanimfile.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zmath_inline.h"
#include "zmovement_inline.h"
#include "ziklnkobj_ground.h"

ZAnimDefsList::ZAnimDefsList()
{
    m_end = TIMETYPE();
    m_last = TIMETYPE();
    m_weight = 0.0f;
    m_index = -1;
    memset(m_entries, 0, sizeof(m_entries));
}

void ZAnimDefsList::UpdateEnd()
{
    if (m_last.secs != g_pSysInterface->m_frameTime.secs)
    {
        m_index = -1;
        m_end = g_pSysInterface->m_frameTime + 4.0f;
    }
}

void ZAnimDefsList::Add(ZAnimDefs* defs, ANIMTYPE type, float weight)
{
    m_weight += weight;
    m_entries[type].defs = defs;
    m_entries[type].weight = weight;
}

float ZAnimDefsList::GetFramePrc(float frame)
{
    if (!Current())
        return 0.0f;
    float dt = g_pSysInterface->m_frameDelta;
    float frames = Current()->anim->AnimEnd - Current()->anim->AnimStart;
    float fps = Current()->anim->FPS;
    float advance = dt * fps;
    float next = frame + advance / frames;
    return FloatRemainder(next, 1.0f);
}

#include "engine/zstdlib/zmath_remainder.inl"

// The SLUS unit supplies the name. The Windows declaration is provisional.
int Link_ZMovementBase = 0;

ZAnimDefs* ZAnimDefsList::GetAnim(ANIMTYPE type)
{
    m_last = g_pSysInterface->m_frameTime;
    if (m_entries[type].defs)
        m_index = type;
    return Current();
}

void ZAnimDefsList::Save(ZSaveGame* game)
{
    *game << m_weight;
    *game << m_last;
    *game << m_end;
    for (int i = 0; i < 12; ++i)
        *game << m_entries[i].weight;
}

void ZAnimDefsList::Load(ZLoadGame* game)
{
    *game >> m_weight;
    *game >> m_last;
    *game >> m_end;
    for (int i = 0; i < 12; ++i)
        *game >> m_entries[i].weight;
}

ZAnimDefsListRandom::ZAnimDefsListRandom()
{
    m_count = 0;
}

void ZAnimDefsListRandom::Add(ZAnimDefs* defs, ANIMTYPE type, float weight)
{
    if (m_count < type + 1)
        m_count = type + 1;
    ZAnimDefsList::Add(defs, type, weight);
}

ZAnimDefs* ZAnimDefsListRandom::GetAnim(float frame)
{
    m_last = g_pSysInterface->m_frameTime;
    float next = GetFramePrc(frame);
    if (Current() && frame < next)
        return Current();

    // The Windows build uses zero here and makes no random call.
    float threshold = m_weight * 0.0f;
    float total = 0.0f;
    int index = -1;
    for (unsigned int i = 0; i != m_count; ++i)
    {
        if (m_entries[i].defs)
        {
            total += m_entries[i].weight;
            index = i;
            if (total >= threshold)
                break;
        }
    }
    if (index >= 0)
        m_index = index;
    return Current();
}

ZMovementBase::ZMovementBase(ZPlayer* player, unsigned int id)
{
    m_id = id;
    m_animTime = 0.0f;
    m_frameTime = TIMETYPE();
    m_deltaTime = 0.0f;
    m_player = player;
    m_collision = 0;
}

ZMovementBase::~ZMovementBase()
{
}

float ZMovementBase::BlendInSpeed(AnimHeader* anim)
{
    if (!anim)
        return 0.5f;
    return anim->GetBlendTime();
}

bool ZMovementBase::WantControl(const float*, const float*, const float*)
{
    return true;
}

bool ZMovementBase::TerminateControl()
{
    return true;
}

void ZMovementBase::AnimEnd()
{
}

void ZMovementBase::OverrideFrameTime(TIMETYPE time, float delta)
{
    m_frameTime = time;
    m_deltaTime = delta;
}

TIMETYPE ZMovementBase::FrameTime() const
{
    if (m_frameTime.secs)
        return m_frameTime;
    return g_pSysInterface->m_frameTime;
}

float ZMovementBase::DeltaTime() const
{
    return m_deltaTime ? m_deltaTime : g_pSysInterface->m_frameDelta;
}

inline void ZCollisionBox::SetGravity(const float* gravity)
{
    vcpy(m_vGravity, gravity);
}

void ZMovementBase::CalcNewPosAndSpeed(const float* matrix, const float* position, float* newMatrix,
                                       float* newPosition, float* speed)
{
    float scale = DeltaTime() * 60.0f;
    float move[3], turn[3];
    CalcNewSpeed(matrix, position, move, turn);
    ApplyMovementTurn(newMatrix, matrix, turn, scale);

    vaddscalar(move, m_player->m_exSpeed, scale);
    if (!m_player->m_collisionEnabled)
    {
        const float zero[3] = { 0.0f, 0.0f, 0.0f };
        m_collision->SetGravity(zero);
    }
    else
        m_collision->SetGravity(m_player->m_collisionOffset);
    m_collision->HitmanSphereCollisionSpeedCutOff(&m_player->m_impact, speed, move,
                                                       position, m_player->m_centerSize);
    vaddscalar(newPosition, position, speed, scale);
}

bool ZMovementBase::GetActiveAnimMovement(const float* matrix, const float* position,
                                              float* newMatrix, float* newPosition) const
{
    float rotation[9], motion[9], animPosition[3];
    if (!m_player->GetActiveAnimMovement(motion, animPosition))
    {
        mcpy(newMatrix, matrix);
        vcpy(newPosition, position);
        return false;
    }

    float scale = 0.0f;
    if (g_pSysInterface->m_frameDelta)
        scale = DeltaTime() / g_pSysInterface->m_frameDelta;
    float startMatrix[9], origin[3];
    mreset(startMatrix);
    origin[0] = origin[1] = origin[2] = 0.0f;
    mpul(rotation, startMatrix, motion, scale);
    vpul(newPosition, origin, animPosition, scale);
    vmmul(newPosition, matrix);
    mmmul(newMatrix, matrix, rotation);
    vadd(newPosition, position);
    return true;
}

bool ZMovementBase::Save(ZSaveGame* game)
{
    *game << m_animTime;
    return true;
}

bool ZMovementBase::Load(ZLoadGame* game)
{
    *game >> m_animTime;
    GetAnims();
    return true;
}

void ZMovementBase::ClassInit2()
{
}

bool ZMovementBase::ChangeDimensions(float*, float*, const float*, const float*) const
{
    return false;
}

bool ZMovementBase::CheckMovingSphereCollision(ZSphereImpact* impact, const float* start,
                                                float* end, float* speed) const
{
    if (!m_player->m_collisionEnabled)
        return false;
    m_collision->SetGravity(m_player->m_collisionOffset);
    return m_collision->MovingSphereCollision(impact, start, end, m_player->m_centerSize, speed);
}

bool ZMovementBase::CheckCollision(const float*, const float* position, float*, float* newPosition,
                                   float* speed) const
{
    bool hit = CheckMovingSphereCollision(&m_player->m_impact, position, newPosition, speed);
    float adjusted[3], size[3];
    if (ChangeDimensions(adjusted, size, newPosition, m_player->m_centerSize))
    {
        vcpy(newPosition, adjusted);
        vcpy(m_player->m_centerSize, size);
        m_player->m_centerOffset = size[1];
    }

    STempStripsUniqueId* strip = &m_player->m_impact.m_StripId;
    if (strip->lIdHi || strip->lIdLo)
    {
        ZMaterialDesc* material = GroundMaterial(strip);
        if (material)
        {
            m_player->SetGroundMaterial(material->m_groundMaterial);
            m_player->SetGroundDust(material);
        }
    }

    if (m_player->m_impact.m_bGroundContact)
        m_player->SetGroundContact(true);
    else
        m_player->SetGroundContact(false);
    return hit;
}

void ZMovementBase::Move(const float* matrix, const float* position, float* newMatrix, float* newPosition, float* speed)
{
    CalcNewPosAndSpeed(matrix, position, newMatrix, newPosition, speed);
    CheckCollision(matrix, position, newMatrix, newPosition, speed);
}

void ZMovementBase::CalcNewSpeed(const float*, const float*, float* move, float* turn)
{
    vset(turn, 0.0f, 0.0f, 0.0f);
    vset(move, 0.0f, 0.0f, 0.0f);
}

void ZMovementBase::GetAnims()
{
}

AnimHeader* ZMovementBase::FindBestAnim(const char* name) const
{
    return m_player->FindBestAnim(name);
}

void ZMovementBase::GetSettingsFromAnim(ZAnimDefs* defs) const
{
    m_player->GetSettingsFromAnim(defs);
}

float ZMovementBase::GetActiveAnim(AnimHeader**, const float*, const float*, const float*, const float*)
{
    return m_animTime;
}

ZMovementStand::ZMovementStand(ZPlayer* player, unsigned int id)
    : ZMovementBase(player, id)
{
}

ZMovementStand::~ZMovementStand()
{
}

bool ZMovementStand::Save(ZSaveGame* game)
{
    ZMovementBase::Save(game);
    m_idle.Save(game);
    m_drag.Save(game);
    m_sneak.Save(game);
    return true;
}

bool ZMovementStand::Load(ZLoadGame* game)
{
    ZMovementBase::Load(game);
    m_idle.Load(game);
    m_drag.Load(game);
    m_sneak.Load(game);
    return true;
}

float ZMovementStand::BlendInSpeed(AnimHeader*)
{
    return 0.3f;
}

void ZMovementStand::GetAnims()
{
    m_stand[0].anim = FindBestAnim("Std_Pose");
    m_stand[1].anim = FindBestAnim("Stand_Do_Nothing");
    m_stand[2].anim = FindBestAnim("Stand_Do_Nothing_L*");
    m_stand[3].anim = FindBestAnim("Stand_Do_Nothing_R*");
    m_stand[4].anim = FindBestAnim("Stand_Rel*");
    m_stand[5].anim = FindBestAnim("Stand_Do_Nothing");
    m_stand[6].anim = FindBestAnim("Drag_Ambient");
    m_stand[7].anim = FindBestAnim("Sneak_Ambient");

    m_idle.Add(&m_stand[1], ANIMTYPE(0), 1.0f);
    m_idle.Add(&m_stand[2], ANIMTYPE(1), 0.1f);
    m_idle.Add(&m_stand[3], ANIMTYPE(2), 0.1f);
    m_idle.Add(&m_stand[4], ANIMTYPE(3), 0.2f);
    m_idle.Add(&m_stand[5], ANIMTYPE(4), 0.2f);
    m_drag.Add(&m_stand[6], ANIMTYPE(0), 1.0f);
    m_sneak.Add(&m_stand[7], ANIMTYPE(0), 1.0f);

    GetSettingsFromAnim(&m_stand[1]);
    GetSettingsFromAnim(&m_stand[2]);
    GetSettingsFromAnim(&m_stand[3]);
    GetSettingsFromAnim(&m_stand[4]);
    GetSettingsFromAnim(&m_stand[5]);
    GetSettingsFromAnim(&m_stand[0]);
}

float ZMovementStand::GetActiveAnim(AnimHeader** anim, const float*, const float*, const float*, const float*)
{
    *anim = 0;
    if (m_player->m_flags & MoveDragBody)
        AdvanceStand(m_drag, anim, m_animTime);
    else if (!m_player->GetDialog() && (m_player->m_flags & MoveSneak))
        AdvanceStand(m_sneak, anim, m_animTime);
    else
        AdvanceStand(m_idle, anim, m_animTime);
    m_idle.UpdateEnd();
    return m_animTime;
}

ZMovementBaseMove::ZMovementBaseMove(ZPlayer* player, unsigned int id)
    : ZMovementBase(player, id)
{
    m_current = 0;
}

ZMovementBaseMove::~ZMovementBaseMove()
{
}

bool ZMovementBaseMove::Save(ZSaveGame* game)
{
    ZMovementBase::Save(game);
    m_walk.Save(game);
    m_sneak.Save(game);
    m_drag.Save(game);
    return true;
}

bool ZMovementBaseMove::Load(ZLoadGame* game)
{
    ZMovementBase::Load(game);
    m_walk.Load(game);
    m_sneak.Load(game);
    m_drag.Load(game);
    return true;
}

bool ZMovementBaseMove::WantControl(const float*, const float*, const float*)
{
    if (m_player->m_flags & (MoveWalkOrRun | MoveTurn))
        return true;
    return false;
}

void ZMovementBaseMove::Move(const float* matrix, const float* position, float* newMatrix, float* newPosition, float* speed)
{
    m_current = 0;
    CalcNewPosAndSpeed(matrix, position, newMatrix, newPosition, speed);
    CheckCollision(matrix, position, newMatrix, newPosition, speed);
}

void ZMovementBaseMove::CalcNewSpeed(const float* matrix, const float*, float* move, float* turn)
{
    unsigned int flags = m_player->m_flags;
    vset(move, 0.0f, 0.0f, 0.0f);
    vset(turn, 0.0f, 0.0f, 0.0f);
    if (flags & MoveTurnLeft)
    {
        m_current = &m_turnDefs[0];
        turn[1] = -1.0f;
    }
    else if (flags & MoveTurnRight)
    {
        m_current = &m_turnDefs[1];
        turn[1] = 1.0f;
    }

    if (flags & MoveLeanLeft)
    {
        if (flags & MoveLeanShoot)
        {
            m_current = &m_leanShootDefs[0];
            if (flags & MoveReverseLean)
                vsub(move, matrix + 6);
            else
                vadd(move, matrix + 6);
        }
        else
            m_current = &m_leanDefs[2];
    }
    else if (flags & MoveLeanRight)
    {
        if (flags & MoveLeanShoot)
        {
            m_current = &m_leanShootDefs[1];
            if (flags & MoveReverseLean)
                vadd(move, matrix + 6);
            else
                vsub(move, matrix + 6);
        }
        else
            m_current = &m_leanDefs[3];
    }

    ZAnimDefsList* list = GetActiveWalkDefsList();
    if (flags & MoveStrafeLeft)
    {
        m_current = list->GetAnim(ANIMTYPE_LEFT);
        vadd(move, matrix + 6);
    }
    else if (flags & MoveStrafeRight)
    {
        m_current = list->GetAnim(ANIMTYPE_RIGHT);
        vsub(move, matrix + 6);
    }

    turn[1] *= 0.08726647f; // Five degrees in radians.
    if (flags & MoveWalk)
    {
        if (flags & MoveBackward)
        {
            m_current = list->GetAnim(ANIMTYPE_BACKWARD);
            vadd(move, matrix);
        }
        else
        {
            m_current = list->GetAnim(ANIMTYPE_FORWARD);
            vsub(move, matrix);
        }
    }
    else if (flags & MoveRun)
    {
        if (flags & MoveBackward)
        {
            m_current = &m_runDefs[3];
            vadd(move, matrix);
        }
        else
        {
            if (flags & MoveStrafeLeft)
                m_current = &m_runDefs[1];
            else if (flags & MoveStrafeRight)
                m_current = &m_runDefs[2];
            else
                m_current = &m_runDefs[0];
            vsub(move, matrix);
        }
    }

    float length = 1.0f;
    if (m_current)
        length = m_current->speed;
    vsetlen(move, length);
}

float ZMovementBaseMove::GetActiveAnim(AnimHeader** anim, const float*, const float* position,
                                       const float* newMatrix, const float* newPosition)
{
    if (!m_current)
        return 0.0f;
    *anim = m_current->anim;
    float cycle[3];
    vcpy(cycle, m_current->cycleDist);
    cycle[1] = 0.0f;
    float length = vnorm(cycle);
    if (length)
    {
        float move[3];
        float advance = MovementCycleAdvance(move, position, newMatrix, newPosition, cycle, length);
        CheckGroundContact(m_animTime, m_animTime + advance);
        m_animTime += advance;
    }
    m_animTime = FloatRemainder(m_animTime, 1.0f);
    if (m_animTime < 0.0f)
        m_animTime += 1.0f;
    return m_animTime;
}

// Preserve short-circuit evaluation of both crossings. VC6 splits the
// ladder call sites when this expression is an inline function.
#define REH2_CROSSES_FOOTSTEP(previous, current, forward, back) \
    (((previous) <= (forward) && (current) > (forward)) || ((previous) > (back) && (current) <= (back)))

void ZMovementBase::CheckGroundContact(float previous, float current)
{
    if (m_player->m_flags == MoveRun)
        m_player->SetExtendedFootstepRange(true);
    else
        m_player->SetExtendedFootstepRange(false);
    if (fast_fabs(previous - current) < 0.5f)
    {
        SREF sound = 0;
        if (REH2_CROSSES_FOOTSTEP(previous, current, 0.25f, 0.75f))
            sound = m_player->PlaySoundFootStep(true);
        else if (REH2_CROSSES_FOOTSTEP(previous, current, 0.75f, 0.25f))
            sound = m_player->PlaySoundFootStep(false);
        if (sound)
        {
            ZSoundObject* step = REH2_RESOLVE_SOUND(sound);
            if (step)
            {
                float random = g_pSysInterface->FRand("Z:\\code\\engine\\geomsextend\\zmovement.cpp", 567);
                step->SetPitch((int)((random - 0.5f) * 50.0f));
                if (m_player->m_flags != MoveRun)
                    step->m_level *= 0.66f;
            }
        }
    }
}

ZAnimDefsList* ZMovementBaseMove::GetActiveWalkDefsList()
{
    ZAnimDefsList* list = &m_walk;
    if (!m_player->GetDialog() && (m_player->m_flags & MoveSneak))
        list = &m_sneak;
    if (m_player->m_flags & MoveDragBody)
        list = &m_drag;
    return list;
}

void ZMovementBaseMove::GetAnims()
{
    m_runDefs[0].anim = FindBestAnim("Run");
    m_runDefs[1].anim = FindBestAnim("Run*Str*Left");
    m_runDefs[2].anim = FindBestAnim("Run*Str*Right");
    m_runDefs[3].anim = FindBestAnim("Run*Backward*");
    m_runDefs[4].anim = FindBestAnim("Run_Stairs_Up");
    m_runDefs[5].anim = FindBestAnim("Run_Stairs_Down");
    m_runDefs[6].anim = FindBestAnim("Run*Stop");
    m_walkDefs[0].anim = FindBestAnim("Walk_Forward");
    m_walkDefs[1].anim = FindBestAnim("Walk_Backward");
    m_walkDefs[2].anim = FindBestAnim("Walk_Left*");
    m_walkDefs[3].anim = FindBestAnim("Walk_Right*");
    m_walkDefs[4].anim = FindBestAnim("Walk_Stairs_Up");
    m_walkDefs[5].anim = FindBestAnim("Walk_Stairs_Down");
    m_turnDefs[0].anim = FindBestAnim("Turn*L*");
    m_turnDefs[1].anim = FindBestAnim("Turn*R*");
    m_leanDefs[0].anim = FindBestAnim("Lean*Forward");
    m_leanDefs[1].anim = FindBestAnim("Lean*Backward");
    m_leanDefs[2].anim = FindBestAnim("Lean_Out_Left");
    m_leanDefs[3].anim = FindBestAnim("Lean_Out_Right");
    m_leanShootDefs[0].anim = FindBestAnim("LeanOut*L*Shoot");
    m_leanShootDefs[1].anim = FindBestAnim("LeanOut*R*Shoot");
    m_sneakDefs[0].anim = FindBestAnim("Sneak_Forward*");
    m_sneakDefs[1].anim = FindBestAnim("Sneak_Backward*");
    m_sneakDefs[2].anim = FindBestAnim("Sneak_Left*");
    m_sneakDefs[3].anim = FindBestAnim("Sneak_Right*");
    m_dragDefs[0].anim = FindBestAnim("Drag_Forward*");
    m_dragDefs[1].anim = FindBestAnim("Drag_Backward*");
    m_dragDefs[2].anim = FindBestAnim("Drag_Left*");
    m_dragDefs[3].anim = FindBestAnim("Drag_Right*");

    m_walk.Add(&m_walkDefs[0], ANIMTYPE_FORWARD, 1.0f);
    m_walk.Add(&m_walkDefs[1], ANIMTYPE_BACKWARD, 1.0f);
    m_walk.Add(&m_walkDefs[2], ANIMTYPE_LEFT, 1.0f);
    m_walk.Add(&m_walkDefs[3], ANIMTYPE_RIGHT, 1.0f);
    m_sneak.Add(&m_sneakDefs[0], ANIMTYPE_FORWARD, 1.0f);
    m_sneak.Add(&m_sneakDefs[1], ANIMTYPE_BACKWARD, 1.0f);
    m_sneak.Add(&m_sneakDefs[2], ANIMTYPE_LEFT, 1.0f);
    m_sneak.Add(&m_sneakDefs[3], ANIMTYPE_RIGHT, 1.0f);
    m_drag.Add(&m_dragDefs[0], ANIMTYPE_FORWARD, 1.0f);
    m_drag.Add(&m_dragDefs[1], ANIMTYPE_BACKWARD, 1.0f);
    m_drag.Add(&m_dragDefs[2], ANIMTYPE_LEFT, 1.0f);
    m_drag.Add(&m_dragDefs[3], ANIMTYPE_RIGHT, 1.0f);

    GetSettingsFromAnim(&m_runDefs[0]);
    GetSettingsFromAnim(&m_runDefs[1]);
    GetSettingsFromAnim(&m_runDefs[2]);
    if (!m_runDefs[1].anim)
        m_runDefs[1] = m_runDefs[0];
    if (!m_runDefs[2].anim)
        m_runDefs[2] = m_runDefs[0];
    GetSettingsFromAnim(&m_runDefs[3]);
    GetSettingsFromAnim(&m_runDefs[4]);
    GetSettingsFromAnim(&m_runDefs[5]);
    GetSettingsFromAnim(&m_runDefs[6]);
    GetSettingsFromAnim(&m_walkDefs[0]);
    GetSettingsFromAnim(&m_walkDefs[1]);
    GetSettingsFromAnim(&m_walkDefs[2]);
    GetSettingsFromAnim(&m_walkDefs[3]);
    GetSettingsFromAnim(&m_walkDefs[4]);
    GetSettingsFromAnim(&m_walkDefs[5]);
    GetSettingsFromAnim(&m_turnDefs[0]);
    GetSettingsFromAnim(&m_turnDefs[1]);
    GetSettingsFromAnim(&m_leanDefs[0]);
    GetSettingsFromAnim(&m_leanDefs[1]);
    GetSettingsFromAnim(&m_leanDefs[2]);
    GetSettingsFromAnim(&m_leanDefs[3]);
    GetSettingsFromAnim(&m_leanShootDefs[0]);
    GetSettingsFromAnim(&m_leanShootDefs[1]);

    vset(m_leanShootDefs[0].cycleDist, 70.0f, 0.0f, 0.0f);
    m_leanShootDefs[0].speed = 6.0f;
    vset(m_leanShootDefs[1].cycleDist, -70.0f, 0.0f, 0.0f);
    m_leanShootDefs[1].speed = 6.0f;

    GetSettingsFromAnim(&m_dragDefs[0]);
    GetSettingsFromAnim(&m_dragDefs[1]);
    GetSettingsFromAnim(&m_dragDefs[2]);
    GetSettingsFromAnim(&m_dragDefs[3]);
    GetSettingsFromAnim(&m_sneakDefs[0]);
    GetSettingsFromAnim(&m_sneakDefs[1]);
    GetSettingsFromAnim(&m_sneakDefs[2]);
    GetSettingsFromAnim(&m_sneakDefs[3]);
}

ZMovementGuide::ZMovementGuide(ZPlayer* player, unsigned int id)
    : ZMovementBaseMove(player, id)
{
    m_guideList = 0;
    m_onLadder = false;
    m_suppressLadderLook = false;
    m_guide = 0;
    m_splineTime = 0.0f;
    m_reverseGuide = false;
    m_ladderPhase = -1.0f;
    vset(m_guideOffset, 0.0f, 0.0f, 0.0f);
}

ZMovementGuide::~ZMovementGuide()
{
}

bool ZMovementGuide::Save(ZSaveGame* game)
{
    ZMovementBaseMove::Save(game);
    *game << m_splineTime;
    *game << g_pSysInterface->m_engine->GeomPtrToRef(m_guide);
    *game << g_pSysInterface->m_engine->GeomPtrToRef(m_guideList);
    *game << m_ladderTop;
    *game << m_guideOffset;
    *game << m_ladderPhase;
    *game << m_onLadder;
    *game << m_turnFromLadder;
    *game << m_guideDirection;
    *game << m_strafeLeft;
    *game << m_strafeRight;
    *game << m_suppressLadderLook;
    *game << m_reverseGuide;
    return true;
}

bool ZMovementGuide::Load(ZLoadGame* game)
{
    ZMovementBaseMove::Load(game);
    unsigned int guide, list;
    *game >> m_splineTime;
    *game >> guide;
    *game >> list;
    *game >> m_ladderTop;
    *game >> m_guideOffset;
    *game >> m_ladderPhase;
    *game >> m_onLadder;
    *game >> m_turnFromLadder;
    *game >> m_guideDirection;
    *game >> m_strafeLeft;
    *game >> m_strafeRight;
    *game >> m_suppressLadderLook;
    *game >> m_reverseGuide;
    m_guideList = static_cast<ZLIST*>(g_pSysInterface->m_engine->GeomRefToPtr(list));
    m_guide = static_cast<ZSHAPE*>(g_pSysInterface->m_engine->GeomRefToPtr(guide));
    return true;
}

void ZMovementGuide::ClassInit2()
{
    m_guideList = static_cast<ZLIST*>(g_pSysInterface->m_engine->m_pRoot->FindGeom("T1GuideList", 0));
}

void ZMovementGuide::GotControl()
{
    if (!m_guide)
        ModuleDebugBreak();
    m_player->SetContactGeom(g_pSysInterface->m_engine->GeomPtrToRef(m_guide));
    m_player->DisableCollision();
}

void ZMovementGuide::RemoveControl()
{
    m_player->EnableCollision();
}

bool ZMovementGuide::TerminateControl()
{
    return m_guide ? false : true;
}

bool ZMovementGuide::WantControl(const float* matrix, const float* position, const float* speed)
{
    float horizontal[3];
    vcpy(horizontal, speed);
    horizontal[1] = 0.0f;
    if (vlen2(horizontal) < REH2_GUIDE_EPSILON || !m_guideList)
        return false;
    if (m_guide)
        return true;
    float foot[3];
    vcpy(foot, position);
    foot[1] -= m_player->m_centerSize[1];
    m_reverseGuide = false;
    if (!m_guideList->m_refs)
        return false;
    RefRun run;
    m_guideList->m_refs->RunInitNxtRef(&run);
    for (unsigned int ref = m_guideList->m_refs->RunNxtRef(&run); run._RunPtr;
        ref = m_guideList->m_refs->RunNxtRef(&run))
    {
        ZSHAPE* guide = static_cast<ZSHAPE*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
        float local[3];
        vcpy(local, foot);
        local[1] += 105.0f;
        guide->GetLocalPoint(local);
        if (guide->GetPointBoundDistance(local) > 50.0f)
            continue;

        float candidates[2][3];
        float* segments[2];
        float point[3];
        unsigned int mask = 0;
        unsigned int i;
        for (i = 0; i != 2; ++i)
        {
            float* segment = guide->GetSegment((float)i, 0);
            float distance = guide->GetDistToSegment(point, segment, local);
            vcpy(candidates[i], point);
            segments[i] = segment;
            if (distance < 50.0f)
                mask |= 1 << i;
        }
        if (!mask)
            continue;

        // Reuse the two root-space endpoint buffers for velocity and approach direction.
        float velocity[3], direction[3];
        vcpy(velocity, candidates[0]);
        vcpy(direction, candidates[1]);
        guide->GetRootPoint(velocity);
        guide->GetRootPoint(direction);
        unsigned int higher = 0;
        if (direction[1] > velocity[1])
            higher = 1;
        for (i = 0; i != 2; ++i)
        {
            if (!(mask & (1 << i)))
                continue;
            float* segment = segments[i];

            vcpy(point, candidates[i]);
            vcpy(direction, point);
            guide->GetRootPoint(direction);
            vsub(direction, foot);
            direction[1] = 0.0f;
            if (vdot(direction, horizontal) < 0.0f)
                continue;
            guide->GetSplineVelocity(velocity, (float)i);
            guide->GetRootVect(velocity);
            if (!i)
                vneg(velocity);
            vnorm(velocity);
            float facing = vdot(velocity, matrix);
            if (higher != i && !(facing > 0.0f))
                continue;
            int flags = m_player->m_flags;
            if (!(flags & MoveWalkOrRun))
            {
                if (higher != i)
                    continue;
                facing = -1.0f;
            }
            m_reverseGuide = false;
            m_strafeLeft = false;
            m_strafeRight = false;
            vcpy(m_guideDirection, velocity);
            if (higher == i)
            {
                if (facing > 0.0f)
                    m_reverseGuide = true;
                else
                    vneg(m_guideDirection);
            }
            if (!(flags & MoveWalkOrRun))
            {
                if (flags & MoveStrafeLeft)
                    m_strafeLeft = true;
                else if (flags & MoveStrafeRight)
                    m_strafeRight = true;
            }

            m_guide = guide;
            m_splineTime = guide->GetTimeFromPos(local, segment);
            m_guide->GetSplinePos(point, m_splineTime);
            guide->GetRootPoint(point);
            point[1] -= 105.0f;
            vsub(m_guideOffset, foot, point);
            m_turnFromLadder = false;
            return true;
        }
    }
    return false;
}

void ZMovementGuide::CalcNewSpeed(const float* matrix, const float* position, float* move, float* turn)
{
    ZMovementBaseMove::CalcNewSpeed(matrix, position, move, turn);
    unsigned int flags = m_player->m_flags;
    vset(move, 0.0f, 0.0f, 0.0f);
    if (!(flags & MoveStrafe))
        m_strafeLeft = m_strafeRight = false;

    if (!(flags & MoveWalkOrRun))
    {
        if (!m_onLadder)
        {
            if (m_strafeLeft || m_strafeRight || m_reverseGuide)
            {
                flags = MoveWalk;
                if (!m_reverseGuide)
                    flags |= MoveBackward;
            }
        }
        else
        {
            if ((m_strafeLeft && (flags & MoveStrafeLeft)) || (m_strafeRight && (flags & MoveStrafeRight)))
                flags = MoveWalk | MoveBackward;
            else
            {
                if (m_reverseGuide)
                {
                    vneg(m_guideDirection);
                    m_reverseGuide = false;
                }
                return;
            }
        }
    }

    if (flags & MoveBackward)
    {
        vaddscalar(move, m_guideDirection, 1.0f);
        if (m_reverseGuide)
            vaddscalar(move, matrix + 3, 1.0f);
        else
            vaddscalar(move, matrix + 3, -1.0f);
    }
    else
    {
        vaddscalar(move, m_guideDirection, -1.0f);
        if (m_reverseGuide)
            vaddscalar(move, matrix + 3, -1.0f);
        else
            vaddscalar(move, matrix + 3, 1.0f);
    }
    float length = 3.0f;
    if (flags & MoveRun)
        length = 5.0f;
    vsetlen(move, length);
}

void ZMovementGuide::Move(const float* matrix, const float* position, float* newMatrix, float* newPosition, float* speed)
{
    float move[3], turn[3];
    CalcNewSpeed(matrix, position, move, turn);
    vcpy(speed, move);
    vscalar(move, DeltaTime() * 30.0f);
    vadd(newPosition, position, move);
    mcpy(newMatrix, matrix);
    RunGuide(position, newMatrix, newPosition, move);
}

void ZMovementGuide::RunGuide(const float* position, float* newMatrix, float* newPosition, float* move)
{
    if (!m_guide)
        return;

    int flags = m_player->m_flags;
    float point[3], velocity[3];
    if (vlen2(move) < REH2_GUIDE_EPSILON)
        m_guide->GetSplinePosVelocity(point, velocity, m_splineTime);
    else
    {
        float local[3];
        memcpy(local, move, sizeof(local));
        REH2_GUIDE_ADVANCE(m_guide, m_splineTime, point, velocity, local);
    }
    m_guide->GetRootPoint(point);
    point[1] -= 105.0f;
    vcpy(newPosition, point);
    m_guide->GetRootVect(velocity);
    float direction[3];
    vsub(direction, newPosition, position);
    vnorm(direction);
    vnorm(velocity);
    if (fast_fabs(velocity[1]) < 0.9f)
    {
        if (vdot(direction, velocity) < 0.0f)
            vneg(velocity);
        float next[3], forward[3];
        m_guide->GetLocalVect(direction);
        m_guide->GetSplinePosVelocity(point, next, m_splineTime, direction);
        m_guide->GetRootVect(next);
        m_guide->GetRootPoint(point);
        point[1] -= 105.0f;
        vnorm(next);
        vcpy(forward, newMatrix);
        if ((flags & MoveWalkOrRun) && (m_turnFromLadder || (m_onLadder && m_reverseGuide)))
        {
            m_turnFromLadder = true;
            vneg(velocity);
            vangpul(next, forward, velocity, 10.0f * (3.14159265f / 180.0f));
            vnorm(newMatrix, next);
            vset(newMatrix + 3, 0.0f, 1.0f, 0.0f);
            GuideFacing(newMatrix);
        }
        m_onLadder = false;
    }
    else
    {
        float start[3], end[3], facing[3];
        float* segment = m_guide->GetSegment(m_splineTime, 0);
        REH2_GUIDE_SEGMENT(m_guide, segment, start, end, velocity);
        if (start[1] < end[1])
        {
            vneg(velocity);
            SwapGuideEnds(start, end);
        }
        vcpy(m_ladderTop, start);
        m_ladderTop[1] -= 105.0f;
        vangpul(facing, newMatrix, velocity, 10.0f * (3.14159265f / 180.0f));
        vcpy(newMatrix, facing);
        vnorm(newMatrix);
        vset(newMatrix + 3, 0.0f, 1.0f, 0.0f);
        GuideFacing(newMatrix);
        m_onLadder = true;
    }

    REH2_GUIDE_DECAY(m_guideOffset, velocity);
    vadd(newPosition, m_guideOffset);
    newPosition[1] += m_player->m_centerSize[1];
    if (m_splineTime >= 1.0f || m_splineTime <= 0.0f)
    {
        m_splineTime = 0.0f;
        m_guide = 0;
    }
}

float ZMovementGuide::GetActiveAnim(AnimHeader** anim, const float* matrix, const float* position,
    const float* newMatrix, const float* newPosition)
{
    if (!m_onLadder)
        return ZMovementBaseMove::GetActiveAnim(anim, matrix, position, newMatrix, newPosition);
    m_animTime = 0.75f;
    *anim = m_climbLadder;
    float previous = m_ladderPhase;
    float foot[3], difference[3];
    vcpy(foot, newPosition);
    foot[1] -= m_player->m_centerSize[1];
    vsub(difference, m_ladderTop, foot);
    float height = difference[1];
    int ground = m_player->GetGroundIdx();
    if (g_pSysInterface->m_sound)
        m_player->SetGroundMaterial(g_pSysInterface->m_sound->FindMaterial("Carpet"));

    float phase;
    if (height < 150.0f)
    {
        if (height < 0.0f)
            height = 0.0f;
        m_ladderPhase = 1.0f - height * (1.0f / 150.0f);
        if (m_ladderPhase < 0.0f)
            m_ladderPhase = 0.0f;
        if (m_ladderPhase > 1.0f)
            m_ladderPhase = 1.0f;
        phase = (23.0f / 57.0f) + m_ladderPhase * (34.0f / 57.0f);
        if (previous >= 0.0f && fast_fabs(previous - m_ladderPhase) < 0.5f)
        {
            if ((previous <= 0.1f && m_ladderPhase > 0.1f) ||
                (previous > 0.45f && m_ladderPhase < 0.45f) ||
                (previous <= 0.65f && m_ladderPhase > 0.65f))
                m_player->PlaySoundFootStep(true);
            else if ((previous <= 0.35f && m_ladderPhase > 0.35f) ||
                (previous > 0.05f && m_ladderPhase <= 0.05f) ||
                (previous > 0.65f && m_ladderPhase <= 0.65f))
                m_player->PlaySoundFootStep(false);
        }
    }
    else
    {
        m_ladderPhase = height * (1.0f / 50.0f);
        m_ladderPhase = 1.0f - FloatRemainder(m_ladderPhase, 1.0f);
        phase = m_ladderPhase * (23.0f / 57.0f);
        if (previous >= 0.0f && fast_fabs(previous - m_ladderPhase) < 0.5f)
        {
            if (REH2_CROSSES_FOOTSTEP(previous, m_ladderPhase, 0.25f, 0.75f))
                m_player->PlaySoundFootStep(true);
            else if (REH2_CROSSES_FOOTSTEP(previous, m_ladderPhase, 0.75f, 0.25f))
                m_player->PlaySoundFootStep(false);
        }
    }
    m_player->SetGroundMaterial(ground);
    return phase;
}

#undef REH2_CROSSES_FOOTSTEP

void ZMovementGuide::GetAnims()
{
    ZMovementBaseMove::GetAnims();
    m_climbLadder = FindBestAnim("Climb_Ladder");
}

ZMovementAction::ZMovementAction(ZPlayer* player, unsigned int id)
    : ZMovementBase(player, id)
{
    m_active = false;
}

ZMovementAction::~ZMovementAction()
{
}

bool ZMovementAction::WantControl(const float*, const float*, const float*)
{
    if (m_player->m_flags & MoveAction)
        return m_active ? true : false;
    return false;
}

void ZMovementAction::AnimEnd()
{
    m_active = false;
}

void ZMovementAction::Move(const float* matrix, const float* position, float* newMatrix, float* newPosition, float* speed)
{
    ZMovementBase::Move(matrix, position, newMatrix, newPosition, speed);
}

void ZMovementAction::GetAnims()
{
    m_climbOn = FindBestAnim("*Clim*On*");
}

float ZMovementAction::GetActiveAnim(AnimHeader**, const float*, const float*, const float*, const float*)
{
    return 0.0f;
}

ZMovementAnimation::ZMovementAnimation(ZPlayer* player, unsigned int id)
    : ZMovementBase(player, id)
{
}

ZMovementAnimation::~ZMovementAnimation()
{
}

bool ZMovementAnimation::WantControl(const float*, const float*, const float*)
{
    return false;
}

void ZMovementAnimation::Move(const float* matrix, const float* position, float* newMatrix, float* newPosition, float* speed)
{
    GetActiveAnimMovement(matrix, position, newMatrix, newPosition);
    vsub(speed, newPosition, position);
    vscalar(speed, 1.0f / (DeltaTime() * 60.0f));
    CheckCollision(matrix, position, newMatrix, newPosition, speed);
}

float ZMovementAnimation::GetActiveAnim(AnimHeader**, const float*, const float*, const float*, const float*)
{
    return 0.0f;
}
