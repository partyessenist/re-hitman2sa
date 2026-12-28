#define REH2_SOURCE_FILE "Z:\\code\\engine\\zstdlib\\zmath.cpp"
#include "engine/zstdlib/randomvector_inline.h"
#include "zmath.h"
#include "zmath_types.h"
#include "zmath_inline.h"
#include "trigonometry.h"
#include <math.h>
#include <string.h>

void __fastcall vrand(float* v0)
{
    V3 vrnd;
    RandomComponents(vrnd, REH2_SOURCE_FILE, 114);
    if (vnorm(v0, vrnd) < REH2_MATH_EPSILON)
        vset(v0, 1.0f, 0.0f, 0.0f);
}

float __fastcall vangle(const float* v1, const float* v2)
{
    return ACOS(vdot(v1, v2) / (vlen(v1) * vlen(v2)));
}

float __fastcall vdist(const float* p0, const float* p1)
{
    V3 v;
    vsub(v, p0, p1);
    return fast_sqr(vlen2(v));
}

// The executable has the squared distance immediately after vdist at 0x5c1e70.
float __fastcall vdist2(const float* p0, const float* p1)
{
    V3 v;
    vsub(v, p0, p1);
    return vlen2(v);
}

void __fastcall vscalar(float* vres, const float* v0, V1 scalar)
{
    vres[0] = scalar * v0[0];
    vres[1] = scalar * v0[1];
    vres[2] = scalar * v0[2];
}

void __fastcall vscalar(float* v0, V1 scalar)
{
    v0[0] = scalar * v0[0];
    v0[1] = scalar * v0[1];
    v0[2] = scalar * v0[2];
}

void __fastcall vneg(float* v0)
{
    v0[0] = -v0[0];
    v0[1] = -v0[1];
    v0[2] = -v0[2];
}

void __fastcall vneg(float* vres, const float* v0)
{
    vres[0] = -v0[0];
    vres[1] = -v0[1];
    vres[2] = -v0[2];
}

void __fastcall vmul(float* v0, const float* v1)
{
    v0[0] = v0[0] * v1[0];
    v0[1] = v1[1] * v0[1];
    v0[2] = v1[2] * v0[2];
}

// SLUS uses RSQRT.S for both operations. These scalar forms express the
// nonzero case. No Windows definition or calling convention is established.
inline float rsqrt(float fVal, float fOver)
{
    return fOver / sqrt(fVal);
}

inline float rsqrt(float fVal)
{
    return rsqrt(fVal, 1.0f);
}

// Unlike vnorm these have no zero test and do not return the length.
inline void vnorm2(float* vres, const float* v0)
{
    float fRLen = rsqrt(vlen2(v0));
    vscalar(vres, v0, fRLen);
}

inline void vnorm2(float* v0)
{
    float fRLen = rsqrt(vlen2(v0));
    vscalar(v0, fRLen);
}

void __fastcall vsetlen(float* v0, float l)
{
    float fLen = sqrt(vlen2(v0));
    if (fLen != 0.0f)
    {
        float fRLen = l / fLen;
        vscalar(v0, fRLen);
    }
}

static inline void __fastcall quatinterpul(float t, float* quads, float* quadd, float* quatr);

void __fastcall qpul(float* qres, const float* q0, const float* q1, float t)
{
    V1 fDot = vdot(q1, q0) + q1[3] * q0[3];
    if (fDot > 0.9f)
    {
        qres[0] = (q1[0] - q0[0]) * t + q0[0];
        qres[1] = (q1[1] - q0[1]) * t + q0[1];
        qres[2] = (q1[2] - q0[2]) * t + q0[2];
        qres[3] = (q1[3] - q0[3]) * t + q0[3];
    }
    else
    {
        // SLUS gives both interpolation helpers mutable arguments. They
        // read the inputs and apply the sign change to a local copy.
        quatinterpul(t, const_cast<float*>(q0), const_cast<float*>(q1), qres);
    }
}

// SLUS groups these conversions with the single-precision copy. All
// four appear together in the earlier Windows images.
inline void __fastcall mcpy(double* mres, const double* m0)
{
    memcpy(mres, m0, 9 * sizeof(double));
}

inline void __fastcall mcpy(float* mres, const double* m0)
{
    for (int a = 0; a != 9; ++a)
        mres[a] = (float)m0[a];
}

inline void __fastcall mcpy(double* mres, const float* m0)
{
    for (int a = 0; a != 9; ++a)
        mres[a] = m0[a];
}

void __fastcall mcpy(float* mres, const float* m0)
{
    memcpy(mres, m0, 9 * sizeof(float));
}

// The rows correspond to Z, Y, X. Both overloads scale X first.
inline void __fastcall mvmul(float* m0, const float* v0)
{
    vscalar(m0 + 6, v0[0]);
    vscalar(m0 + 3, v0[1]);
    vscalar(m0, v0[2]);
}

inline void __fastcall mvmul(float* m0, const float* m1, const float* s0)
{
    vscalar(m0 + 6, m1 + 6, s0[0]);
    vscalar(m0 + 3, m1 + 3, s0[1]);
    vscalar(m0, m1, s0[2]);
}

void __fastcall mmtmul(float* m0, const float* m1)
{
    vmtmul(m0 + 6, m1);
    vmtmul(m0 + 3, m1);
    vmtmul(m0, m1);
}

void __fastcall mmmul(float* m0, const float* m1)
{
    vmmul(m0 + 6, m1);
    vmmul(m0 + 3, m1);
    vmmul(m0, m1);
}

void __fastcall mmtmul(float* m0, const float* m1, const float* m2)
{
    vmtmul(m0 + 6, m1 + 6, m2);
    vmtmul(m0 + 3, m1 + 3, m2);
    vmtmul(m0, m1, m2);
}

void __fastcall mmmul(float* m0, const float* m1, const float* m2)
{
    vmmul(m0 + 6, m1 + 6, m2);
    vmmul(m0 + 3, m1 + 3, m2);
    vmmul(m0, m1, m2);
}

void __fastcall vmax(float* v0, const float* v1)
{
    if (v0[0] < v1[0]) v0[0] = v1[0];
    if (v0[1] < v1[1]) v0[1] = v1[1];
    if (v0[2] < v1[2]) v0[2] = v1[2];
}

void __fastcall vmin(float* v0, const float* v1)
{
    if (v0[0] > v1[0]) v0[0] = v1[0];
    if (v0[1] > v1[1]) v0[1] = v1[1];
    if (v0[2] > v1[2]) v0[2] = v1[2];
}

void __fastcall mpul(float* mres, const float* m1, const float* m2, V1 t)
{
    const float epsilon = REH2_MATH_EPSILON;
    if (t < epsilon)
    {
        mcpy(mres, m1);
        return;
    }
    if (t > 1.0f - epsilon)
    {
        mcpy(mres, m2);
        return;
    }
    if (m1[2] * m2[2] + (m1[0] * m2[0] + m1[1] * m2[1]) > 0.0f &&
        vdot(m1 + 3, m2 + 3) > 0.0f)
    {
        vpul(mres, m1, m2, t);
        vpul(mres + 3, m1 + 3, m2 + 3, t);
        vcross(mres + 6, mres + 3, mres);
        vnorm(mres + 6);
        vnorm(mres + 3);
        vcross(mres, mres + 6, mres + 3);
        return;
    }
    vangularpul(mres, m1, m2, t, t);
    if (vnorm(mres) < epsilon)
    {
        mcpy(mres, m1);
        return;
    }
    vpul(mres + 3, m1 + 3, m2 + 3, t);
    if (vnorm(mres + 3) < epsilon)
    {
        mcpy(mres, m1);
        return;
    }
    vcross(mres + 6, mres + 3, mres);
    if (vnorm(mres + 6) < epsilon)
    {
        mcpy(mres, m1);
        return;
    }
    vcross(mres + 3, mres, mres + 6);
}

