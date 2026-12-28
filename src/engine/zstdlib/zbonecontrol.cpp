#include "zbonecontrol.h"
#include <string.h>

#pragma pack(push, 1)
struct SBodyPartConversion
{
    unsigned char lBoneId;
    unsigned char lBodyPart;
};

struct SBoneNameConversion
{
    unsigned char lBoneId;
    char* pBoneName;
};
#pragma pack(pop)

SBodyPartConversion BoneBodyPartConversion[] =
{
    {BoneId::PELVIS, BodyPart::Torso},
    {BoneId::SPINE, BodyPart::Torso},
    {BoneId::LEFT_THIGH, BodyPart::LeftLeg},
    {BoneId::LEFT_CALF, BodyPart::LeftLeg},
    {BoneId::LEFT_FOOT, BodyPart::LeftLeg},
    {BoneId::LEFT_TOE, BodyPart::LeftLeg},
    {BoneId::RIGHT_THIGH, BodyPart::RightLeg},
    {BoneId::RIGHT_CALF, BodyPart::RightLeg},
    {BoneId::RIGHT_FOOT, BodyPart::RightLeg},
    {BoneId::RIGHT_TOE, BodyPart::RightLeg},
    {BoneId::SPINE_1, BodyPart::Torso},
    {BoneId::SPINE_2, BodyPart::Torso},
    {BoneId::TAIL_1, BodyPart::Torso},
    {BoneId::TAIL_2, BodyPart::Torso},
    {BoneId::TAIL_3, BodyPart::Torso},
    {BoneId::NECK, BodyPart::Head},
    {BoneId::HEAD, BodyPart::Head},
    {BoneId::LEFT_CLAVICLE, BodyPart::LeftArm},
    {BoneId::LEFT_UPPER_ARM, BodyPart::LeftArm},
    {BoneId::LEFT_FOREARM, BodyPart::LeftArm},
    {BoneId::LEFT_HAND, BodyPart::LeftHand},
    {BoneId::LEFT_FINGER_0, BodyPart::LeftHand},
    {BoneId::LEFT_FINGER_0_1, BodyPart::LeftHand},
    {BoneId::LEFT_FINGER_0_2, BodyPart::LeftHand},
    {BoneId::LEFT_FINGER_1, BodyPart::LeftHand},
    {BoneId::LEFT_FINGER_1_1, BodyPart::LeftHand},
    {BoneId::LEFT_FINGER_1_2, BodyPart::LeftHand},
    {BoneId::LEFT_FINGER_2, BodyPart::LeftHand},
    {BoneId::LEFT_FINGER_2_1, BodyPart::LeftHand},
    {BoneId::LEFT_FINGER_2_2, BodyPart::LeftHand},
    {BoneId::LEFT_FINGER_3, BodyPart::LeftHand},
    {BoneId::LEFT_FINGER_3_1, BodyPart::LeftHand},
    {BoneId::LEFT_FINGER_3_2, BodyPart::LeftHand},
    {BoneId::LEFT_FINGER_4, BodyPart::LeftHand},
    {BoneId::LEFT_FINGER_4_1, BodyPart::LeftHand},
    {BoneId::LEFT_FINGER_4_2, BodyPart::LeftHand},
    {BoneId::RIGHT_CLAVICLE, BodyPart::RightArm},
    {BoneId::RIGHT_UPPER_ARM, BodyPart::RightArm},
    {BoneId::RIGHT_FOREARM, BodyPart::RightArm},
    {BoneId::RIGHT_HAND, BodyPart::RightHand},
    {BoneId::RIGHT_FINGER_0, BodyPart::RightHand},
    {BoneId::RIGHT_FINGER_0_1, BodyPart::RightHand},
    {BoneId::RIGHT_FINGER_0_2, BodyPart::RightHand},
    {BoneId::RIGHT_FINGER_1, BodyPart::RightHand},
    {BoneId::RIGHT_FINGER_1_1, BodyPart::RightHand},
    {BoneId::RIGHT_FINGER_1_2, BodyPart::RightHand},
    {BoneId::RIGHT_FINGER_2, BodyPart::RightHand},
    {BoneId::RIGHT_FINGER_2_1, BodyPart::RightHand},
    {BoneId::RIGHT_FINGER_2_2, BodyPart::RightHand},
    {BoneId::RIGHT_FINGER_3, BodyPart::RightHand},
    {BoneId::RIGHT_FINGER_3_1, BodyPart::RightHand},
    {BoneId::RIGHT_FINGER_3_2, BodyPart::RightHand},
    {BoneId::RIGHT_FINGER_4, BodyPart::RightHand},
    {BoneId::RIGHT_FINGER_4_1, BodyPart::RightHand},
    {BoneId::RIGHT_FINGER_4_2, BodyPart::RightHand},
    {BoneId::PONYTAIL, BodyPart::Unassigned},
    {BoneId::GROUND, BodyPart::Unassigned},
    {BoneId::JAW, BodyPart::Face},
    {BoneId::RIGHT_LOWER_LIP, BodyPart::Face},
    {BoneId::LOWER_LIP, BodyPart::Face},
    {BoneId::LEFT_LOWER_LIP, BodyPart::Face},
    {BoneId::RIGHT_MOUTH_EDGE, BodyPart::Face},
    {BoneId::LEFT_MOUTH_EDGE, BodyPart::Face},
    {BoneId::UPPER_LIP, BodyPart::Face},
    {BoneId::RIGHT_EYEBROW, BodyPart::Face},
    {BoneId::RIGHT_EYELID, BodyPart::Face},
    {BoneId::RIGHT_EYE, BodyPart::Face},
    {BoneId::FOREHEAD, BodyPart::Face},
    {BoneId::LEFT_EYE, BodyPart::Face},
    {BoneId::LEFT_EYELID, BodyPart::Face},
    {BoneId::LEFT_EYEBROW, BodyPart::Face},
    {BoneId::RIGHT_CHEEK, BodyPart::Face},
    {BoneId::LEFT_CHEEK, BodyPart::Face},
    {BoneId::BIP01, BodyPart::Unassigned},
    {BoneId::NONE, BodyPart::Unassigned},
};

