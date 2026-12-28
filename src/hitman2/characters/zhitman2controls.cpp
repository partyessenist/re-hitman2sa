#include "zhitman2controls.h"
#include "zhitman2.h"
#include "engine/enginedata/enginedatabase.h"
#include "engine/enginedata/savegame.h"
#include "engine/enginedata/loadgame.h"
#include "engine/geomsextend/zmovement.h"
#include "engine/system/sysinput.h"
#include "engine/system/actions.h"
#include "engine/system/cconfiguration.h"
#include "engine/system/sysinterface.h"
#include "engine/zstdlib/zmath_inline.h"
#include "engine/zstdlib/trigonometry.h"

// Inferred input masks, before the conversion to ZPlayer status.
enum ControlInputFlags
{
    InputForward = 1,
    InputBack = 2,
    InputLeft = 4,
    InputRight = 8,
    InputRun = 0x10,
    InputSneak = 0x20,
    InputCrouch = 0x40,
    InputTurnRight = 0x100,
    InputTurnLeft = 0x200,

    InputDirection = InputForward | InputBack | InputLeft | InputRight
};

ZHitman2ControlsBase::ZHitman2ControlsBase(ZHITMAN2* owner)
{
    m_flags = 0;
    m_strafe = 0.0f;
    m_forward = 0.0f;
    m_owner = owner;
    m_turnSpeedScale = 1.0f;
}

void ZHitman2ControlsBase::UpdateInput()
{
    m_flags = 0;
    m_strafe = 0.0f;
    m_forward = 0.0f;
    float value = g_pSysInterface->m_actions->CheckActionAnalog(m_owner->m_forwardAction, 0);
    if (value != 0.0f)
    {
        m_forward = value;
        m_flags |= InputForward;
    }
    else
    {
        value = g_pSysInterface->m_actions->CheckActionAnalog(m_owner->m_backAction, 0);
        if (value != 0.0f)
        {
            m_forward = -value;
            m_flags |= InputBack;
        }
        else
            m_forward = 0.0f;
    }
    value = g_pSysInterface->m_actions->CheckActionAnalog(m_owner->m_rightAction, 0);
    if (value != 0.0f)
    {
        m_strafe = value;
        m_flags |= InputRight;
    }
    else
    {
        value = g_pSysInterface->m_actions->CheckActionAnalog(m_owner->m_leftAction, 0);
        if (value != 0.0f)
        {
            m_strafe = -value;
            m_flags |= InputLeft;
        }
        else
            m_strafe = 0.0f;
    }
    m_flags |= g_pSysInterface->m_actions->CheckAction(m_owner->m_runAction, 0) ? InputRun : 0;
    m_flags |= g_pSysInterface->m_actions->CheckAction(m_owner->m_sneakAction, 0) ? InputSneak : 0;
    m_flags |= g_pSysInterface->m_actions->CheckAction(m_owner->m_crouchAction, 0) ? InputCrouch : 0;
}

void ZHitman2ControlsBase::ControlBody()
{
}

bool ZHitman2ControlsBase::IsLookAroundActive()
{
    return m_owner->m_lookAround;
}