void __fastcall tmat(float* m1, const float* m0)
{
    m1[6] = m0[6];
    m1[3] = m0[7];
    m1[0] = m0[8];
    m1[7] = m0[3];
    m1[4] = m0[4];
    m1[1] = m0[5];
    m1[8] = m0[0];
    m1[5] = m0[1];
    m1[2] = m0[2];
}

#include "trigonometry_atan.inl"

inline void __fastcall vlim(float* v, int axe, float minA, float maxA)
{
    float (__stdcall &arcTan)(float) = RenderAtan;
    float Angle = arcTan(v[axe]);
    if (Angle < minA)
        v[axe] = RenderTan(minA);
    if (Angle > maxA)
        v[axe] = RenderTan(maxA);
}

void __fastcall vmul(float* vres, const float* v0, const float* v1)
{
    vres[0] = v0[0] * v1[0];
    vres[1] = v0[1] * v1[1];
    vres[2] = v0[2] * v1[2];
}

inline void __fastcall vmul(int* vres, const float* v0, const float* v1)
{
    vres[0] = (int)(v0[0] * v1[0]);
    vres[1] = (int)(v0[1] * v1[1]);
    vres[2] = (int)(v0[2] * v1[2]);
}

inline void __fastcall vmul(int* vres, const int* v0, const float* v1)
{
    vres[0] = (int)(v0[0] * v1[0]);
    vres[1] = (int)(v0[1] * v1[1]);
    vres[2] = (int)(v0[2] * v1[2]);
}

void __fastcall mreset(float* m0)
{
    identityMatrix(m0);
}

void __fastcall vpul(float* vres, const float* v0, const float* v1, V1 t)
{
    vres[0] = (v1[0] - v0[0]) * t + v0[0];
    vres[1] = (v1[1] - v0[1]) * t + v0[1];
    vres[2] = (v1[2] - v0[2]) * t + v0[2];
}

float __fastcall GetAngle(float x, float y)
{
    if (x == 0.0f)
        return 0.0f < y ? 1.57079633f : 4.71238898f;
    // The local reference keeps the direct call and both arguments
    // live across it when VC6 inlines GetAngle into vangularpul.
    float (__stdcall &arcTan)(float) = RenderAtan;
    float v = arcTan(y / x);
    if (x < 0.0f)
        return v + 3.14159265f;
    if (y < 0.0f)
        v += 6.28318531f;
    return v;
}

bool __fastcall vangpul(float* vres, const float* vsource, const float* vdest, V1 maxmoveangle)
{
    V3 v0, v1;
    V1 lensource = vnorm(v0, vsource);
    V1 lendest = vnorm(v1, vdest);
    V1 dot = vdot(v0, v1);
    V1 currentangle = ACOS(dot);
    if (currentangle > maxmoveangle)
    {
        V3 vortho;
        vscalar(vortho, v0, dot);
        vsub(vortho, vortho, v1);
        vnorm(vortho);
        vscalar(vortho, -fast_sin(maxmoveangle));
        vscalar(vres, v0, fast_cos(maxmoveangle));
        vadd(vres, vortho);
        V1 t = 0.0f;
        if (currentangle > REH2_MATH_EPSILON)
            t = maxmoveangle / currentangle;
        V1 lencurrent = (lendest - lensource) * t + lensource;
        vscalar(vres, lencurrent);
        return false;
    }
    vcpy(vres, vdest);
    return true;
}

void __fastcall vangularpul(float* vres, const float* inv1, const float* inv2, float pct, float lenpct)
{
    FV3 reminv1;
    vcpy(reminv1, inv1);
    float len1 = vlen(inv1);
    if (len1 < 0.00001f)
    {
        vset(reminv1, 1.0f, 0.0f, 0.0f);
        len1 = 1.0f;
    }
    float z = inv2[2], y = inv2[1], x = inv2[0];
    float len2 = sqrt(x * x + y * y + z * z);
    FM33 fM;
    FV3 fvCur, v1;
    vnorm(fM + 6, inv2);
    vnorm(v1, reminv1);
    vcross(fM + 3, v1, fM + 6);
    if (vlen(fM + 3) < 0.001f)
    {
        FV3 d;
        vset(d, 0.0f, 1.0f, 0.0f);
        if (vdot(fM + 6, d) < 0.1f)
            vset(d, 1.0f, 0.0f, 0.0f);
        vcross(fM + 3, d, fM + 6);
    }
    vcross(fM, fM + 3, fM + 6);
    vnorm(fM + 3);
    vnorm(fM);
    vmtmul(fvCur, v1, fM);
    // The local angle wraps into the signed half-turn before scaling.
    float angle = GetAngle(fvCur[0], fvCur[2]);
    float dv = angle;
    if (dv < 0.0f)
        dv += 6.28318531f;
    if (3.14159265f < dv)
        dv -= 6.28318531f;
    dv *= pct;
    FV3 vRot = {0.0f, dv, 0.0f};
    vrot(fvCur, vRot);
    vmmul(vres, fvCur, fM);
    float newlen = len1 + (len2 - len1) * lenpct;
    vscalar(vres, newlen);
}

// SLUS zmath.cpp and all three earlier Windows images retain these
// vector operations. The inline forms leave the retail links unchanged.
inline void __fastcall v2min(float* vDst, const float* vSrc)
{
    if (vDst[0] > vSrc[0])
        vDst[0] = vSrc[0];
    if (vDst[1] > vSrc[1])
        vDst[1] = vSrc[1];
}

inline void __fastcall v2max(float* vDst, const float* vSrc)
{
    if (vDst[0] < vSrc[0])
        vDst[0] = vSrc[0];
    if (vDst[1] < vSrc[1])
        vDst[1] = vSrc[1];
}

inline void __fastcall v2tvaer(float* vDst, const float* vSrc)
{
    vDst[0] = -vSrc[1];
    vDst[1] = vSrc[0];
}

inline V1 __fastcall v2det(const float* v1, const float* v2)
{
    return v1[0] * v2[1] - v1[1] * v2[0];
}

// Both overloads have their own trigonometric arrays. Using an inline
// wrapper here also expands vrot in mrot and mtrot under VC6 /Ob2.
#define ROTATE_PAIR(v, v1, sinv, cosv, i, j, k) do { \
    v1[i] = (v)[i]; \
    (v)[i] = cosv[k] * (v)[i]; \
    v1[j] = sinv[k] * (v)[j]; \
    (v)[i] -= v1[j]; \
    v1[i] *= sinv[k]; \
    (v)[j] = cosv[k] * (v)[j]; \
    (v)[j] += v1[i]; \
} while (0)

