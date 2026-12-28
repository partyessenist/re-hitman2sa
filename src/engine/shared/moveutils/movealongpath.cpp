#include "engine/shared/moveutils/movealongpath.h"
#include "engine/system/sysinterface.h"
#include "engine/enginedata/enginedatabase.h"
#include "engine/geomsbase/zshape.h"
#include "engine/enginedata/savegame.h"
#include "engine/enginedata/loadgame.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zmath_inline.h"
#include "engine/geomsbase/geomorigin.h"

CMoveAlongPath::CMoveAlongPath()
{
    value = 0.0f;
    destination = 1.0f;
    direction = 1.0f;
    lookAhead = 4.0f;
    turnAngle = 0.0f;
    turnState = Straight;
    m_pPath = 0;
    m_pNextPath = 0;
    nextValue = 0.0f;
    moveState = Idle;
    arrived = true;
    paused = false;
    speed = 0.0f;
    acceleration = 0.0f;
    targetSpeed = 1.0f;
    startAccel = 1.0f;
    cruiseSpeed = 1.0f;
    vset(position, 1.0f, 1.0f, 1.0f);
    vset(tangent, 1.0f, 1.0f, 1.0f);
}

bool CMoveAlongPath::Save(ZSaveGame* game)
{
    *game << value;
    *game << position;
    *game << tangent;
    *game << direction;
    *game << speed;
    *game << acceleration;
    *game << targetSpeed;
    *game << distance;
    *game << arrived;
    *game << turnAngle;
    game->Add(&turnState, sizeof(turnState));
    game->Add(&moveState, sizeof(moveState));
    *game << frameTime;
    *game << nextValue;
    *game << stopAtDest;
    *game << destination;
    *game << paused;
    *game << g_pSysInterface->m_engine->GeomPtrToRef(m_pPath);
    *game << g_pSysInterface->m_engine->GeomPtrToRef(m_pNextPath);
    *game << length;
    *game << cruiseSpeed;
    *game << startAccel;
    *game << stopAccel;
    *game << lookAhead;
    return true;
}

bool CMoveAlongPath::Load(ZLoadGame* game)
{
    *game >> value;
    *game >> position;
    *game >> tangent;
    *game >> direction;
    *game >> speed;
    *game >> acceleration;
    *game >> targetSpeed;
    *game >> distance;
    *game >> arrived;
    *game >> turnAngle;
    game->Get(&turnState, sizeof(turnState));
    game->Get(&moveState, sizeof(moveState));
    *game >> frameTime;
    *game >> nextValue;
    *game >> stopAtDest;
    *game >> destination;
    *game >> paused;
    unsigned int pathRef;
    *game >> pathRef;
    m_pPath = (ZSHAPE*)g_pSysInterface->m_engine->GeomRefToPtr(pathRef);
    unsigned int nextPathRef;
    *game >> nextPathRef;
    m_pNextPath = (ZSHAPE*)g_pSysInterface->m_engine->GeomRefToPtr(nextPathRef);
    *game >> length;
    *game >> cruiseSpeed;
    *game >> startAccel;
    *game >> stopAccel;
    *game >> lookAhead;
    return true;
}

inline void CMoveAlongPath::Load2()
{
}

bool CMoveAlongPath::Initialized() const
{
    return m_pPath ? true : false;
}

void CMoveAlongPath::FrameUpdate()
{
    if (Initialized())
    {
        frameTime = g_pSysInterface->m_frameDelta;
        UpdateDistToDest();
        CheckForStop();
        UpdatePosition();
        UpdateSpeed();
        turnAngle = CalcTurnAngle(value, 50.0f);
        if (lookAhead != 0.0f)
            UpdateTurnState();
    }
}

void CMoveAlongPath::InitSplineVal(float initial)
{
    value = initial;
    if (initial == 0.0f)
    {
        destination = 1.0f;
        direction = 1.0f;
    }
    else if (initial == 1.0f)
    {
        destination = 0.0f;
        direction = -1.0f;
    }
    SetSplineVal(value);
    turnAngle = CalcTurnAngle(value, 50.0f);
    speed = 0.0f;
    acceleration = 0.0f;
    turnState = Straight;
    moveState = Idle;
    paused = false;
    arrived = false;
}

