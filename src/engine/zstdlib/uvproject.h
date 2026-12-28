#ifndef REH2_UVPROJECT_H
#define REH2_UVPROJECT_H

#include "zmath_types.h"

class ZUVProject
{
public:
    void CalcST(const float* p0, const float* p1, const float* p2,
        const float* n, const float* t);
    void CalcUV(float* tx, const float* p) const;

protected:
    int m_STX, m_STY;
    float m_Sa, m_Sb, m_Sc;
    float m_Ta, m_Tb, m_Tc;
    float m_Div;
    V2 m_Texv0, m_TexvS, m_TexvT;
    // SLUS uses this second block in its private CalcST2 and CalcUV2 methods.
    V3 m_invS, m_invT;
    float m_v[6];
    V3 m_p0;

private:
    bool Invert3x3System(float* inv, const float* m);
    void CalcST2(const float* p0, const float* p1, const float* p2,
        const float* n, const float* t);
    void CalcUV2(float* tx, const float* p) const;
    float CalcDeterminant(const float* v1, const float* v2, const float* v3);
};

#endif
