#ifndef REH2_RAGDOLL_PARTICLE_H
#define REH2_RAGDOLL_PARTICLE_H

// Provisional names for the default system's particle indices. The two
// waist points use opposite lateral offsets on the same spine bone.
namespace RagdollParticle
{
    enum
    {
        Head, Neck, RightShoulder, LeftShoulder,
        RightElbow, RightWaist, LeftWaist, LeftElbow,
        RightHip, LeftHip, RightWrist, LeftWrist,
        RightKnee, LeftKnee, RightAnkle, LeftAnkle,
        Count
    };
    enum { ConstraintCount = 24, SpecialCount = 13 };
}

#endif
