// Both methods emit the same corner triples in this order. Keeping the
// translation loop in the caller preserves the scalar VC6 expansion.
// The neighbor is read twice. Use an array entry without side effects.
// A function changes VC6's register assignment in the scalar control.
#define REH2_GRID_FACE_EXPOSED(index) \
    (!exposedOnly || !(index) || !(GetSubBoxFromIndex(index)->flags & ZSubBox::Disabled))

    unsigned int count = 0;
    float* dest = output;
    const V3* p = box->corners;

    if (REH2_GRID_FACE_EXPOSED(box->neighbors[ZSubBox::PositiveX]))
    {
        CopyTriangle(dest, p[0], p[4], p[1]);
        CopyTriangle(dest + 9, p[4], p[5], p[1]);
        dest += 18;
        count += 2;
    }

    if (REH2_GRID_FACE_EXPOSED(box->neighbors[ZSubBox::NegativeX]))
    {
        CopyTriangle(dest, p[6], p[3], p[2]);
        CopyTriangle(dest + 9, p[6], p[7], p[3]);
        dest += 18;
        count += 2;
    }

    if (REH2_GRID_FACE_EXPOSED(box->neighbors[ZSubBox::PositiveY]))
    {
        CopyTriangle(dest, p[0], p[3], p[4]);
        CopyTriangle(dest + 9, p[3], p[7], p[4]);
        dest += 18;
        count += 2;
    }

    if (REH2_GRID_FACE_EXPOSED(box->neighbors[ZSubBox::NegativeY]))
    {
        CopyTriangle(dest, p[1], p[5], p[6]);
        CopyTriangle(dest + 9, p[6], p[2], p[1]);
        dest += 18;
        count += 2;
    }

    if (REH2_GRID_FACE_EXPOSED(box->neighbors[ZSubBox::PositiveZ]))
    {
        CopyTriangle(dest, p[0], p[1], p[3]);
        CopyTriangle(dest + 9, p[1], p[2], p[3]);
        dest += 18;
        count += 2;
    }

    if (REH2_GRID_FACE_EXPOSED(box->neighbors[ZSubBox::NegativeZ]))
    {
        CopyTriangle(dest, p[6], p[5], p[4]);
        CopyTriangle(dest + 9, p[4], p[7], p[6]);
        dest += 18;
        count += 2;
    }

    for (unsigned int i = 0; i != count * 3; ++i, output += 3)
        vadd(output, box->center);

#undef REH2_GRID_FACE_EXPOSED
