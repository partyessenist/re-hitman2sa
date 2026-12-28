#ifndef REH2_MOVEMODIFY_H
#define REH2_MOVEMODIFY_H

class ZBaseGeom;

// Provisional Windows payload for MoveModify.
#pragma pack(push, 1)
struct SPlayerMoveModify
{
    bool modified;
    ZBaseGeom* geom;
    float amount;
    float size[3];
    float fromMatrix[9], fromPosition[3];
    float toMatrix[9], toPosition[3];
    float result;
};

#pragma pack(pop)

#endif