void CMoveAlongPath::SetPath(ZSHAPE* shape, float initial)
{
    if (shape)
    {
        m_pPath = shape;
        m_pNextPath = 0;
        length = shape->GetShapeLen();
        InitSplineVal(initial);
    }
}

void CMoveAlongPath::ChangePath(ZSHAPE* shape, float initial)
{
    if (shape)
    {
        m_pPath = shape;
        m_pNextPath = 0;
        length = shape->GetShapeLen();
        moveState = ChangingPath;
        value = initial;
        if (initial == 0.0f)
        {
            destination = 1.0f;
            direction = 1.0f;
        }
        else
        {
            destination = 0.0f;
            direction = -1.0f;
        }
        arrived = false;
        FrameUpdate();
    }
}

void CMoveAlongPath::SetPath(unsigned int ref, float initial)
{
    if (ref)
    {
        ZSHAPE* shape = (ZSHAPE*)g_pSysInterface->m_engine->GeomRefToPtr(ref);
        SetPath(shape, initial);
    }
}

void CMoveAlongPath::SetNextPath(unsigned int ref, float value)
{
    if (ref)
    {
        m_pNextPath = (ZSHAPE*)g_pSysInterface->m_engine->GeomRefToPtr(ref);
        nextValue = value;
    }
}

// Both forwarding methods survive out of line in the earlier Windows image.
inline float CMoveAlongPath::GetClosestPoint(float from, const float* point, float range)
{
    return m_pPath->GetClosestPoint(from, point, range);
}

void CMoveAlongPath::MoveToSplineVal(float target, bool stop)
{
    stopAtDest = stop;
    destination = target;
    destination = target < 0.0f ? 0.0f : target > 1.0f ? 1.0f : target;
    if (destination - value < 0.0f)
        direction = -1.0f;
    else
        direction = 1.0f;
    if (Turning())
        turnState = InTurn;
    else
        turnState = Straight;
    paused = false;
    moveState = Moving;
    SetTargetSpeed(cruiseSpeed, startAccel);
    UpdateDistToDest();
    UpdatePosition();
}

float CMoveAlongPath::FindSplineVal(const float* point, float range)
{
    return m_pPath->GetClosestPoint(0.0f, point, range);
}

float CMoveAlongPath::FindSplineVal(unsigned int ref, float range)
{
    ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(ref);
    if (geom)
    {
        float point[3];
        OriginInRoot(point, geom);
        return FindSplineVal(point, range);
    }
    return -1.0f;
}

float CMoveAlongPath::OffsetSplineVal(float offset)
{
    float result = value + offset / length;
    return result < 0.0f ? 0.0f : result > 1.0f ? 1.0f : result;
}

void CMoveAlongPath::AddDistance(float offset)
{
    SetSplineVal(OffsetSplineVal(offset));
}

void CMoveAlongPath::TempStop(float range)
{
    float decel = CalcAcceleration(range, 0.0f);
    if (paused && decel < fast_fabs(acceleration))
        return;
    SetTargetSpeed(0.0f, decel);
    paused = true;
}

void CMoveAlongPath::Continue()
{
    SetTargetSpeed(cruiseSpeed, startAccel);
    moveState = Moving;
    paused = false;
}

void CMoveAlongPath::SetTargetSpeed(float target, float accel)
{
    targetSpeed = target;
    acceleration = accel;
    if (target < speed)
        acceleration = -accel;
}

static inline void ClampSplineVal(float& at, float t)
{
    at = t;
    if (t < 0.0f)
        at = 0.0f;
    else if (t > 1.0f)
        at = 1.0f;
}

// The earlier Windows method uses the stored tangent. SLUS samples
// the shape at the current value and transforms its velocity instead.
inline void CMoveAlongPath::GetDirToSplineVal(float (&dir)[3], float t)
{
    float at;
    ClampSplineVal(at, t);
    float sign = 1.0f;
    if (at - value < 0.0f)
        sign = -1.0f;
    vcpy(dir, tangent);
    vscalar(dir, sign);
}

void CMoveAlongPath::GetPosDir(float (&pos)[3], float (&dir)[3], float t)
{
    float at;
    ClampSplineVal(at, t);
    if (m_pPath)
    {
        m_pPath->GetSplinePosVelocity(pos, dir, at);
        m_pPath->GetRootPoint(pos);
        m_pPath->GetRootVect(dir);
        vscalar(dir, direction);
        vnorm(dir);
    }
    else
    {
        vset(pos, 0.0f, 0.0f, 0.0f);
        vset(dir, 0.0f, 0.0f, 0.0f);
    }
}