SBoneNameConversion BoneIdConversion[] =
{
    {BoneId::PELVIS, "PELVIS"},
    {BoneId::SPINE, "SPINE"},
    {BoneId::LEFT_THIGH, "LEFT_THIGH"},
    {BoneId::LEFT_CALF, "LEFT_CALF"},
    {BoneId::LEFT_FOOT, "LEFT_FOOT"},
    {BoneId::LEFT_TOE, "LEFT_TOE"},
    {BoneId::RIGHT_THIGH, "RIGHT_THIGH"},
    {BoneId::RIGHT_CALF, "RIGHT_CALF"},
    {BoneId::RIGHT_FOOT, "RIGHT_FOOT"},
    {BoneId::RIGHT_TOE, "RIGHT_TOE"},
    {BoneId::SPINE_1, "SPINE_1"},
    {BoneId::SPINE_2, "SPINE_2"},
    {BoneId::NECK, "NECK"},
    {BoneId::HEAD, "HEAD"},
    {BoneId::LEFT_CLAVICLE, "LEFT_CLAVICLE"},
    {BoneId::LEFT_UPPER_ARM, "LEFT_UPPER_ARM"},
    {BoneId::LEFT_FOREARM, "LEFT_FOREARM"},
    {BoneId::LEFT_HAND, "LEFT_HAND"},
    {BoneId::LEFT_FINGER_0, "LEFT_FINGER_0"},
    {BoneId::LEFT_FINGER_0_1, "LEFT_FINGER_0_1"},
    {BoneId::LEFT_FINGER_0_2, "LEFT_FINGER_0_2"},
    {BoneId::LEFT_FINGER_1, "LEFT_FINGER_1"},
    {BoneId::LEFT_FINGER_1_1, "LEFT_FINGER_1_1"},
    {BoneId::LEFT_FINGER_1_2, "LEFT_FINGER_1_2"},
    {BoneId::LEFT_FINGER_2, "LEFT_FINGER_2"},
    {BoneId::LEFT_FINGER_2_1, "LEFT_FINGER_2_1"},
    {BoneId::LEFT_FINGER_2_2, "LEFT_FINGER_2_2"},
    {BoneId::LEFT_FINGER_3, "LEFT_FINGER_3"},
    {BoneId::LEFT_FINGER_3_1, "LEFT_FINGER_3_1"},
    {BoneId::LEFT_FINGER_3_2, "LEFT_FINGER_3_2"},
    {BoneId::LEFT_FINGER_4, "LEFT_FINGER_4"},
    {BoneId::LEFT_FINGER_4_1, "LEFT_FINGER_4_1"},
    {BoneId::LEFT_FINGER_4_2, "LEFT_FINGER_4_2"},
    {BoneId::RIGHT_CLAVICLE, "RIGHT_CLAVICLE"},
    {BoneId::RIGHT_UPPER_ARM, "RIGHT_UPPER_ARM"},
    {BoneId::RIGHT_FOREARM, "RIGHT_FOREARM"},
    {BoneId::RIGHT_HAND, "RIGHT_HAND"},
    {BoneId::RIGHT_FINGER_0, "RIGHT_FINGER_0"},
    {BoneId::RIGHT_FINGER_0_1, "RIGHT_FINGER_0_1"},
    {BoneId::RIGHT_FINGER_0_2, "RIGHT_FINGER_0_2"},
    {BoneId::RIGHT_FINGER_1, "RIGHT_FINGER_1"},
    {BoneId::RIGHT_FINGER_1_1, "RIGHT_FINGER_1_1"},
    {BoneId::RIGHT_FINGER_1_2, "RIGHT_FINGER_1_2"},
    {BoneId::RIGHT_FINGER_2, "RIGHT_FINGER_2"},
    {BoneId::RIGHT_FINGER_2_1, "RIGHT_FINGER_2_1"},
    {BoneId::RIGHT_FINGER_2_2, "RIGHT_FINGER_2_2"},
    {BoneId::RIGHT_FINGER_3, "RIGHT_FINGER_3"},
    {BoneId::RIGHT_FINGER_3_1, "RIGHT_FINGER_3_1"},
    {BoneId::RIGHT_FINGER_3_2, "RIGHT_FINGER_3_2"},
    {BoneId::RIGHT_FINGER_4, "RIGHT_FINGER_4"},
    {BoneId::RIGHT_FINGER_4_1, "RIGHT_FINGER_4_1"},
    {BoneId::RIGHT_FINGER_4_2, "RIGHT_FINGER_4_2"},
    {BoneId::PONYTAIL, "PONYTAIL"},
    {BoneId::GROUND, "GROUND"},
    {BoneId::TAIL_1, "TAIL_1"},
    {BoneId::TAIL_2, "TAIL_2"},
    {BoneId::TAIL_3, "TAIL_3"},
    {BoneId::JAW, "JAW"},
    {BoneId::RIGHT_LOWER_LIP, "RIGHT_LOWER_LIP"},
    {BoneId::LOWER_LIP, "LOWER_LIP"},
    {BoneId::LEFT_LOWER_LIP, "LEFT_LOWER_LIP"},
    {BoneId::RIGHT_MOUTH_EDGE, "RIGHT_MOUTH_EDGE"},
    {BoneId::LEFT_MOUTH_EDGE, "LEFT_MOUTH_EDGE"},
    {BoneId::UPPER_LIP, "UPPER_LIP"},
    {BoneId::RIGHT_EYEBROW, "RIGHT_EYEBROW"},
    {BoneId::RIGHT_EYELID, "RIGHT_EYELID"},
    {BoneId::RIGHT_EYE, "RIGHT_EYE"},
    {BoneId::FOREHEAD, "FOREHEAD"},
    {BoneId::LEFT_EYE, "LEFT_EYE"},
    {BoneId::LEFT_EYELID, "LEFT_EYELID"},
    {BoneId::LEFT_EYEBROW, "LEFT_EYEBROW"},
    {BoneId::RIGHT_CHEEK, "RIGHT_CHEEK"},
    {BoneId::LEFT_CHEEK, "LEFT_CHEEK"},
    {BoneId::BIP01, "BIP01"},
    {BoneId::NONE, "NONE"},
};

