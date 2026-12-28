// Intentionally included in both PN triangle functions. VC6 emits a separate
// local third for each function. Retail passes 1/6 by value to vscalar.
    static const float third = 1.0f / 3.0f;
    V3 b300, b030, b003, b210, b120, b021, b012, b102, b201, b111;
    const float* pa = a->position;
    const float* pb = b->position;
    const float* pc = c->position;
    const float* na = a->normal;
    const float* nb = b->normal;
    const float* nc = c->normal;

    vcpy(b300, pa);
    vcpy(b030, pb);
    vcpy(b003, pc);

    // For the control point nearest a, project the edge onto b's normal
    // and apply the correction along a's normal. Repeat in both directions.
    V3 d;
    vsub(d, pa, pb);
    const float ab = vdot(d, nb);
    vsub(d, pb, pa);
    const float ba = vdot(d, na);
    vsub(d, pb, pc);
    const float bc = vdot(d, nc);
    vsub(d, pc, pb);
    const float cb = vdot(d, nb);
    vsub(d, pc, pa);
    const float ca = vdot(d, na);
    vsub(d, pa, pc);
    const float ac = vdot(d, nc);

    vaddscalar(b210, pb, pa, 2.0f);
    vaddscalar(b210, na, -ab);
    vscalar(b210, third);
    vaddscalar(b120, pa, pb, 2.0f);
    vaddscalar(b120, nb, -ba);
    vscalar(b120, third);
    vaddscalar(b021, pc, pb, 2.0f);
    vaddscalar(b021, nb, -bc);
    vscalar(b021, third);
    vaddscalar(b012, pb, pc, 2.0f);
    vaddscalar(b012, nc, -cb);
    vscalar(b012, third);
    vaddscalar(b102, pa, pc, 2.0f);
    vaddscalar(b102, nc, -ca);
    vscalar(b102, third);
    vaddscalar(b201, pc, pa, 2.0f);
    vaddscalar(b201, na, -ac);
    vscalar(b201, third);

    // Offset the mean of the six edge points away from the centroid.
    V3 edgeMean, vertexMean;
    vadd(edgeMean, b210, b120);
    vadd(edgeMean, b021);
    vadd(edgeMean, b012);
    vadd(edgeMean, b102);
    vadd(edgeMean, b201);
    vscalar(edgeMean, 1.0f / 6.0f);
    vadd(vertexMean, pa, pb);
    vadd(vertexMean, pc);
    vscalar(vertexMean, third);
    vsub(b111, edgeMean, vertexMean);
    vaddscalar(b111, edgeMean, b111, 0.5f);