void CMoveAlongPath::SetMoveParams(float target, float accel, float decel)
{
    cruiseSpeed = target;
    startAccel = accel;
    stopAccel = decel;
    if (target < 1.0f)
        cruiseSpeed = 1.0f;
    if (accel < 1.0f)
        startAccel = 1.0f;
    if (decel < 1.0f)
        stopAccel = 1.0f;
    if (moveState == Moving)
        SetTargetSpeed(cruiseSpeed, startAccel);
}

float CMoveAlongPath::CalcTurnAngle(float t, float ahead)
{
    if (!m_pPath)
        return 0.0f;
    float pos[3], d1[3], d2[3], cross[3];
    m_pPath->GetSplinePosVelocity(pos, d1, t);
    t += ahead / length * direction;
    if (t < 0.0f)
        t = 0.0f;
    else if (t > 1.0f)
        t = 1.0f;
    m_pPath->GetSplinePosVelocity(pos, d2, t);
    float angle = vangle(d1, d2);
    vcross(cross, d1, d2);
    return cross[1] < 0.0f ? -angle : angle;
}

void CMoveAlongPath::SetSplineVal(float t)
{
    value = t;
    value = t < 0.0f ? 0.0f : t > 1.0f ? 1.0f : t;
    GetPosDir(position, tangent, value);
}

void CMoveAlongPath::UpdateDistToDest()
{
    distance = (destination - value) * length * direction;
    if (distance <= 1.0f / 8192.0f)
    {
        if (m_pNextPath)
            ChangePath(m_pNextPath, nextValue);
        arrived = true;
    }
    else
        arrived = false;
    // The second test uses >= on both targets.
    if (distance >= 5.0f && moveState == Braking && fast_fabs(speed) <= 1.0f / 8192.0f)
        arrived = true;
}

void CMoveAlongPath::CheckForStop()
{
    if (stopAtDest && moveState == Moving && CalcDistance(stopAccel, 0.0f) >= distance)
    {
        float decel = fast_fabs(CalcAcceleration(distance + 10.0f, 0.0f));
        SetTargetSpeed(0.0f, decel);
        moveState = Braking;
    }
}

float CMoveAlongPath::CalcDistance(float accel, float target)
{
    float delta = target - speed;
    float squared = delta * delta;
    return squared / accel * 0.5f;
}

float CMoveAlongPath::CalcAcceleration(float range, float target)
{
    float delta = target - speed;
    float squared = delta * delta;
    return squared / range * 0.5f;
}

void CMoveAlongPath::UpdateSpeed()
{
    speed += frameTime * acceleration;
    if (acceleration > 0.0f)
    {
        if (speed > targetSpeed)
        {
            speed = targetSpeed;
            acceleration = 0.0f;
        }
    }
    else if (acceleration < 0.0f && speed < targetSpeed)
    {
        speed = targetSpeed;
        acceleration = 0.0f;
    }
}

void CMoveAlongPath::UpdatePosition()
{
    float step = frameTime * speed;
    SetSplineVal(value + step / length * direction);
}

void CMoveAlongPath::UpdateTurnState()
{
    switch (turnState)
    {
    case Straight:
        if (TurnAhead())
            turnState = Approaching;
        break;
    case Approaching:
        turnState = Entering;
        break;
    case Entering:
        if (Turning())
            turnState = InTurn;
        break;
    case InTurn:
        if (!Turning())
            turnState = Leaving;
        break;
    case Leaving:
        turnState = Straight;
        break;
    }
}

bool CMoveAlongPath::TurnAhead()
{
    float pos[3], dir[3];
    float ahead = lookAhead * speed * direction;
    GetPosDir(pos, dir, value + ahead / length);
    return vangle(dir, tangent) > 0.78539816f;
}

bool CMoveAlongPath::Turning()
{
    float angle = turnAngle;
    return fast_fabs(angle) > 0.017453293f;
}

inline void CMoveAlongPath::DebugDraw(float t)
{
    if (m_pPath)
        m_pPath->DebugDraw(t);
}
