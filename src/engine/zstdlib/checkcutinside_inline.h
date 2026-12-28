#ifndef REH2_CHECKCUTINSIDE_INLINE_H
#define REH2_CHECKCUTINSIDE_INLINE_H

static inline bool CheckCutInsideTolerance(const float* vertexptr, const float* pn, const float* cp, float tolerance)
{
    // SLUS names these five float locals after x86 registers.
    // Project along the largest component of the plane normal.
    float ecx, edx, edi, esi, ebp;
    int cds1 = 1;
    int cds2 = 2;
    ecx = fast_fabs(pn[0]);
    edx = fast_fabs(pn[1]);
    if (ecx < edx)
    {
        ecx = edx;
        cds1 = 2;
        cds2 = 0;
    }
    edx = fast_fabs(pn[2]);
    if (ecx < edx)
    {
        cds1 = 0;
        cds2 = 1;
    }
    ecx = vertexptr[cds2] - vertexptr[cds2 + 3];
    edx = vertexptr[cds1 + 3] - vertexptr[cds1];
    edi = vertexptr[cds1 + 6] - vertexptr[cds1 + 3];
    esi = vertexptr[cds2 + 6] - vertexptr[cds2 + 3];
    ebp = edi * ecx + esi * edx;

    esi = cp[cds1] - vertexptr[cds1 + 3];
    edi = cp[cds2] - vertexptr[cds2 + 3];
    if ((edx * edi + ecx * esi) * ebp < tolerance)
        return false;
    ecx = vertexptr[cds2 + 3] - vertexptr[cds2 + 6];
    edx = vertexptr[cds1 + 6] - vertexptr[cds1 + 3];
    if ((edx * edi + ecx * esi) * ebp < tolerance)
        return false;
    ecx = vertexptr[cds2 + 6];
    ecx -= vertexptr[cds2];
    edx = vertexptr[cds1];
    edx -= vertexptr[cds1 + 6];
    esi = cp[cds1] - vertexptr[cds1];
    edi = cp[cds2] - vertexptr[cds2];
    if ((edx * edi + ecx * esi) * ebp < tolerance)
        return false;
    return true;
}

#endif
