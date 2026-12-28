#ifndef REH2_ZACTOR_HIT_H
#define REH2_ZACTOR_HIT_H

#include "engine/zstdlib/zbonecontrol.h"
#include <string.h>

// The actor and boid script handlers share this payload. Names are provisional.
struct ActorHit
{
    float point[3];
    float direction[3];
    int damage;
    unsigned int source;
    char* animation;
    int type;
    int part;

    // Actors pass SBoneDefinition::BodyPart. ZBoid passes the bone index directly.
    void SetPart(int bone)
    {
        switch (bone)
        {
        case BodyPart::LeftLeg: part = 5; break;
        case BodyPart::RightLeg: part = 6; break;
        case BodyPart::LeftArm: part = 3; break;
        case BodyPart::RightArm: part = 4; break;
        case BodyPart::Torso: part = 2; break;
        case BodyPart::Head: part = 1; break;
        default: part = 0; break;
        }
    }

    void CopyAnimation(const char* name)
    {
        animation = new char[strlen(name) + 1];
        strcpy(animation, name);
    }
};

#endif