#define ROTATE_VECTOR(v, angles) do { \
    V3 v1, sinv, cosv; \
    sinv[0] = fast_sin((angles)[0]); \
    cosv[0] = fast_cos((angles)[0]); \
    sinv[1] = fast_sin((angles)[1]); \
    cosv[1] = fast_cos((angles)[1]); \
    sinv[2] = fast_sin((angles)[2]); \
    cosv[2] = fast_cos((angles)[2]); \
    ROTATE_PAIR(v, v1, sinv, cosv, 0, 1, 2); \
    ROTATE_PAIR(v, v1, sinv, cosv, 1, 2, 0); \
    ROTATE_PAIR(v, v1, sinv, cosv, 2, 0, 1); \
} while (0)

void __fastcall vrot(float* v0, const float* a0)
{
    ROTATE_VECTOR(v0, a0);
}

void __fastcall vrot(float* vres, const float* v0, const float* a0)
{
    vcpy(vres, v0);
    ROTATE_VECTOR(vres, a0);
}

#undef ROTATE_VECTOR
#undef ROTATE_PAIR

void __fastcall mtrot(float* m0, const float* a0)
{
    M33 m1;
    tmat(m1, m0);
    vrot(m1 + 6, a0);
    vrot(m1 + 3, a0);
    vrot(m1, a0);
    tmat(m0, m1);
}

void __fastcall mrot(float* m0, const float* a0)
{
    vrot(m0 + 6, a0);
    vrot(m0 + 3, a0);
    vrot(m0, a0);
}

// This body uses a frame pointer and reloads the output pointer for each store.
#pragma optimize("", off)
void __fastcall mrotaxis(float angle, float x, float y, float z, float* mat)
{
    float c, s;
    sincos(&s, &c, angle * 0.01745329252f);
    float c1 = 1.0f - c;
    mat[6] = x * x * c1 + c;
    mat[7] = x * y * c1 - z * s;
    mat[8] = x * z * c1 + y * s;
    mat[3] = y * x * c1 + z * s;
    mat[4] = y * y * c1 + c;
    mat[5] = y * z * c1 - x * s;
    mat[0] = z * x * c1 - y * s;
    mat[1] = z * y * c1 + x * s;
    mat[2] = z * z * c1 + c;
}
#pragma optimize("", on)

void __fastcall sincos(float* pSin, float* pCos, float fAngle)
{
#if defined(_MSC_VER) && defined(_M_IX86) && !defined(REH2_VECTOR_SCALAR)
    // __fastcall passes pSin in ECX and pCos in EDX. FSINCOS leaves cosine on top.
    __asm {
        fld fAngle
        fsincos
        fstp dword ptr [edx]
        fstp dword ptr [ecx]
    }
#else
    *pCos = static_cast<float>(cos(fAngle));
    *pSin = static_cast<float>(sin(fAngle));
#endif
}

inline void __fastcall v2mul(float* vres, const float* v0, const float* v1)
{
    vres[0] = v0[0] * v1[0];
    vres[1] = v0[1] * v1[1];
}

inline void __fastcall v2mul(float* v0, const float* v1)
{
    v0[0] *= v1[0];
    v0[1] = v1[1] * v0[1];
}

void __fastcall v2add(float* vres, const float* v0, const float* v1)
{
    vres[0] = v0[0] + v1[0];
    vres[1] = v0[1] + v1[1];
}

void __fastcall v2add(float* v0, const float* v1)
{
    v0[0] += v1[0];
    v0[1] = v1[1] + v0[1];
}

void __fastcall v2mmul(float* v0, const float* m0)
{
    V1 x = v0[0];
    V1 y = v0[1];
    v0[0] = x * m0[0] + y * m0[2];
    v0[1] = x * m0[1] + y * m0[3];
}

void __fastcall v2mtmul(float* v0, const float* m0)
{
    V1 x = v0[0];
    V1 y = v0[1];
    v0[0] = x * m0[0] + y * m0[1];
    v0[1] = x * m0[2] + y * m0[3];
}

float __fastcall v2norm(float* v0)
{
    if (v0[0] == 0.0f && v0[1] == 0.0f)
        return 0.0f;
    V1 len = fast_sqr(v0[0] * v0[0] + v0[1] * v0[1]);
    if (len == 0.0f)
        return 0.0f;
    V1 rlen = 1.0f / len;
    v0[0] *= rlen;
    v0[1] *= rlen;
    return len;
}

float __fastcall v2norm(float* v0, float* v1)
{
    v0[0] = v1[0];
    v0[1] = v1[1];
    return v2norm(v0);
}

float __fastcall v2len(const float* v0)
{
    return fast_sqr(v0[0] * v0[0] + v0[1] * v0[1]);
}

inline float __fastcall v2len2(const float* v0)
{
    return v0[0] * v0[0] + v0[1] * v0[1];
}

float __fastcall v2dist(const float* v0, const float* v1)
{
    V2 v2 = {v0[0] - v1[0], v0[1] - v1[1]};
    return fast_sqr(v2[0] * v2[0] + v2[1] * v2[1]);
}

inline float __fastcall v2dist2(const float* v0, const float* v1)
{
    V2 v2 = {v0[0] - v1[0], v0[1] - v1[1]};
    return v2len2(v2);
}

inline float __fastcall v2dot(const float* v0, const float* v1)
{
    return v0[0] * v1[0] + v0[1] * v1[1];
}

void __fastcall v2scalar(float* v0, float scalar)
{
    v0[0] *= scalar;
    v0[1] *= scalar;
}

inline void __fastcall v2scalar(float* v0, float* v1, float scalar)
{
    // Both Windows and SLUS read the first component for both stores.
    v0[0] = scalar * v1[0];
    v0[1] = scalar * v1[0];
}

inline void __fastcall v2addscalar(float* v0, const float* v1, const float* v2, float scalar)
{
    v0[0] += v2[0] * scalar + v1[0];
    v0[1] += v2[1] * scalar + v1[1];
}

void __fastcall v2sub(float* v0, const float* v1)
{
    v0[0] -= v1[0];
    v0[1] -= v1[1];
}

void __fastcall v2sub(float* vres, const float* v0, const float* v1)
{
    vres[0] = v0[0] - v1[0];
    vres[1] = v0[1] - v1[1];
}

inline V1 __fastcall vproj(float* V_proj, float* V_orthonomal, float* V_ind, float* V_enhed)
{
    V1 projektions_laengde = vdot(V_ind, V_enhed);
    vscalar(V_proj, V_enhed, projektions_laengde);
    vsub(V_orthonomal, V_ind, V_proj);
    return projektions_laengde;
}

inline V1 __fastcall v2proj(float* V_proj, float* V_orthonomal, float* V_ind, float* V_enhed)
{
    V1 projektions_laengde = v2dot(V_ind, V_enhed);
    v2scalar(V_proj, V_enhed, projektions_laengde);
    v2sub(V_orthonomal, V_ind, V_proj);
    return projektions_laengde;
}

inline float __fastcall vlsectiondist(float* lnst, float* lnen, float* p0)
{
    V3 v0, v1, v2;
    vsub(v0, lnen, lnst);
    vsub(v1, lnen, p0);
    if (vdot(v1, v0) < 0.0f)
        return fast_sqr(vlen2(v1));
    vsub(v1, p0, lnst);
    if (vdot(v1, v0) < 0.0f)
        return fast_sqr(vlen2(v1));
    vnorm(v0);
    vcross(v2, v0, v1);
    return fast_sqr(vlen2(v2));
}

