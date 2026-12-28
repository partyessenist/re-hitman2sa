#include "uvproject.h"
#include "zmath_inline.h"
#include <math.h>

void ZUVProject::CalcST(const float* p0, const float* p1, const float* p2,
    const float* n, const float* t)
{
    int x, y;
    if (fabs(n[0]) > fabs(n[1]))
    {
        if (fabs(n[0]) > fabs(n[2]))
        {
            x = 1;
            y = 2;
        }
        else
        {
            x = 0;
            y = 1;
        }
    }
    else if (fabs(n[1]) > fabs(n[2]))
    {
        x = 0;
        y = 2;
    }
    else
    {
        x = 0;
        y = 1;
    }

    m_Div = 1.0f / (p0[x] * (p1[y] - p2[y]) + p1[x] * (p2[y] - p0[y]) + p2[x] * (p0[y] - p1[y]));
    m_Sa = p2[y] - p0[y];
    m_Sb = p0[x] - p2[x];
    m_Sc = p0[y] * p2[x] - p2[y] * p0[x];
    m_Ta = p0[y] - p1[y];
    m_Tb = p1[x] - p0[x];
    m_Tc = p1[y] * p0[x] - p0[y] * p1[x];
    m_STX = x;
    m_STY = y;
    m_Texv0[0] = t[2];
    m_Texv0[1] = t[3];
    m_TexvS[0] = t[0] - t[2];
    m_TexvS[1] = t[1] - t[3];
    m_TexvT[0] = t[4] - t[2];
    m_TexvT[1] = t[5] - t[3];
}

void ZUVProject::CalcUV(float* tx, const float* p) const
{
    float s = (m_Sa * p[m_STX] + m_Sb * p[m_STY] + m_Sc) * m_Div;
    float t = (m_Ta * p[m_STX] + m_Tb * p[m_STY] + m_Tc) * m_Div;
    tx[0] = m_Texv0[0] + s * m_TexvS[0] + t * m_TexvT[0];
    tx[1] = m_Texv0[1] + s * m_TexvS[1] + t * m_TexvT[1];
}

#define REH2_UVPROJECT_INVERSE
#include "matrix_inverse.inl"
#undef REH2_UVPROJECT_INVERSE

inline void ZUVProject::CalcST2(const float* p0, const float* p1, const float* p2,
    const float* n, const float* t)
{
    M33 m, inv;
    vsub(m, p1, p0);
    vsub(m + 3, p2, p0);
    vcross(m + 6, m + 3, m);
    // The original assumes a nondegenerate basis and ignores the result.
    Invert3x3System(inv, m);
    vset(m_invS, inv[0], inv[3], inv[6]);
    vset(m_invT, inv[1], inv[4], inv[7]);
    vcpy(m_p0, p0);
    m_v[0] = t[0];
    m_v[1] = t[1];
    m_v[2] = t[2] - t[0];
    m_v[3] = t[3] - t[1];
    m_v[4] = t[4] - t[0];
    m_v[5] = t[5] - t[1];
}

inline void ZUVProject::CalcUV2(float* tx, const float* p) const
{
    V3 p_local;
    vsub(p_local, p, m_p0);
    float s = vdot(m_invS, p_local);
    float t = vdot(m_invT, p_local);
    tx[0] = m_v[0] + s * m_v[2] + t * m_v[4];
    tx[1] = m_v[1] + s * m_v[3] + t * m_v[5];
}

// SLUS zero word. Its Windows presence, type and position are inferred.
int Link_UVProject = 0;
