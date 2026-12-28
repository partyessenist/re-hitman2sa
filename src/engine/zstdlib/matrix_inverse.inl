// SLUS emits the same two operations as private UV methods and free
// collision helpers. Keep both ABIs and a single arithmetic definition.
#ifdef REH2_UVPROJECT_INVERSE
inline float ZUVProject::CalcDeterminant(const float* v1, const float* v2, const float* v3)
#else
inline float __fastcall CalcDeterminant(const float* v1, const float* v2, const float* v3)
#endif
{
    return v1[0] * v2[1] * v3[2] + v1[2] * v2[0] * v3[1] + v2[2] * v1[1] * v3[0]
         - v1[2] * v2[1] * v3[0] - v1[1] * v2[0] * v3[2] - v2[2] * v1[0] * v3[1];
}

#ifdef REH2_UVPROJECT_INVERSE
inline bool ZUVProject::Invert3x3System(float* inv, const float* m)
#else
bool __fastcall Invert3x3System(float* inv, const float* m)
#endif
{
    float det = CalcDeterminant(m, m + 3, m + 6);
    if (det > -0.000001f && det < 0.000001f)
        return false;
    float invdet = 1.0f / det;
    inv[0] = (m[8] * m[4] - m[7] * m[5]) * invdet;
    inv[1] = (m[2] * m[7] - m[1] * m[8]) * invdet;
    inv[2] = (m[1] * m[5] - m[2] * m[4]) * invdet;
    inv[3] = (m[6] * m[5] - m[3] * m[8]) * invdet;
    inv[4] = (m[0] * m[8] - m[2] * m[6]) * invdet;
    inv[5] = (m[2] * m[3] - m[0] * m[5]) * invdet;
    inv[6] = (m[3] * m[7] - m[6] * m[4]) * invdet;
    inv[7] = (m[6] * m[1] - m[0] * m[7]) * invdet;
    inv[8] = (m[0] * m[4] - m[1] * m[3]) * invdet;
    return true;
}