inline bool __fastcall skaer_linie_med_plan(float* skaering, float* linie_punkt,
    float* linie_retning, float* plan_punkt, float* plan_retning)
{
    V1 cos_plan_linie_retning = vdot(linie_retning, plan_retning);
    if (fast_fabs(cos_plan_linie_retning) < 1.0e-10f)
        return false;
    V1 plan_konstant = vdot(plan_punkt, plan_retning);
    V1 tid = (plan_konstant - vdot(linie_punkt, plan_retning)) / cos_plan_linie_retning;
    vscalar(skaering, linie_retning, tid);
    vadd(skaering, linie_punkt);
    return true;
}

inline bool __fastcall skaer_plan_med_plan(float* skaering_retning, float* skaerings_punkt,
    float* plan0_punkt, float* plan0_retning, float* plan1_punkt, float* plan1_retning)
{
    vcross(skaering_retning, plan1_retning, plan0_retning);
    if (vlen2(skaering_retning) < 0.000001f)
        return false;
    V3 soege_linie_retning;
    vcross(soege_linie_retning, skaering_retning, plan0_retning);
    skaer_linie_med_plan(skaerings_punkt, plan0_punkt, soege_linie_retning, plan1_punkt, plan1_retning);
    vnorm(skaering_retning);
    return true;
}

inline bool __fastcall PlanePlaneInter(float* lndir, float* lnpos, float* p0, float* p1)
{
    V3 v0, v1;
    vscalar(v0, p0, -p0[3]);
    vscalar(v1, p1, -p1[3]);
    return skaer_plan_med_plan(lndir, lnpos, v0, p0, v1, p1);
}

inline int __fastcall LineSphereInter(float* interpos, const float* lndir, const float* lnpos,
    const float* cen, V1 radius)
{
    V3 v0;
    vsub(v0, lnpos, cen);
    V1 a = vlen2(lndir);
    V1 b = 2.0f * vdot(v0, lndir);
    V1 c = vlen2(v0) - radius * radius;
    V1 d = b * b - 4.0f * a * c;
    if (d < 0.0f)
        return 0;
    d = fast_sqr(d);
    V1 t = (d > -b ? d - b : -b - d) / (2.0f * a);
    if (t < 0.0f)
        return 0;
    vcpy(interpos, lndir);
    vscalar(interpos, t);
    vadd(interpos, lnpos);
    return 1;
}

template<class T>
inline void exg(T& t1, T& t2)
{
    T tmp = t1;
    t1 = t2;
    t2 = tmp;
}

inline int __fastcall LineSphereInter(float* interpos1, float* interpos2, const float* lndir,
    const float* lnpos, const float* cen, V1 radius)
{
    V3 v0;
    vsub(v0, lnpos, cen);
    V1 a = vlen2(lndir);
    V1 b = 2.0f * vdot(v0, lndir);
    V1 c = vlen2(v0) - radius * radius;
    V1 d = b * b - 4.0f * a * c;
    if (d < 0.0f)
        return 0;
    d = fast_sqr(d);
    V1 t1 = (d - b) / (2.0f * a);
    V1 t2 = (-b - d) / (2.0f * a);
    if (t1 > t2)
        exg(t1, t2);
    vcpy(interpos1, lndir);
    vscalar(interpos1, t1);
    vadd(interpos1, lnpos);
    vcpy(interpos2, lndir);
    vscalar(interpos2, t2);
    vadd(interpos2, lnpos);
    return 2;
}

inline float __fastcall qlen(const float* q0)
{
    return fast_sqr(q0[0] * q0[0] + q0[1] * q0[1] + q0[2] * q0[2] + q0[3] * q0[3]);
}

inline float __fastcall qdist(const float* q0, const float* q1)
{
    Q4 q2 = {q1[0] - q0[0], q1[1] - q0[1], q1[2] - q0[2], q1[3] - q0[3]};
    return fast_sqr(q2[0] * q2[0] + q2[1] * q2[1] + q2[2] * q2[2] + q2[3] * q2[3]);
}

void __fastcall quattomat(float* mat, const float* q)
{
    float s = 2.0f / (q[0] * q[0] + q[1] * q[1] + q[2] * q[2] + q[3] * q[3]);
    float xs = q[0] * s;
    float ys = q[1] * s;
    float zs = q[2] * s;
    float wx = q[3] * xs;
    float wy = q[3] * ys;
    float wz = q[3] * zs;
    float xx = q[0] * xs;
    float xy = q[0] * ys;
    float xz = q[0] * zs;
    float yy = q[1] * ys;
    float yz = q[1] * zs;
    float zz = q[2] * zs;
    mat[6] = 1.0f - (yy + zz);
    mat[7] = xy + wz;
    mat[8] = xz - wy;
    mat[3] = xy - wz;
    mat[4] = 1.0f - (xx + zz);
    mat[5] = yz + wx;
    mat[0] = xz + wy;
    mat[1] = yz - wx;
    mat[2] = 1.0f - (xx + yy);
}

void __fastcall mattoquat(float* q, const float* m0)
{
    M33 mat;
    vcpy(mat, m0 + 6);
    vcpy(mat + 3, m0 + 3);
    vcpy(mat + 6, m0);
    LV3 nxt = {1, 2, 0};
    float tr = mat[0] + mat[4] + mat[8];
    float s;
    if (tr > 0.0f)
    {
        s = fast_sqr(tr + 1.0f);
        q[3] = s * 0.5f;
        s = 0.5f / s;
        q[0] = (mat[5] - mat[7]) * s;
        q[1] = (mat[6] - mat[2]) * s;
        q[2] = (mat[1] - mat[3]) * s;
    }
    else
    {
        int i = 0;
        if (mat[4] > mat[0]) i = 1;
        if (mat[8] > mat[i * 3 + i]) i = 2;
        int j = nxt[i];
        int k = nxt[j];
        s = fast_sqr((mat[i * 3 + i] - (mat[j * 3 + j] + mat[k * 3 + k])) + 1.0f);
        q[i] = s * 0.5f;
        s = 0.5f / s;
        q[3] = (mat[j * 3 + k] - mat[k * 3 + j]) * s;
        q[j] = (mat[i * 3 + j] + mat[j * 3 + i]) * s;
        q[k] = (mat[i * 3 + k] + mat[k * 3 + i]) * s;
    }
}

void __fastcall slerp(float t, float* p, float* q, float* qt)
{
    const float epsilon = REH2_MATH_EPSILON;
    float omega;
    float cosom = vdot(p, q) + p[3] * q[3];
    float sinom;
    float sclp;
    float sclq;
    int i;
    if (1.0f + cosom > epsilon)
    {
        if (1.0f - cosom > epsilon)
        {
            omega = ACOS(cosom);
            sinom = fast_sin(omega);
            sclp = fast_sin((1.0f - t) * omega) / sinom;
            sclq = fast_sin(t * omega) / sinom;
        }
        else
        {
            sclp = 1.0f - t;
            sclq = t;
        }
        for (i = 0; i < 4; ++i)
            qt[i] = sclp * p[i] + sclq * q[i];
    }
    else
    {
        qt[0] = -p[1];
        qt[1] = p[0];
        qt[2] = -p[3];
        qt[3] = p[2];
        sclp = fast_sin((1.0f - t) * 1.57079633f);
        sclq = fast_sin(t * 1.57079633f);
        // The opposite-quaternion branch retains the fourth component set above.
        for (i = 0; i < 3; ++i)
            qt[i] = sclp * p[i] + sclq * qt[i];
    }
}

