#ifndef RENDER_D3D_SUBMISSION_LIGHTS_H
#define RENDER_D3D_SUBMISSION_LIGHTS_H

struct SPrimLight;
class ZBaseGeom;

struct ZRenderD3DSubmissionLights
{
    enum { MaxRecords = 8, EnvironmentSlot = 3, SlotCount = EnvironmentSlot + 1,
        ConstantCount = 2 * SlotCount + 1 };

    struct Slot
    {
        float direction[4];
        float color[4];
    };

    // Cut sequences use primitive and geometry pointers. Otherwise the fourth
    // slot holds the environment direction and front color.
    union
    {
        struct
        {
            unsigned int count;
            unsigned char unknown04[0x20];
            SPrimLight* records[MaxRecords];
            ZBaseGeom* nodes[MaxRecords];
        };
        struct
        {
            Slot slots[SlotCount];
            float back[4];
        };
    };
};

// Provisional Windows structure used by UpdateLight to process up to eight lights.
struct ZRenderD3DObjectLight
{
    enum { MaxLights = 8 };

    unsigned int type;
    unsigned int control;
    float position[3];
    float matrix[9];
    float color[3];
    float difference[3];
    float nearRange, nearSquared, farRange, farSquared, inverseRange;
    float outerCos, innerCos, outerAngle, inverseCosRange;
    float scaleX, scaleY, limit, inverseLimit;
};

#endif