SBoneNameConversion BoneNameConversion[] =
{
    {BoneId::PELVIS, "Pelvis"},
    {BoneId::TAIL_1, "Pelvis_1"},
    {BoneId::TAIL_2, "Pelvis_1_1"},
    {BoneId::TAIL_3, "Pelvis_1_1_1"},
    {BoneId::SPINE, "Spine"},
    {BoneId::SPINE_1, "Spine_1"},
    {BoneId::SPINE_2, "Spine_1_1"},
    {BoneId::LEFT_THIGH, "LThigh"},
    {BoneId::LEFT_CALF, "LCalf"},
    {BoneId::LEFT_FOOT, "LFoot"},
    {BoneId::LEFT_TOE, "LToe"},
    {BoneId::RIGHT_THIGH, "RThigh"},
    {BoneId::RIGHT_CALF, "RCalf"},
    {BoneId::RIGHT_FOOT, "RFoot"},
    {BoneId::RIGHT_TOE, "RToe"},
    {BoneId::SPINE_1, "Spine1"},
    {BoneId::NECK, "Neck"},
    {BoneId::HEAD, "Head"},
    {BoneId::LEFT_CLAVICLE, "LClavicle"},
    {BoneId::LEFT_UPPER_ARM, "LUpperArm"},
    {BoneId::LEFT_FOREARM, "LLowerArm"},
    {BoneId::LEFT_HAND, "LHand"},
    {BoneId::RIGHT_HAND, "RHand_1"},
    {BoneId::LEFT_FINGER_0, "LFinger0"},
    {BoneId::LEFT_FINGER_0_1, "LFinger01"},
    {BoneId::LEFT_FINGER_0_2, "LFinger02"},
    {BoneId::LEFT_FINGER_1, "LFinger1"},
    {BoneId::LEFT_FINGER_1_1, "LFinger11"},
    {BoneId::LEFT_FINGER_1_2, "LFinger12"},
    {BoneId::LEFT_FINGER_2, "LFinger2"},
    {BoneId::LEFT_FINGER_2_1, "LFinger21"},
    {BoneId::LEFT_FINGER_2_2, "LFinger22"},
    {BoneId::LEFT_FINGER_3, "LFinger3"},
    {BoneId::LEFT_FINGER_3_1, "LFinger31"},
    {BoneId::LEFT_FINGER_3_2, "LFinger32"},
    {BoneId::LEFT_FINGER_4, "LFinger4"},
    {BoneId::LEFT_FINGER_4_1, "LFinger41"},
    {BoneId::LEFT_FINGER_4_2, "LFinger42"},
    {BoneId::RIGHT_CLAVICLE, "RClavicle"},
    {BoneId::RIGHT_UPPER_ARM, "RUpperArm"},
    {BoneId::RIGHT_FOREARM, "RLowerArm"},
    {BoneId::RIGHT_HAND, "RHand"},
    {BoneId::RIGHT_FINGER_0, "RFinger0"},
    {BoneId::RIGHT_FINGER_0_1, "RFinger01"},
    {BoneId::RIGHT_FINGER_0_2, "RFinger02"},
    {BoneId::RIGHT_FINGER_1, "RFinger1"},
    {BoneId::RIGHT_FINGER_1_1, "RFinger11"},
    {BoneId::RIGHT_FINGER_1_2, "RFinger12"},
    {BoneId::RIGHT_FINGER_2, "RFinger2"},
    {BoneId::RIGHT_FINGER_2_1, "RFinger21"},
    {BoneId::RIGHT_FINGER_2_2, "RFinger22"},
    {BoneId::RIGHT_FINGER_3, "RFinger3"},
    {BoneId::RIGHT_FINGER_3_1, "RFinger31"},
    {BoneId::RIGHT_FINGER_3_2, "RFinger32"},
    {BoneId::RIGHT_FINGER_4, "RFinger4"},
    {BoneId::RIGHT_FINGER_4_1, "RFinger41"},
    {BoneId::RIGHT_FINGER_4_2, "RFinger42"},
    {BoneId::PONYTAIL, "PONYTAIL"},
    {BoneId::PONYTAIL, "head_1"},
    {BoneId::GROUND, "Ground"},
    {BoneId::JAW, "Jaw"},
    {BoneId::RIGHT_LOWER_LIP, "Right_Lower_Lip"},
    {BoneId::LOWER_LIP, "Lower_Lip"},
    {BoneId::LEFT_LOWER_LIP, "Left_Lower_Lip"},
    {BoneId::RIGHT_MOUTH_EDGE, "Right_Mouth_Edge"},
    {BoneId::LEFT_MOUTH_EDGE, "Left_Mouth_Edge"},
    {BoneId::UPPER_LIP, "Upper_Lip"},
    {BoneId::RIGHT_EYEBROW, "Right_Eyebrow"},
    {BoneId::RIGHT_EYELID, "Right_Eyelid"},
    {BoneId::RIGHT_EYE, "Right_Eye"},
    {BoneId::FOREHEAD, "Forehead"},
    {BoneId::LEFT_EYE, "Left_Eye"},
    {BoneId::LEFT_EYELID, "Left_Eyelid"},
    {BoneId::LEFT_EYEBROW, "Left_Eyebrow"},
    {BoneId::RIGHT_CHEEK, "Right_Cheek"},
    {BoneId::LEFT_CHEEK, "Left_Cheek"},
    {BoneId::BIP01, "Bip01"},
    {BoneId::NONE, "NONE"},
};