// These spline helpers survive in the earlier Windows images and SLUS
// zmath.cpp. Qmulti uses a different evaluation order from qmul below.
inline void __fastcall Qassign(float* q_ind, float* q_res)
{
    q_res[0] = q_ind[0];
    q_res[1] = q_ind[1];
    q_res[2] = q_ind[2];
    q_res[3] = q_ind[3];
}

inline void __fastcall Qconjuger(float* q_res)
{
    q_res[0] = -q_res[0];
    q_res[1] = -q_res[1];
    q_res[2] = -q_res[2];
}

inline void __fastcall Qadd_selv(float* q_ind, float* q_res)
{
    q_res[0] += q_ind[0];
    q_res[1] += q_ind[1];
    q_res[2] += q_ind[2];
    q_res[3] += q_ind[3];
}

inline void __fastcall Qmulti(float* q_ind1, float* q_ind2, float* q_res)
{
    q_res[0] = q_ind2[3] * q_ind1[0] + q_ind2[2] * q_ind1[1] + q_ind1[3] * q_ind2[0] - q_ind2[1] * q_ind1[2];
    q_res[1] = q_ind2[3] * q_ind1[1] + q_ind1[2] * q_ind2[0] + q_ind1[3] * q_ind2[1] - q_ind1[0] * q_ind2[2];
    q_res[2] = q_ind2[3] * q_ind1[2] + q_ind2[1] * q_ind1[0] + q_ind1[3] * q_ind2[2] - q_ind2[0] * q_ind1[1];
    q_res[3] = q_ind2[3] * q_ind1[3] - q_ind1[0] * q_ind2[0] - q_ind2[1] * q_ind1[1] - q_ind1[2] * q_ind2[2];
}

inline void __fastcall Qscalar_multi_selv(float faktor, float* q_res)
{
    q_res[0] *= faktor;
    q_res[1] *= faktor;
    q_res[2] *= faktor;
    q_res[3] *= faktor;
}

inline void __fastcall Qln(float* q_ind, float* q_ud)
{
    float cosv = q_ind[3];
    if (cosv > 1.0f)
        cosv = 1.0f;
    else if (cosv < -1.0f)
        cosv = -1.0f;
    float vinkel = ACOS(cosv);
    float factor;
    if (vinkel > 0.00001f)
        factor = vinkel / fast_sin(vinkel);
    else
        factor = 1.0f;
    q_ud[3] = 0.0f;
    q_ud[0] = q_ind[0] * factor;
    q_ud[1] = q_ind[1] * factor;
    q_ud[2] = q_ind[2] * factor;
}

inline void __fastcall Qexp(float* q_ind, float* q_ud)
{
    float laengde_i_anden = vlen2(q_ind);
    if (laengde_i_anden > 1.0e-9f)
    {
        float laengde = fast_sqr(laengde_i_anden);
        float factor = fast_sin(laengde) / laengde;
        q_ud[3] = fast_cos(laengde);
        q_ud[0] = q_ind[0] * factor;
        q_ud[1] = q_ind[1] * factor;
        q_ud[2] = q_ind[2] * factor;
    }
    else
    {
        q_ud[3] = 1.0f;
        q_ud[0] = 0.0f;
        q_ud[1] = 0.0f;
        q_ud[2] = 0.0f;
    }
}

inline void __fastcall a_i(float* q_im, float* q_i, float* q_ip, float* a_i)
{
    Q4 q_temp, q_temp2, q_accu, q_i_invers;
    Qassign(q_i, q_i_invers);
    Qconjuger(q_i_invers);
    Qmulti(q_i_invers, q_im, q_temp);
    Qln(q_temp, q_accu);
    Qmulti(q_i_invers, q_ip, q_temp);
    Qln(q_temp, q_temp2);
    Qadd_selv(q_temp2, q_accu);
    Qscalar_multi_selv(-0.25f, q_accu);
    Qexp(q_accu, q_temp);
    Qmulti(q_i, q_temp, q_accu);
    Qassign(q_accu, a_i);
}

// Fixed-point form with the first and last rows exchanged.
inline void __fastcall quattomat(int* mat, float* q)
{
    M33 fmat;
    int a;
    const float scale = 1073741824.0f;
    quattomat(fmat, q);
    for (a = 0; a != 3; ++a)
        mat[a] = (int)(fmat[a + 6] * scale);
    for (a = 0; a != 3; ++a)
        mat[a + 3] = (int)(fmat[a + 3] * scale);
    for (a = 0; a != 3; ++a)
        mat[a + 6] = (int)(fmat[a] * scale);
}

void __fastcall qshortarc(float* q, const float* p)
{
    float cmp1 = (p[0] - q[0]) * (p[0] - q[0]) + (p[1] - q[1]) * (p[1] - q[1]) +
        (p[2] - q[2]) * (p[2] - q[2]) + (p[3] - q[3]) * (p[3] - q[3]);
    float cmp2 = (q[0] + p[0]) * (q[0] + p[0]) + (q[1] + p[1]) * (q[1] + p[1]) +
        (q[2] + p[2]) * (q[2] + p[2]) + (q[3] + p[3]) * (q[3] + p[3]);
    if (cmp1 > cmp2)
    {
        q[0] = -q[0];
        q[1] = -q[1];
        q[2] = -q[2];
        q[3] = -q[3];
    }
}

inline void __fastcall quatspline(float* quatr, V1 u, float* qm1, float* qp0, float* qp1, float* qp2)
{
    Q4 ai, bi1, qp0qp1, aibi1;
    qshortarc(qm1, qp0);
    qshortarc(qp1, qp0);
    qshortarc(qp2, qp1);
    a_i(qm1, qp0, qp1, ai);
    a_i(qp0, qp1, qp2, bi1);
    slerp(u, qp0, qp1, qp0qp1);
    slerp(u, ai, bi1, aibi1);
    slerp(2.0f * u * (1.0f - u), qp0qp1, aibi1, quatr);
}

// The slow path chooses the shorter arc before spherical interpolation.
static inline void __fastcall quatinterpul(float t, float* quads, float* quadd, float* quatr)
{
    Q4 q0;
    q0[0] = quads[0];
    q0[1] = quads[1];
    q0[2] = quads[2];
    q0[3] = quads[3];
    qshortarc(q0, quadd);
    slerp(t, q0, quadd, quatr);
}

inline void __fastcall angslerp(float* qt, const float* p, const float* q, float maxangle, float minangle)
{
    float cosom = p[3] * q[3] + p[2] * q[2] + p[1] * q[1] + p[0] * q[0];
    if (1.0f + cosom > 0.00001f)
    {
        if (1.0f - cosom > 0.00001f)
        {
            float omega = ACOS(cosom);
            V1 t = 1.0f;
            if (omega > maxangle)
                t = maxangle / omega;
            else if (omega < minangle)
                t = minangle / omega;
            float sinom = fast_sin(omega);
            float sclp = fast_sin((1.0f - t) * omega) / sinom;
            float sclq = fast_sin(t * omega) / sinom;
            for (int i = 0; i < 4; ++i)
                qt[i] = sclp * p[i] + sclq * q[i];
        }
        else
        {
            qt[0] = q[0];
            qt[1] = q[1];
            qt[2] = q[2];
            qt[3] = q[3];
        }
    }
    else
    {
        qt[0] = q[0];
        qt[1] = q[1];
        qt[2] = q[2];
        qt[3] = q[3];
    }
}

