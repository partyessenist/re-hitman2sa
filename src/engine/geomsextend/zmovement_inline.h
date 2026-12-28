#ifndef REH2_ZMOVEMENT_INLINE_H
#define REH2_ZMOVEMENT_INLINE_H

// Project the horizontal displacement onto the normalized animation cycle.
// The caller supplies the scratch vector. The helper name is provisional.
inline float MovementCycleAdvance(float* move, const float* position, const float* newMatrix, const float* newPosition,
                                  const float* cycle, float length)
{
    vsub(move, newPosition, position);
    vmtmul(move, newMatrix);
    move[1] = 0.0f;
    return fast_fabs(vdot(move, cycle)) / length;
}

// Shared between base movement and the truck guide. The helper name is provisional.
inline void ApplyMovementTurn(float* newMatrix, const float* matrix, float* turn, float scale)
{
    vscalar(turn, scale);
    mcpy(newMatrix, matrix);
    if (turn[0] || turn[1] || turn[2])
    {
        mrot(newMatrix, turn);
        vnorm(newMatrix);
        vcross(newMatrix + 6, newMatrix + 3, newMatrix);
        vnorm(newMatrix + 6);
        vcross(newMatrix + 3, newMatrix, newMatrix + 6);
    }
}

// Shared by the engine guide and the truck guide. The helper names are provisional.
static inline void SwapGuideEnds(float* start, float* end)
{
    float temp[3];
    vcpy(temp, end);
    vcpy(end, start);
    vcpy(start, temp);
}

static __forceinline void GuideFacing(float* newMatrix)
{
    vcross(newMatrix + 6, newMatrix + 3, newMatrix);
    vnorm(newMatrix + 6);
    vcross(newMatrix, newMatrix + 6, newMatrix + 3);
    vnorm(newMatrix);
}

// Both guides compare squared displacement, velocity length and
// segment time against the same value.
#define REH2_GUIDE_EPSILON (1.0f / 8192.0f)

// These inferred macros require simple lvalues. Keeping the calls in
// the two movement methods preserves the VC6 vnorm and vcpy choices.
// Each caller copies its displacement into LOCAL before projecting it.
#define REH2_GUIDE_ADVANCE(SHAPE, TIME, POINT, VELOCITY, LOCAL) \
    do { \
        (SHAPE)->GetLocalVect(LOCAL); \
        (TIME) = (SHAPE)->GetSplinePosVelocity(POINT, VELOCITY, TIME, LOCAL); \
        if (vlen(VELOCITY) < REH2_GUIDE_EPSILON) \
        { \
            (SHAPE)->GetSplinePosVelocity(POINT, VELOCITY, 1.0f, LOCAL); \
            vset(VELOCITY, 0.0f, 0.0f, 1.0f); \
        } \
    } while (0)

#define REH2_GUIDE_SEGMENT(SHAPE, SEGMENT, START, END, VELOCITY) \
    do { \
        vcpy(END, (SEGMENT) + 9); \
        vcpy(START, SEGMENT); \
        (SHAPE)->GetRootPoint(END); \
        (SHAPE)->GetRootPoint(START); \
        float startTime = (SHAPE)->GetSegmentStartTime(SEGMENT); \
        (SHAPE)->GetSplineVelocity(VELOCITY, startTime - REH2_GUIDE_EPSILON); \
        (SHAPE)->GetRootVect(VELOCITY); \
    } while (0)

#define REH2_GUIDE_DECAY(OFFSET, VELOCITY) \
    (vnorm(VELOCITY, OFFSET) < 2.0f ? vset(OFFSET, 0.0f, 0.0f, 0.0f) \
                                  : vaddscalar(OFFSET, VELOCITY, -2.0f))

static inline float AdvanceStand(ZAnimDefsListRandom& list, AnimHeader** anim, float& phase)
{
    ZAnimDefs* defs = list.GetAnim(phase);
    if (defs)
        *anim = defs->anim;
    return phase = list.GetFramePrc(phase);
}

#endif