inline const char* ZBoneControl::GetNameFromId(unsigned char lId)
{
    for (unsigned int a = 0; a != sizeof(BoneIdConversion) / sizeof(BoneIdConversion[0]); ++a)
    {
        if (BoneIdConversion[a].lBoneId == lId)
            return BoneIdConversion[a].pBoneName;
    }
    return "NONE";
}

unsigned char ZBoneControl::GetIdFromName(const char* pBoneName)
{
    for (unsigned int a = 0; a != sizeof(BoneIdConversion) / sizeof(BoneIdConversion[0]); ++a)
    {
        if (!stricmp(pBoneName, BoneIdConversion[a].pBoneName))
            return BoneIdConversion[a].lBoneId;
    }
    return BoneId::NONE;
}

inline unsigned char ZBoneControl::GetIdFromOldName(const char* pBoneName)
{
    for (unsigned int a = 0; a != sizeof(BoneNameConversion) / sizeof(BoneNameConversion[0]); ++a)
    {
        if (!stricmp(pBoneName, BoneNameConversion[a].pBoneName))
            return BoneNameConversion[a].lBoneId;
    }
    return BoneId::NONE;
}

inline unsigned char ZBoneControl::GetBodyPartFromId(unsigned char lId)
{
    for (unsigned int a = 0; a != sizeof(BoneBodyPartConversion) / sizeof(BoneBodyPartConversion[0]); ++a)
    {
        if (lId == BoneBodyPartConversion[a].lBoneId)
            return BoneBodyPartConversion[a].lBodyPart;
    }
    return BodyPart::Unassigned;
}