inline void __fastcall qangpul(float* qres, const float* q0, const float* q1, V1 maxangle, V1 minangle)
{
    Q4 q2 = {q0[0], q0[1], q0[2], q0[3]};
    qshortarc(q2, q1);
    angslerp(qres, q2, q1, maxangle, minangle);
}

inline void __fastcall qnorm(float* q)
{
    float len = fast_sqr(q[0] * q[0] + q[1] * q[1] + q[2] * q[2] + q[3] * q[3]);
    if (len != 0.0f)
    {
        len = 1.0f / len;
        q[0] *= len;
        q[1] *= len;
        q[2] *= len;
        q[3] *= len;
    }
}

void __fastcall qmul(float* q0, const float* q1, const float* q2)
{
    q0[0] = q1[3] * q2[0] + q2[2] * q1[1] + q2[3] * q1[0] - q2[1] * q1[2];
    q0[1] = q1[3] * q2[1] - q2[2] * q1[0] + q2[3] * q1[1] + q1[2] * q2[0];
    q0[2] = q1[3] * q2[2] + q2[1] * q1[0] - q2[0] * q1[1] + q2[3] * q1[2];
    q0[3] = q2[3] * q1[3] - q1[0] * q2[0] - q2[1] * q1[1] - q1[2] * q2[2];
}

inline void __fastcall vqmul(float* q0, const float* v1, const float* q2)
{
    q0[0] = q2[2] * v1[1] + q2[3] * v1[0] - q2[1] * v1[2];
    q0[1] = q2[3] * v1[1] - q2[2] * v1[0] + v1[2] * q2[0];
    q0[2] = q2[1] * v1[0] - q2[0] * v1[1] + q2[3] * v1[2];
    q0[3] = -(v1[0] * q2[0]) - q2[1] * v1[1] - v1[2] * q2[2];
}

inline void __fastcall qscalar(float* q0, float s)
{
    q0[0] *= s;
    q0[1] *= s;
    q0[2] *= s;
    q0[3] *= s;
}

inline void __fastcall qaddscalar(float* q0, const float* q1, float s)
{
    q0[0] += s * q1[0];
    q0[1] += s * q1[1];
    q0[2] += s * q1[2];
    q0[3] += s * q1[3];
}

inline void __fastcall qaddscalar(float* q0, const float* q1, const float* q2, float s)
{
    q0[0] = s * q2[0] + q1[0];
    q0[1] = s * q2[1] + q1[1];
    q0[2] = s * q2[2] + q1[2];
    q0[3] = s * q2[3] + q1[3];
}

// SLUS groups these triangle solvers with createmat. All three are
// present in the earlier Windows images and discarded by the retail links.
float __fastcall CosRelaLLL(float a, float b, float c)
{
    if (a + b <= c)
        return 0.0f;
    return ACOS((b * b + c * c - a * a) / (2.0f * b * c));
}

float __fastcall CosRelaLAL(float b, float bc, float c)
{
    return fast_sqr(b * b + c * c - 2.0f * b * c * fast_cos(bc));
}

float __fastcall CosRelaLLA(float a, float b, float ac)
{
    float sinAC = fast_sin(ac);
    if (sinAC == 0.0f)
        return fast_fabs(a);
    float konstant = b / sinAC;
    float sinBC = a / konstant;
    float bc = ASIN(sinBC);
    // Follow SLUS arithmetic order here. Earlier Windows images
    // evaluate pi - bc - ac, as checked by the separate control.
    float ab = -bc - ac + 3.14159265f;
    return fast_sin(ab) * konstant;
}

void __fastcall createmat(float* m0, const float* v0, const float* up)
{
    const float epsilon = REH2_MATH_EPSILON;
    if (v0)
    {
        vcpy(m0, v0);
        if (vnorm(m0) < epsilon)
            vset(m0, 0.0f, 0.0f, 1.0f);
    }
    else
        vset(m0, 0.0f, 0.0f, 1.0f);

    if (up)
    {
        if (fast_fabs(vdot(m0, up)) > 1.0f - epsilon)
            vset(m0, 0.0f, 1.0f, 0.0f);
        vcross(m0 + 6, up, m0);
    }
    else
    {
        V3 v1 = {0.0f, 1.0f, 0.0f};
        if (fast_fabs(vdot(m0, v1)) > 1.0f - epsilon)
            vset(v1, 1.0f, 0.0f, 0.0f);
        vcross(m0 + 6, v1, m0);
    }
    vnorm(m0 + 6);
    vcross(m0 + 3, m0, m0 + 6);
}

#include "engine/zstdlib/checkcutinside_inline.h"

bool __fastcall CheckCutInside(const float* vertexptr, const float* pn, const float* cp)
{
    return CheckCutInsideTolerance(vertexptr, pn, cp, -REH2_MATH_EPSILON);
}

// PS2 takes only the endpoints. The extra flag reproduces VC6's choice
// to inline the projection for just the first edge.
static __forceinline bool LnSphColl(float* Pos1, float* Pos2, bool inlineProjection)
{
    if (vlen2(Pos1) < 1.0f)
        return true;
    V3 v;
    vsub(v, Pos2, Pos1);
    V1 len = vnorm(v);
#pragma inline_depth(0)
    V1 dot = -(inlineProjection
        ? v[0] * Pos1[0] + v[1] * Pos1[1] + v[2] * Pos1[2]
        : vdot(v, Pos1));
#pragma inline_depth()
    if (dot > len || dot < 0.0f)
        return false;
    v[0] *= dot;
    v[1] *= dot;
    v[2] *= dot;
    vadd(v, Pos1);
#pragma inline_depth(0)
    len = vlen(v);
#pragma inline_depth()
    if (len > 1.0f)
        return false;
    return true;
}

bool __fastcall PolySphColl(const float* SphPos, const float* SphMat,
    const float* inPos1, const float* inPos2, const float* inPos3)
{
    M33 Poses;
    V3p Pos1 = Poses;
    V3p Pos2 = Poses + 3;
    V3p Pos3 = Poses + 6;
    V3 Norm, DPos1, DPos2;
    vsub(Pos1, inPos1, SphPos);
    vsub(Pos2, inPos2, SphPos);
    vsub(Pos3, inPos3, SphPos);
    vmtmul(Pos1, SphMat);
    vmtmul(Pos2, SphMat);
    vmtmul(Pos3, SphMat);

    vsub(DPos1, Pos2, Pos1);
    vsub(DPos2, Pos3, Pos2);
    vcross(Norm, DPos1, DPos2);
    if (vlen2(Norm) < REH2_MATH_EPSILON)
        return false;

    if (LnSphColl(Pos1, Pos2, true)) return true;
    if (LnSphColl(Pos2, Pos3, false)) return true;
    if (LnSphColl(Pos3, Pos1, false)) return true;

    vnorm(Norm);
    V1 len = vdot(Norm, Pos1);
    if (fast_fabs(len) > 1.0f)
        return false;
    vscalar(Norm, len);
    // The Windows caller keeps CheckCutInside separate.
#pragma inline_depth(0)
    if (!CheckCutInside(Poses, Norm, Norm))
        return false;
#pragma inline_depth()
    return true;
}

