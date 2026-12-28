#ifndef REH2_KEY_CONTROL_GEOM_INLINE_H
#define REH2_KEY_CONTROL_GEOM_INLINE_H

// Both KeyControlGeom implementations transform the same local axes.
// Only the preview camera skips vrot for a pure translation.
static inline void ApplyKeyControlMotion(ZGEOM* geom, float* position, float* matrix,
    float* delta, float* angles, bool checkAngles)
{
    if (delta[0] || delta[1] || delta[2] || angles[0] || angles[1] || angles[2])
    {
        vscalar(delta, 4.0f);
        vmmul(delta, matrix);
        vadd(position, delta);
        float x[3], y[3], z[3];
        vset(x, matrix[6], matrix[3], matrix[0]);
        vset(y, matrix[7], matrix[4], matrix[1]);
        vset(z, matrix[8], matrix[5], matrix[2]);
        if (!checkAngles || angles[0] || angles[1] || angles[2])
        {
            vrot(x, angles);
            vrot(y, angles);
            vrot(z, angles);
        }
        vset(matrix + 6, x[0], y[0], z[0]);
        vset(matrix + 3, x[1], y[1], z[1]);
        vset(matrix, x[2], y[2], z[2]);
        geom->SetMatPos(matrix, position);
    }
}

#endif
