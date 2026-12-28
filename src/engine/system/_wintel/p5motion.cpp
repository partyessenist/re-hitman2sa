#include "engine/system/sysinput.h"
#include "engine/system/_wintel/p5motion.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zmath_inline.h"

static int g_maxX = 1024, g_maxY = 768, g_maxZ = 1024;
static int g_firstPosition = 1;
static int g_firstOrientation = 1;

// VC6 /Yu emits the uninitialized storage in reverse declaration order.
// These declarations follow the observed offsets in the Windows image.
static bool g_rotating;
static float g_previous[3];
static int g_axis[3];
static int g_minZ, g_minY, g_minX;
float g_p5Direction[3];
float g_p5RotationDirection[3];
float g_p5Delta[3];
int g_p5Position[3];

static CP5DLL* g_motion;
static float g_startRX;
float g_p5PitchRel;
float g_p5PitchAbs;
static float g_z[15], g_rz[15], g_y[15], g_x[15], g_rx[15], g_ry[15];
static float g_startRY;
static int g_motionIndex;
float g_p5RollRel;
static float g_avgRY, g_avgRZ, g_avgZ;
float g_p5RollAbs;
static float g_avgX, g_avgY, g_startRZ;
float g_p5YawAbs;
float g_p5YawRel;
static float g_avgRX;

void __fastcall P5InitMotion(CP5DLL* glove, int index)
{
    g_motion = glove;
    g_motionIndex = index;
}

void __fastcall P5SetBounds(int minX, int maxX, int minY, int maxY, int minZ, int maxZ)
{
    g_minX = minX;
    g_maxX = maxX;
    g_minY = minY;
    g_maxY = maxY;
    g_minZ = minZ;
    g_maxZ = maxZ;
}

void __fastcall P5SetAxis(int x, int y, int z)
{
    g_axis[0] = x;
    g_axis[1] = y;
    g_axis[2] = z;
}

// Shift forward one float at a time because the two ranges overlap.
static inline void ShiftSamples(float* first)
{
    for (int n = 14; n; --n, ++first)
        first[0] = first[1];
}

static inline float SampleCount(float current, float previous)
{
    float count = float_floor(0.075f * (fast_fabs(current - previous) * 0.5f) + 1.0f);
    if (count > 14.0f)
        count = 14.0f;
    return count;
}

void __fastcall P5FilterPosition()
{
    if (!g_motion)
        return;
    if (g_firstPosition == 1)
    {
        for (int i = 0; i < 15; ++i)
        {
            g_x[i] = g_motion->m_data[g_motionIndex].position[0];
            g_y[i] = g_motion->m_data[g_motionIndex].position[1];
            g_z[i] = g_motion->m_data[g_motionIndex].position[2];
        }
        g_firstPosition = 0;
    }
    else
    {
        float x = SampleCount(g_motion->m_data[g_motionIndex].position[0], g_x[14]);
        float y = SampleCount(g_motion->m_data[g_motionIndex].position[1], g_y[14]);
        float z = SampleCount(g_motion->m_data[g_motionIndex].position[2], g_z[14]);
        for (int i = 0; i < (int)x; ++i)
        {
            ShiftSamples(g_x);
            g_x[14] = g_motion->m_data[g_motionIndex].position[0];
        }
        for (i = 0; i < (int)y; ++i)
        {
            ShiftSamples(g_y);
            g_y[14] = g_motion->m_data[g_motionIndex].position[1];
        }
        for (i = 0; i < (int)z; ++i)
        {
            ShiftSamples(g_z);
            g_z[14] = g_motion->m_data[g_motionIndex].position[2];
        }
    }
    g_avgX = 0.0f;
    g_avgY = 0.0f;
    g_avgZ = 0.0f;
    for (int i = 0; i < 15; ++i)
    {
        g_avgX += g_x[i] * 0.5f;
        g_avgY += g_y[i] * 0.5f;
        g_avgZ += g_z[i] * 0.5f;
    }
    g_avgX /= 15.0f;
    g_avgY /= 15.0f;
    g_avgZ /= 15.0f;
}

void __fastcall P5FilterOrientation()
{
    if (!g_motion)
        return;
    if (g_firstOrientation == 1)
    {
        for (int i = 0; i < 15; ++i)
        {
            g_rx[i] = g_motion->m_data[g_motionIndex].orientation[0];
            g_ry[i] = g_motion->m_data[g_motionIndex].orientation[1];
            g_rz[i] = g_motion->m_data[g_motionIndex].orientation[2];
        }
        g_firstOrientation = 0;
    }
    else
    {
        ShiftSamples(g_rz);
        ShiftSamples(g_ry);
        ShiftSamples(g_rx);
        g_rx[14] = g_motion->m_data[g_motionIndex].orientation[0];
        g_ry[14] = g_motion->m_data[g_motionIndex].orientation[1];
        g_rz[14] = g_motion->m_data[g_motionIndex].orientation[2];
    }
    g_avgRX = 0.0f;
    g_avgRY = 0.0f;
    g_avgRZ = 0.0f;
    for (int i = 0; i < 15; ++i)
    {
        g_avgRX += g_rx[i];
        g_avgRY += g_ry[i];
        g_avgRZ += g_rz[i];
    }
    g_avgRX /= 15.0f;
    g_avgRY /= 15.0f;
    g_avgRZ /= 15.0f;
}