// The contact overload returns the distance or 2 when the segment misses.
// Its caller keeps vlen and vcpy as calls in each of the three edge tests.
__forceinline float __fastcall LnSphColl(float* cp, float* Pos1, float* Pos2)
{
    V3 v;
    vsub(v, Pos2, Pos1);
    V1 len = vnorm(v);
    V1 dot = -(v[0] * Pos1[0] + v[1] * Pos1[1] + v[2] * Pos1[2]);
    if (dot > len || dot < 0.0f)
        return 2.0f;
    v[0] *= dot;
    v[1] *= dot;
    v[2] *= dot;
    vadd(v, Pos1);
#pragma inline_depth(1)
    len = vlen(v);
    if (len > 1.0f)
        return 2.0f;
    vcpy(cp, v);
#pragma inline_depth()
    return len;
}

inline int __fastcall PolySphColl(float* cp, float* n0, const float* SphPos, const float* SphMat,
    const float* inPos1, const float* inPos2, const float* inPos3)
{
    M33 Poses;
    V3p Pos1 = Poses;
    V3p Pos2 = Poses + 3;
    V3p Pos3 = Poses + 6;
    V3 DPos1, DPos2;
    vsub(Pos1, inPos1, SphPos);
    vsub(Pos2, inPos2, SphPos);
    vsub(Pos3, inPos3, SphPos);
    vmtmul(Pos1, SphMat);
    vmtmul(Pos2, SphMat);
    vmtmul(Pos3, SphMat);

    vsub(DPos1, Pos2, Pos1);
    vsub(DPos2, Pos3, Pos2);
    vcross(cp, DPos1, DPos2);
    if (vlen2(cp) < REH2_MATH_EPSILON)
        return 0;
    vnorm(cp);
    V1 len = vdot(cp, Pos1);
    if (fast_fabs(len) > 1.0f)
        return 0;
    vscalar(cp, len);
    // Edges use bits 0..2, vertices 3..5 and the face bit 6.
    int lColiType = 64;
#pragma inline_depth(0)
    if (!CheckCutInside(Poses, cp, cp))
#pragma inline_depth()
    {
        V1 t = 1.0f;
        V1 len1 = vlen2(Pos1);
        V1 len2 = vlen2(Pos2);
        V1 len3 = vlen2(Pos3);
        if (len1 <= 1.0f || len2 <= 1.0f || len3 <= 1.0f)
        {
            V1 len = len1;
            V3p Pos = Pos1;
            lColiType = 8;
            if (len2 < len)
            {
                Pos = Pos2;
                lColiType = 16;
                len = len2;
            }
            if (len3 < len)
            {
                Pos = Pos3;
                lColiType = 32;
                len = len3;
            }
            t = fast_sqr(len);
            vcpy(cp, Pos);
        }
        V3 cp1;
        V1 t1 = LnSphColl(cp1, Pos1, Pos2);
        if (t > t1)
        {
            t = t1;
            lColiType = 1;
            vcpy(cp, cp1);
        }
        t1 = LnSphColl(cp1, Pos2, Pos3);
        if (t > t1)
        {
            t = t1;
            lColiType = 2;
            vcpy(cp, cp1);
        }
        t1 = LnSphColl(cp1, Pos3, Pos1);
        if (t > t1)
        {
            t = t1;
            lColiType = 4;
            vcpy(cp, cp1);
        }
        if (t == 1.0f)
            return 0;
    }
    vsub(DPos1, inPos2, inPos1);
    vsub(DPos2, inPos3, inPos2);
    vcross(n0, DPos1, DPos2);
    vmtmul(n0, SphMat);
    return lColiType;
}

inline float __fastcall ChkToPlane(const float* planeP, const float* planeN, const float* P)
{
    V3 dP;
    vsub(dP, P, planeP);
    return vdot(dP, planeN);
}

bool __fastcall rectBoxColi(const float* mMat1, const float* vPos1, const float* a,
                            const float* mMat2, const float* vPos2, const float* b)
{
    M33 B;
    V3 T;
    V3 Bf[3];
    mmtmul(B, mMat2, mMat1);
    vsub(T, vPos2, vPos1);
    vmtmul(T, mMat1);

    // The basis uses Z, Y, X order. Bias each absolute value for nearly parallel axes.
    const float reps = 1e-6f;
    Bf[0][0] = fast_fabs(B[6]);
    Bf[0][0] += reps;
    Bf[0][1] = fast_fabs(B[3]);
    Bf[0][1] += reps;
    Bf[0][2] = fast_fabs(B[0]);
    Bf[0][2] += reps;
    Bf[1][0] = fast_fabs(B[7]);
    Bf[1][0] += reps;
    Bf[1][1] = fast_fabs(B[4]);
    Bf[1][1] += reps;
    Bf[1][2] = fast_fabs(B[1]);
    Bf[1][2] += reps;
    Bf[2][0] = fast_fabs(B[8]);
    Bf[2][0] += reps;
    Bf[2][1] = fast_fabs(B[5]);
    Bf[2][1] += reps;
    Bf[2][2] = fast_fabs(B[2]);
    Bf[2][2] += reps;

    int r = 1;
    float t, s;

    // Face normals.
    t = fast_fabs(T[0]);
    r &= t <= a[0] + b[0] * Bf[0][0] + b[1] * Bf[0][1] + b[2] * Bf[0][2];
    if (!r) return false;

    s = T[0] * B[6] + T[1] * B[7] + T[2] * B[8];
    t = fast_fabs(s);
    r &= t <= b[0] + a[0] * Bf[0][0] + a[1] * Bf[1][0] + a[2] * Bf[2][0];
    if (!r) return false;

    t = fast_fabs(T[1]);
    r &= t <= a[1] + b[0] * Bf[1][0] + b[1] * Bf[1][1] + b[2] * Bf[1][2];
    if (!r) return false;

    t = fast_fabs(T[2]);
    r &= t <= a[2] + b[0] * Bf[2][0] + b[1] * Bf[2][1] + b[2] * Bf[2][2];
    if (!r) return false;

    s = T[0] * B[3] + T[1] * B[4] + T[2] * B[5];
    t = fast_fabs(s);
    r &= t <= b[1] + a[0] * Bf[0][1] + a[1] * Bf[1][1] + a[2] * Bf[2][1];
    if (!r) return false;

    s = T[0] * B[0] + T[1] * B[1] + T[2] * B[2];
    t = fast_fabs(s);
    r &= t <= b[2] + a[0] * Bf[0][2] + a[1] * Bf[1][2] + a[2] * Bf[2][2];
    if (!r) return false;

    // Nine cross products of edge directions. Parentheses around individual
    // products keep the projected extents in VC6's x87 addition order.
    s = T[2] * B[7] - T[1] * B[8];
    t = fast_fabs(s);
    r &= t <= (a[1] * Bf[2][0]) + (a[2] * Bf[1][0]) + b[1] * Bf[0][2] + b[2] * Bf[0][1];
    if (!r) return false;

    s = T[2] * B[4] - T[1] * B[5];
    t = fast_fabs(s);
    r &= t <= (a[1] * Bf[2][1]) + (a[2] * Bf[1][1]) + b[0] * Bf[0][2] + b[2] * Bf[0][0];
    if (!r) return false;

    s = T[2] * B[1] - T[1] * B[2];
    t = fast_fabs(s);
    r &= t <= (a[1] * Bf[2][2]) + (a[2] * Bf[1][2]) + b[0] * Bf[0][1] + b[1] * Bf[0][0];
    if (!r) return false;

    s = T[0] * B[8] - T[2] * B[6];
    t = fast_fabs(s);
    r &= t <= a[0] * Bf[2][0] + (a[2] * Bf[0][0]) + (b[1] * Bf[1][2]) + (b[2] * Bf[1][1]);
    if (!r) return false;

    s = T[0] * B[5] - T[2] * B[3];
    t = fast_fabs(s);
    r &= t <= a[0] * Bf[2][1] + (a[2] * Bf[0][1]) + b[0] * Bf[1][2] + (b[2] * Bf[1][0]);
    if (!r) return false;

    s = T[0] * B[2] - T[2] * B[0];
    t = fast_fabs(s);
    r &= t <= a[0] * Bf[2][2] + (a[2] * Bf[0][2]) + b[0] * Bf[1][1] + (b[1] * Bf[1][0]);
    if (!r) return false;

    s = T[1] * B[6] - T[0] * B[7];
    t = fast_fabs(s);
    r &= t <= a[0] * Bf[1][0] + (a[1] * Bf[0][0]) + (b[1] * Bf[2][2]) + (b[2] * Bf[2][1]);
    if (!r) return false;

    s = T[1] * B[3] - T[0] * B[4];
    t = fast_fabs(s);
    r &= t <= a[0] * Bf[1][1] + (a[1] * Bf[0][1]) + b[0] * Bf[2][2] + (b[2] * Bf[2][0]);
    if (!r) return false;

    s = T[1] * B[0] - T[0] * B[1];
    t = fast_fabs(s);
    r &= t <= a[0] * Bf[1][2] + (a[1] * Bf[0][2]) + b[0] * Bf[2][1] + (b[1] * Bf[2][0]);
    if (!r) return false;

    return true;
}