void ZHitman2ControlsBase::ControlBodyStrafeBase()
{
    bool forward = (m_flags & InputForward) != 0;
    bool back = (m_flags & InputBack) != 0;
    bool left = (m_flags & InputLeft) != 0;
    bool right = (m_flags & InputRight) != 0;
    bool run = m_owner->m_gamepadConfig == 0 ?
        (((m_flags & InputRun) != 0) | m_owner->m_runToggle) : ((m_flags & InputRun) != 0);
    bool sneak = (m_flags & InputSneak) != 0;
    bool crouch = (m_flags & InputCrouch) != 0;
    int& flags = m_owner->m_flags;
    unsigned int& movement = m_owner->m_hm2Movement;
    if (forward)
    {
        if (run && !sneak && !crouch && !m_owner->m_guide->m_onLadder)
            flags |= MoveRun;
        else
            flags |= MoveWalk;
    }
    if (back)
    {
        flags |= MoveBackward;
        if (run && !sneak && !crouch && !m_owner->m_guide->m_onLadder)
            flags |= MoveRun;
        else
            flags |= MoveWalk;
    }
    if (left)
    {
        if (run && !sneak && !crouch)
        {
            flags |= MoveRun;
            if (!forward && !back)
                movement |= HM2RunLeft;
            else
                flags |= MoveStrafeLeft;
        }
        else
            flags |= MoveStrafeLeft;
    }
    if (right)
    {
        if (run && !sneak && !crouch)
        {
            flags |= MoveRun;
            if (!forward && !back)
                movement |= HM2RunRight;
            else
                flags |= MoveStrafeRight;
        }
        else
            flags |= MoveStrafeRight;
    }
    m_owner->m_hasInput = m_flags != 0;
}

bool ZHitman2ControlsBase::Save(ZSaveGame* game)
{
    *game << g_pSysInterface->m_engine->GeomPtrToRef(m_owner);
    *game << m_turnSpeedScale;
    return true;
}

bool ZHitman2ControlsBase::Load(ZLoadGame* game)
{
    unsigned int ref;
    *game >> ref;
    m_owner = static_cast<ZHITMAN2*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
    *game >> m_turnSpeedScale;
    return true;
}

ZHitman2ControlMouse::ZHitman2ControlMouse(ZHITMAN2* owner)
    : ZHitman2ControlsBase(owner)
{
}

void ZHitman2ControlMouse::ControlBody()
{
    ZHitman2ControlsBase::ControlBody();
}

inline void ZHitman2ControlsBase::ApplyRelativeTurn(float speed)
{
    float frame = g_pSysInterface->m_frameDelta * 60.0f;
    if (frame < 0.0001220703125f)
        speed = 0.0f;
    else
        speed /= frame;
    if (m_owner->m_binocularMode)
        speed = (1.0f - m_owner->m_scopeZoom * 0.75f) * speed * 0.5f;
    speed += m_owner->GetWeaponRecoilX();
    if (speed > 0.0001220703125f)
    {
        m_owner->m_flags |= MoveTurnRight;
        m_owner->m_turnSpeed = speed;
    }
    else if (speed < -0.0001220703125f)
    {
        m_owner->m_flags |= MoveTurnLeft;
        m_owner->m_turnSpeed = -speed;
    }
}

void ZHitman2ControlMouse::ControlBodyTurnBase()
{
    if (IsLookAroundActive())
        return;
    float speed = g_pSysInterface->GetConfiguration()->GetMouseSpeed() * g_pSysInterface->m_mouseDelta[0] * 0.05f;
    ApplyRelativeTurn(speed);
}

ZHitman2ControlGamepadBase::ZHitman2ControlGamepadBase(ZHITMAN2* owner)
    : ZHitman2ControlsBase(owner)
{
    m_flag = false;
}

