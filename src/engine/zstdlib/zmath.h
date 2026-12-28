#ifndef REH2_ZMATH_H
#define REH2_ZMATH_H

// Inferred tolerance for vector and matrix calculations. Keep it a
// constant expression so VC6 folds the negative and complementary forms.
#define REH2_MATH_EPSILON (1.0f / 8192.0f)

// Provisional name shared by particle damping and the D3D gamma ramp.
float __fastcall SignedPower(float base, float exponent);
// Provisional Windows x87 helper used by ZHashBase and the graphics sliders.
float __fastcall LogBaseTwo(float value);
// Provisional Windows name. The shared EE callers use log10f.
float __fastcall SoundLog10(float value);
float __fastcall FloatRemainder(float value, float divisor);
float __fastcall float_floor(float value);
float __fastcall float_ceil(float value);

void __fastcall vscalar(float* vres, const float* v0, float scalar);
void __fastcall vscalar(float* v0, float scalar);
void __fastcall vneg(float* v0);
void __fastcall vneg(float* vres, const float* v0);
void __fastcall vmul(float* v0, const float* v1);
void __fastcall vmul(float* vres, const float* v0, const float* v1);
void __fastcall vrand(float* v0);
float __fastcall vangle(const float* v1, const float* v2);
float __fastcall vdist(const float* p0, const float* p1);
float __fastcall vdist2(const float* p0, const float* p1);
float __fastcall vdot(const float* v0, const float* v1);
float __fastcall vlen(const float* v0);
void __fastcall vsetlen(float* v0, float l);
void __fastcall mpul(float* mres, const float* m1, const float* m2, float t);
bool __fastcall vangpul(float* vres, const float* vsource, const float* vdest, float maxmoveangle);
void __fastcall vangularpul(float* vres, const float* inv1, const float* inv2, float pct, float lenpct);
void __fastcall vpul(float* vres, const float* v0, const float* v1, float t);

void __fastcall quattomat(float* mat, const float* q);
void __fastcall mattoquat(float* q, const float* m0);
void __fastcall qmul(float* q0, const float* q1, const float* q2);
void __fastcall qshortarc(float* q, const float* p);
void __fastcall slerp(float t, float* p, float* q, float* qt);
void __fastcall qpul(float* qres, const float* q0, const float* q1, float t);

void __fastcall mcpy(float* mres, const float* m0);
void __fastcall mmtmul(float* m0, const float* m1);
void __fastcall mmmul(float* m0, const float* m1);
void __fastcall mmtmul(float* m0, const float* m1, const float* m2);
void __fastcall mmmul(float* m0, const float* m1, const float* m2);
void __fastcall vmax(float* v0, const float* v1);
void __fastcall vmin(float* v0, const float* v1);
void __fastcall tmat(float* m1, const float* m0);
void __fastcall mreset(float* m0);

// The triangle solvers are retained on PS2.
float __fastcall CosRelaLLL(float a, float b, float c);
float __fastcall CosRelaLAL(float b, float bc, float c);
float __fastcall CosRelaLLA(float a, float b, float ac);
void __fastcall createmat(float* m0, const float* v0, const float* up);

float __fastcall GetAngle(float x, float y);
void __fastcall vrot(float* v0, const float* a0);
void __fastcall vrot(float* vres, const float* v0, const float* a0);
void __fastcall mtrot(float* m0, const float* a0);
void __fastcall mrot(float* m0, const float* a0);
void __fastcall sincos(float* pSin, float* pCos, float fAngle);
void __fastcall mrotaxis(float angle, float x, float y, float z, float* mat);

bool __fastcall CheckCutInside(const float* vertexptr, const float* pn, const float* cp);
bool __fastcall PolySphColl(const float* SphPos, const float* SphMat,
                            const float* inPos1, const float* inPos2, const float* inPos3);

bool __fastcall rectBoxColi(const float* mMat1, const float* vPos1, const float* a,
                            const float* mMat2, const float* vPos2, const float* b);
void __fastcall GetCorners(float* dst, const float* m, const float* p);
bool __fastcall rectBoxColi2(const float* m1, const float* p1,
                             const float* m2, const float* p2);
void __fastcall LoadRotationAxisAngle(float (&m)[9], const float* v, float fAngle);

float __fastcall v2norm(float* v0);
float __fastcall v2norm(float* v0, float* v1);
float __fastcall v2len(const float* v0);
float __fastcall v2dist(const float* v0, const float* v1);
void __fastcall v2scalar(float* v0, float scalar);
void __fastcall v2add(float* vres, const float* v0, const float* v1);
void __fastcall v2sub(float* vres, const float* v0, const float* v1);
void __fastcall v2add(float* v0, const float* v1);
void __fastcall v2mmul(float* v0, const float* m0);
void __fastcall v2mtmul(float* v0, const float* m0);
void __fastcall v2sub(float* v0, const float* v1);

template <class T>
inline bool PullToValue(T& out, T value, T target, T step)
{
    if (value > target)
    {
        out = value - step;
        if (out < target)
        {
            out = target;
            return true;
        }
    }
    else if (value < target)
    {
        out = value + step;
        if (out > target)
        {
            out = target;
            return true;
        }
    }
    else
        return true;
    return false;
}

#endif
