#include "engine/system/sysinput.h"
#include "engine/system/_wintel/p5bend.h"

unsigned char g_p5Sensitivity[5] = { 5, 5, 5, 5, 5 };
static int g_firstBend = 1;

// VC6 /Yu emits these in reverse order. Windows operands establish the
// positions, while the original declarations and names remain provisional.
static CP5DLL* g_bend;
static unsigned char g_bendAtPress[5];
static int g_bendIndex;
bool g_p5Bent[5];
static int g_previousBend[5];
int g_p5FingerChange[5];

void __fastcall P5InitBend(CP5DLL* glove, int index)
{
    g_bend = glove;
    g_bendIndex = index;
}

void __fastcall P5SetSensitivity(int finger, unsigned char value)
{
    g_p5Sensitivity[finger] = value;
}

void __fastcall P5UpdateBend()
{
    // The Windows bend code reads the first device regardless of g_bendIndex.
    if (!g_bend)
        return;
    if (g_firstBend == 1)
    {
        for (int i = 0; i < 5; ++i)
            g_previousBend[i] = g_bend->m_data->bend[i];
        g_firstBend = 0;
        return;
    }
    for (int i = 0; i < 5; ++i)
    {
        int change = g_bend->m_data->bend[i] - g_previousBend[i];
        g_p5FingerChange[i] = 0;
        if (!g_p5Bent[i])
        {
            if (change > g_p5Sensitivity[i])
            {
                g_p5Bent[i] = true;
                g_p5FingerChange[i] = 1;
                g_bendAtPress[i] = g_bend->m_data->bend[i];
            }
        }
        else if (g_bend->m_data->bend[i] < g_bendAtPress[i])
        {
            g_p5Bent[i] = false;
            g_p5FingerChange[i] = -1;
        }
        g_previousBend[i] = g_bend->m_data->bend[i];
    }
}