void ZHitman2ControlGamepadBase::UpdateInput()
{
    m_flags = 0;
    m_strafe = 0.0f;
    m_forward = 0.0f;
    const SGameController* input = g_pSysInput->GetGameControllerInput(g_pSysInput->m_controller);
    float length = fast_sqr(input->m_fX[0] * input->m_fX[0] + input->m_fY[0] * input->m_fY[0]);
    float inverse = 1.0f / length;
    float angle = (float)atan2(input->m_fX[0] * inverse, -input->m_fY[0] * inverse);
    const float radians = 3.14159265f / 180.0f;
    if (length > 0.0001220703125f)
    {
        if (angle > -60.0f * radians && angle < 60.0f * radians)
        {
            m_flags |= InputForward;
            m_forward = length;
        }
        else if (angle > 120.0f * radians || angle < -120.0f * radians)
        {
            m_flags |= InputBack;
            m_forward = -length;
        }
        else
            m_forward = 0.0f;
        if (angle > 30.0f * radians && angle < 150.0f * radians)
        {
            m_flags |= InputRight;
            m_strafe = length;
        }
        else if (angle < -30.0f * radians && angle > -150.0f * radians)
        {
            m_flags |= InputLeft;
            m_strafe = -length;
        }
        else
            m_strafe = 0.0f;
    }
    if (m_owner->m_gamepadConfig == 0)
        m_flags |= g_pSysInterface->m_actions->CheckAction(m_owner->m_runAction, 0) ? InputRun : 0;
    else if (m_owner->m_gamepadConfig == 1 && !bool(m_owner->IsDraggingBody()) && length > 0.96f)
        m_flags |= InputRun;
    bool active = false;
    if (g_pSysInterface->m_actions->CheckAction(m_owner->m_cameraUp, 0) ||
        g_pSysInterface->m_actions->CheckAction(m_owner->m_cameraDown, 0))
        active = true;
    if (g_pSysInterface->m_actions->CheckAction(m_owner->m_turnRight, 0))
    {
        m_flags |= InputTurnRight;
        active = true;
    }
    else if (g_pSysInterface->m_actions->CheckAction(m_owner->m_turnLeft, 0))
    {
        m_flags |= InputTurnLeft;
        active = true;
    }
    m_owner->m_inputScale->m_active = active;
    m_flags |= g_pSysInterface->m_actions->CheckAction(m_owner->m_sneakAction, 0) ? InputSneak : 0;
    m_flags |= g_pSysInterface->m_actions->CheckAction(m_owner->m_crouchAction, 0) ? InputCrouch : 0;
}

void ZHitman2ControlGamepadBase::ControlBody()
{
    ZHitman2ControlsBase::ControlBody();
    if (m_owner->m_runToggle && !(m_flags & InputDirection))
        m_owner->m_runToggle = false;
    float scale;
    if (g_pSysInterface->m_actions->CheckAction(m_owner->m_aimSpeedAction, 0))
    {
        scale = 0.2f;
        m_turnSpeedScale = 0.2f;
        m_flag = false;
    }
    else
    {
        scale = 1.0f;
        m_turnSpeedScale = 1.0f;
    }
    m_owner->m_aimScale = scale;
}

void ZHitman2ControlGamepadBase::ControlBodyTurnBase()
{
    if ((m_flags & InputTurnRight) || (m_flags & InputTurnLeft))
    {
        float speed;
        if (m_flags & InputTurnRight)
        {
            speed = g_pSysInterface->m_actions->GetActionValue(m_owner->m_turnRight) * m_turnSpeedScale * 0.025f;
            m_owner->m_flags |= MoveTurnRight;
        }
        else if (m_flags & InputTurnLeft)
        {
            speed = g_pSysInterface->m_actions->GetActionValue(m_owner->m_turnLeft) * m_turnSpeedScale * 0.025f;
            m_owner->m_flags |= MoveTurnLeft;
        }
        if (m_owner->m_scopeMode)
            speed = (1.0f - m_owner->m_scopeZoom * 0.75f) * speed * 0.25f;
        float scale = m_owner->m_inputScale->m_value;
        speed *= scale;
        m_owner->m_turnSpeed = speed * g_pSysInterface->GetConfiguration()->GetMouseSpeed();
    }
}

ZHitman2ControlP5::ZHitman2ControlP5(ZHITMAN2* owner)
    : ZHitman2ControlsBase(owner)
{
}

void ZHitman2ControlP5::ControlBodyTurnBase()
{
    if (IsLookAroundActive())
        return;
    P5InputData* glove = g_pSysInput->GetP5Input();
    if (glove->clutch)
        return;
    float speed = g_pSysInterface->GetConfiguration()->GetMouseSpeed() * glove->delta[0] * 0.1f;
    ApplyRelativeTurn(speed);
}
