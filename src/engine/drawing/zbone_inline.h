#ifndef REH2_ZBONE_INLINE_H
#define REH2_ZBONE_INLINE_H

#include "zprimcontrolbase.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zmath_inline.h"

// GetConvBones supplies a flat array of 3x3 matrices in mesh index order.
static inline const M33& BoneConversion(const float* matrices, int index)
{
    return reinterpret_cast<const M33*>(matrices)[index];
}

static inline void ApplyBoneParentPosition(ZBone* bone, const ZBone* parent)
{
    vmmul(bone->m_position, parent->m_matrix);
    vadd(bone->m_position, parent->m_position);
}

// The parent already holds its global transform. The caller supplies
// a local matrix even when the animation source is a quaternion.
static inline void ApplyBoneParent(ZBone* bone, const ZBone* parent)
{
    mmmul(bone->m_matrix, parent->m_matrix);
    ApplyBoneParentPosition(bone, parent);
}

// The root of a ZBoneQuat array also holds a matrix. Bind the pointer
// by reference so GetLinkMatPos_global reloads it after the matrix copy.
template<class Bone>
static inline void CopyBoneTransform(float* matrix, float* position,
    const Bone* const& bones, int index = 0)
{
    mcpy(matrix, bones[index].m_matrix);
    vcpy(position, bones[index].m_position);
}

// SetDefaultBones also converts position even though it keeps only the quaternion.
static inline void RemoveBoneParent(M33& matrix, V3& position, const ZBone& parent)
{
    mmtmul(matrix, parent.m_matrix);
    vsub(position, parent.m_position);
    vmtmul(position, parent.m_matrix);
}

#endif