inline bool __fastcall rectBoxColi2(const float* m1, const float* p1, const float* s1,
                                    const float* m2, const float* p2, const float* s2)
{
    M33 nm1, nm2;
    vscalar(nm1 + 6, m1 + 6, s1[0]);
    vscalar(nm1 + 3, m1 + 3, s1[1]);
    vscalar(nm1, m1, s1[2]);
    vscalar(nm2 + 6, m2 + 6, s2[0]);
    vscalar(nm2 + 3, m2 + 3, s2[1]);
    vscalar(nm2, m2, s2[2]);
    return rectBoxColi2(nm1, p1, nm2, p2);
}

inline bool __fastcall BoxColi(V3p listVerts1, V3p listNorms1, int nrVerts1, V3p listVerts2, int nrVerts2)
{
    V3 dP;
    for (int a = 0; a != nrVerts1; ++a)
    {
        int b;
        for (b = 0; b != nrVerts2; ++b)
        {
            vsub(dP, listVerts2 + b * 3, listVerts1 + a * 3);
            if (vdot(dP, listNorms1 + a * 3) < 0.0f)
                break;
        }
        if (b == nrVerts2)
            return false;
    }
    return true;
}

inline void __fastcall GetNorms(V3p dst, const float* m)
{
    vcpy(dst, m);
    vcpy(dst + 3, m + 3);
    vcpy(dst + 6, m + 6);
    vneg(dst + 9, m);
    vneg(dst + 12, m + 3);
    vneg(dst + 15, m + 6);
}

inline void __fastcall GetNormVerts(V3p dst, V3p n, const float* p)
{
    for (int a = 0; a != 6; ++a)
        vadd(dst + 3 * a, n + 3 * a, p);
}

void __fastcall GetCorners(V3p dst, const float* m, const float* p)
{
    V3 PX, NX, AA, AS;
    vadd(PX, p, m + 6);
    vsub(NX, p, m + 6);
    vadd(AA, m + 3, m);
    vsub(AS, m + 3, m);
    vadd(dst, PX, AA);
    vadd(dst + 3, PX, AS);
    vsub(dst + 6, PX, AA);
    vsub(dst + 9, PX, AS);
    vadd(dst + 12, NX, AA);
    vadd(dst + 15, NX, AS);
    vsub(dst + 18, NX, AA);
    vsub(dst + 21, NX, AS);
}

bool __fastcall rectBoxColi2(const float* m1, const float* p1,
                             const float* m2, const float* p2)
{
    float nVerts[18], Norms[18], Verts[24];
    GetNorms(Norms, m1);
    GetNormVerts(nVerts, Norms, p1);
    GetCorners(Verts, m2, p2);
    if (!BoxColi(nVerts, Norms, 6, Verts, 8))
        return false;
    GetNorms(Norms, m2);
    GetNormVerts(nVerts, Norms, p2);
    GetCorners(Verts, m1, p1);
    return BoxColi(nVerts, Norms, 6, Verts, 8);
}

inline void __fastcall MakeNormalLineOnLine(float* rv, float* v)
{
    if (fast_fabs(v[0]) < 0.9f)
    {
        rv[0] = 0;
        rv[1] = -v[2];
        rv[2] = v[1];
    }
    else
    {
        rv[0] = v[2];
        rv[1] = 0;
        rv[2] = -v[0];
    }
}

inline float __fastcall DistToPlane(const float* vPoint, const float* vN, const float* vP)
{
    V3 vSub;
    vsub(vSub, vPoint, vP);
    return vdot(vSub, vN);
}

inline void __fastcall ProjVecToPlane(V3& vVec, const float* vN)
{
    V3 vNormal;
    float dot = vdot(vN, vVec);
    vscalar(vNormal, vN, dot);
    vsub(vVec, vVec, vNormal);
}

inline float __fastcall ProjPointToPlane(float* vPoint, const float* vN, const float* vP)
{
    V3 vD, vSub;
    vsub(vSub, vPoint, vP);
    float fDistToPlane = vdot(vSub, vN);
    vscalar(vD, vN, fDistToPlane);
    vsub(vPoint, vPoint, vD);
    return fDistToPlane;
}

void __fastcall LoadRotationAxisAngle(M33& m, const float* v, float fAngle)
{
    float C = fast_cos(fAngle);
    float S = fast_sin(fAngle);
    float x2 = v[0] * v[0];
    float y2 = v[1] * v[1];
    float z2 = v[2] * v[2];
    float xs = v[0] * S;
    float ys = v[1] * S;
    float zs = v[2] * S;
    float xyOneMinusC = v[0] * v[1] * (1.0f - C);
    float zxOneMinusC = v[0] * v[2] * (1.0f - C);
    float yzOneMinusC = v[1] * v[2] * (1.0f - C);
    m[6] = x2 + C * (1.0f - x2);
    m[7] = xyOneMinusC + zs;
    m[8] = zxOneMinusC - ys;
    m[3] = xyOneMinusC - zs;
    m[4] = y2 + C * (1.0f - y2);
    m[5] = yzOneMinusC + xs;
    m[0] = zxOneMinusC + ys;
    m[1] = yzOneMinusC - xs;
    m[2] = z2 + C * (1.0f - z2);
}
