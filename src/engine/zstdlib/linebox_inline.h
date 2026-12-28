#ifndef REH2_LINEBOX_INLINE_H
#define REH2_LINEBOX_INLINE_H

static inline void TreeEnterAxis(float& t, float halfDim, float center, float pos, float vec)
{
    if (vec != 0.0f)
    {
        if (vec < 0.0f)
            t = (center + halfDim - pos) / vec;
        else
            t = (center - halfDim - pos) / vec;
    }
}

static inline void TreeExitAxis(float& t, float halfDim, float center, float pos, float vec)
{
    if (vec != 0.0f)
    {
        if (vec > 0.0f)
            t = (center + halfDim - pos) / vec;
        else
            t = (center - halfDim - pos) / vec;
    }
}

#endif
