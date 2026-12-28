#ifndef REH2_ZBONECONTROL_H
#define REH2_ZBONECONTROL_H

// The script BoneId list and BoneIdConversion agree on the IDs
// used by the skeleton and ragdoll code. SLUS also names this
// class. The C++ constant spellings and enum form are provisional.
class BoneId
{
public:
    enum
    {
        NONE = 0, GROUND, PELVIS,
        LEFT_THIGH, LEFT_CALF, LEFT_FOOT, LEFT_TOE,
        RIGHT_THIGH, RIGHT_CALF, RIGHT_FOOT, RIGHT_TOE,
        SPINE, SPINE_1, SPINE_2,
        LEFT_CLAVICLE, LEFT_UPPER_ARM, LEFT_FOREARM, LEFT_HAND,
        RIGHT_CLAVICLE, RIGHT_UPPER_ARM, RIGHT_FOREARM, RIGHT_HAND,
        NECK, HEAD, TAIL_1, TAIL_2, TAIL_3, PONYTAIL,
        RIGHT_FINGER_0, RIGHT_FINGER_0_1, RIGHT_FINGER_0_2,
        RIGHT_FINGER_1, RIGHT_FINGER_1_1, RIGHT_FINGER_1_2,
        RIGHT_FINGER_2, RIGHT_FINGER_2_1, RIGHT_FINGER_2_2,
        RIGHT_FINGER_3, RIGHT_FINGER_3_1, RIGHT_FINGER_3_2,
        RIGHT_FINGER_4, RIGHT_FINGER_4_1, RIGHT_FINGER_4_2,
        LEFT_FINGER_0, LEFT_FINGER_0_1, LEFT_FINGER_0_2,
        LEFT_FINGER_1, LEFT_FINGER_1_1, LEFT_FINGER_1_2,
        LEFT_FINGER_2, LEFT_FINGER_2_1, LEFT_FINGER_2_2,
        LEFT_FINGER_3, LEFT_FINGER_3_1, LEFT_FINGER_3_2,
        LEFT_FINGER_4, LEFT_FINGER_4_1, LEFT_FINGER_4_2,
        JAW, RIGHT_LOWER_LIP, LOWER_LIP, LEFT_LOWER_LIP,
        // The script calls these two mouth corners. BoneIdConversion uses EDGE.
        RIGHT_MOUTH_EDGE, LEFT_MOUTH_EDGE, UPPER_LIP,
        RIGHT_EYEBROW, RIGHT_EYELID, RIGHT_EYE, FOREHEAD,
        LEFT_EYE, LEFT_EYELID, LEFT_EYEBROW,
        RIGHT_CHEEK, LEFT_CHEEK, BIP01
    };
};

// Inferred groups from BoneBodyPartConversion. Several bone IDs
// map to each value stored in SBoneDefinition::BodyPart.
namespace BodyPart
{
    enum
    {
        Unassigned = 0, Torso, Head, Face,
        LeftHand, LeftArm, LeftLeg,
        RightHand, RightArm, RightLeg
    };
}

class ZBoneControl
{
public:
    const char* GetNameFromId(unsigned char lId);
    unsigned char GetIdFromName(const char* pBoneName);
    unsigned char GetIdFromOldName(const char* pBoneName);
    unsigned char GetBodyPartFromId(unsigned char lId);
};

#endif
