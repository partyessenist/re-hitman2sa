#ifndef REH2_PARAMPARTICLE_INLINE_H
#define REH2_PARAMPARTICLE_INLINE_H

// The parametric and ring particles switch to the quadratic path below
// the same drag threshold.
#define REH2_PARTICLE_DRAG_THRESHOLD 0.001f

// Keep the vector arguments and x87 scale expressions in the caller.
// Passing them through VC6 inline functions changes their lifetimes.
#define REH2_PARTICLE_POS(POS, C1, C2, G, FACTOR, GRAVITY_FACTOR) \
    (vaddscalar(POS, C1, C2, FACTOR), vaddscalar(POS, G, GRAVITY_FACTOR))

#define REH2_PARTICLE_COEFFICIENTS(C1, C2, POS, VEL, G, INV_DRAG) \
    (vsub(C2, G, VEL), vscalar(C2, INV_DRAG), vsub(C1, POS, C2))

#endif