static inline void RotateAxis(float current, float minimum, float maximum, float& direction, float& angle)
{
    if (current > maximum)
    {
        direction = 1.0f;
        angle += 1.0f;
    }
    else if (current < minimum)
    {
        direction = -1.0f;
        angle -= 1.0f;
    }
    if (angle > 180.0f)
        angle = -180.0f;
    else if (angle < -180.0f)
        angle = 180.0f;
}

static inline void ScaleMotion(float& delta)
{
    if (fast_fabs(delta) > 3.0f)
        delta *= 4.0f;
    else
        delta *= 2.0f;
}

static inline float AccelerateMotion(float delta)
{
    return delta * (1.2403f + 0.0042f * (delta * delta));
}

void __fastcall P5UpdateMotion()
{
    P5FilterPosition();
    g_p5Delta[0] = (g_previous[0] - g_avgX) * g_axis[0];
    g_p5Delta[1] = (g_previous[1] - g_avgY) * g_axis[1];
    g_p5Delta[2] = (g_previous[2] - g_avgZ) * g_axis[2];
    if (g_p5Delta[0] > 1.0f && g_p5Delta[0] != 0.0f)
        g_p5Direction[0] = 1.0f;
    else if (g_p5Delta[0] < -1.0f && g_p5Delta[0] < 0.0f)
        g_p5Direction[0] = -1.0f;
    else
        g_p5Direction[0] = 0.0f;
    if (g_p5Delta[1] > 1.0f && g_p5Delta[1] != 0.0f)
        g_p5Direction[1] = 1.0f;
    else if (g_p5Delta[1] < -1.0f && g_p5Delta[1] < 0.0f)
        g_p5Direction[1] = -1.0f;
    else
        g_p5Direction[1] = 0.0f;
    if (g_p5Delta[2] > 1.0f && g_p5Delta[2] != 0.0f)
        g_p5Direction[2] = 1.0f;
    else if (g_p5Delta[2] < -1.0f && g_p5Delta[2] != 0.0f)
        g_p5Direction[2] = -1.0f;
    else
        g_p5Direction[2] = 0.0f;
    g_p5Delta[0] = AccelerateMotion(g_p5Delta[0]);
    g_p5Delta[1] = AccelerateMotion(g_p5Delta[1]);
    g_p5Delta[2] = AccelerateMotion(g_p5Delta[2]);
    ScaleMotion(g_p5Delta[0]);
    ScaleMotion(g_p5Delta[1]);
    ScaleMotion(g_p5Delta[2]);
    g_p5Position[0] += (int)g_p5Delta[0];
    g_p5Position[1] += (int)g_p5Delta[1];
    g_p5Position[2] += (int)g_p5Delta[2];
    if (g_p5Position[0] > g_maxX)
        g_p5Position[0] = g_maxX;
    else if (g_p5Position[0] < g_minX)
        g_p5Position[0] = g_minX;
    if (g_p5Position[1] > g_maxY)
        g_p5Position[1] = g_maxY;
    else if (g_p5Position[1] < g_minY)
        g_p5Position[1] = g_minY;
    if (g_p5Position[2] > g_maxZ)
        g_p5Position[2] = g_maxZ;
    else if (g_p5Position[2] < g_minZ)
        g_p5Position[2] = g_minZ;
    g_previous[0] = g_avgX;
    g_previous[1] = g_avgY;
    g_previous[2] = g_avgZ;

    P5FilterOrientation();
    if (g_motion->m_data->bend[0] > 20 && g_motion->m_data->bend[2] > 20 &&
        g_motion->m_data->bend[3] > 20 && g_motion->m_data->bend[4] > 20)
    {
        if (!g_rotating)
        {
            g_rotating = true;
            g_p5RotationDirection[0] = 0.0f;
            g_p5RotationDirection[1] = 0.0f;
            g_p5RotationDirection[2] = 0.0f;
            g_startRX = g_avgRX;
            g_startRY = g_avgRY;
            g_startRZ = g_avgRZ;
        }
    }
    else
    {
        g_rotating = false;
        g_p5RotationDirection[0] = 0.0f;
        g_p5RotationDirection[1] = 0.0f;
        g_p5RotationDirection[2] = 0.0f;
    }

    if (g_rotating == true)
    {
        float maxRZ = g_startRZ + 30.0f;
        g_p5YawAbs = g_avgRX;
        g_p5PitchAbs = g_avgRY;
        g_p5RollAbs = g_avgRZ;
        RotateAxis(g_avgRZ, g_startRZ - 30.0f, maxRZ, g_p5RotationDirection[2], g_p5RollRel);
        RotateAxis(g_avgRX, g_startRX - 25.0f, g_startRX + 25.0f, g_p5RotationDirection[0], g_p5YawRel);
        RotateAxis(g_avgRY, g_startRY - 25.0f, g_startRY + 25.0f, g_p5RotationDirection[1], g_p5PitchRel);
    }
}

#define REH2_FLOAT_FLOOR
#include "engine/zstdlib/zmath_rounding.h"
