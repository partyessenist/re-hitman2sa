#ifndef REH2_TREECOMMON_INLINE_H
#define REH2_TREECOMMON_INLINE_H

#include "treecommon.h"
#include "zbasegeom.h"
#include "zmath.h"
#include "zmath_inline.h"
#include "bounds_inline.h"
#include "extpolymath.h"

// ConvToOCS is shared by the tree classes. Both tests and updates
// advance the upper endpoint before any expansion by the cube test.
// Keep the increments in the caller for VC6. HIGH must be a local array.
#define REH2_CONVERT_TREE_BOUNDS(LOW, HIGH, MIN_POINT, MAX_POINT) \
    do { \
        ConvToOCS((LOW), (MIN_POINT)); \
        ConvToOCS((HIGH), (MAX_POINT)); \
        ++(HIGH)[0]; \
        ++(HIGH)[1]; \
        ++(HIGH)[2]; \
    } while (0)

// Segment endpoints stay in floating point until the node traversal.
inline float TreeCoordinate(float value, float origin, float scale)
{
    float scaled = (value - origin) * scale;
    return scaled + 32768.0f;
}

// Keep the six scalar calls in CheckLinesegment2. A separate vector
// function makes VC6 inline the traversal wrapper as well. POINT must
// be a local pointer or array, as in REH2_CONVERT_TREE_BOUNDS.
#define REH2_TREE_ENDPOINT(POINT) \
    { TreeCoordinate((POINT)[0], m_vOrigin[0], m_fScale), \
      TreeCoordinate((POINT)[1], m_vOrigin[1], m_fScale), \
      TreeCoordinate((POINT)[2], m_vOrigin[2], m_fScale) }

// CheckCube and CheckPoint select the sign before adding the offset.
// Segment traversal computes both centers from the full dimension.
static inline int TreeChildOffset(int half, int high)
{
    return high ? half : -half;
}

static inline int TreeChildCenter(int center, int dimension, int high)
{
    return high == 0 ? center - (dimension >> 2) : center + (dimension >> 2);
}

// Copy the existing single-precision time into the packed heap entry.
static inline void QueueTreeChild(SlocSubNode* heap, int& count, const float& t, int index, void* child)
{
    SlocSubNode subNode;
    subNode.fT = t;
    subNode.uBits = static_cast<unsigned char>(index);
    subNode.pNode = child;
    AddToHeap(heap, count, subNode);
    ++count;
}

// Only the dynamic traversal uses the insertion result.
template<class Query>
static inline bool AppendTreeGeom(Query* query, ZBaseGeom* geom)
{
    ZBaseGeom** dest = query->pGeomList + query->lNrGeomsInList;
    bool added = false;
    if (dest < query->pGeomListEnd)
    {
        *dest = geom;
        ++query->lNrGeomsInList;
        added = true;
    }
    return added;
}

// STreeGetRightType and SGeomBoundCubeChk place the mask at different
// offsets. Both report a hit even if the destination list is already full.
template<class Query>
static inline bool CollectTreeGeom(Query* query, ZBaseGeom* geom, unsigned int mask)
{
    if (!geom)
        return false;
    int lOnBits = mask & geom->Control();
    if (!lOnBits)
        return false;
    if (geom->Control() & BaseGeomControl::InactiveOrHidden)
        return false;

    AppendTreeGeom(query, geom);
    return true;
}

static inline void TreeQueryBounds(float* extent, float* low, float* high,
    const float* matrix, const float* center, const float* size)
{
    vcpy(extent, size);
    TransformBox(matrix, extent);
    REH2_BOUNDS_FROM_CENTER(low, high, center, extent);
}

static inline unsigned int FilterGeometryBounds(ZBaseGeom** out, unsigned int nr,
    const float* matrix, const float* center, const float* size)
{
    for (unsigned int i = 0; i != nr; ++i)
    {
        ZBaseGeom* geom = out[i];
        float position[3], transform[9];
        geom->GetCen(position);
        mreset(transform);
        geom->GetRootMatPos(transform, position);
        if (!rectBoxColi(matrix, center, size, transform, position, geom->Size()))
        {
            out[i] = out[nr - 1];
            --i;
            --nr;
        }
    }
    return nr;
}

#endif
