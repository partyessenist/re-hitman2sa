#ifndef REH2_BONEANIM_H
#define REH2_BONEANIM_H

// SLUS zanimfile.cpp records BONEANIM as int32. A nonzero value
// identifies a packed bone animation header in the file buffer.
typedef int BONEANIM;

// Inferred flags for frame submission, separate from ZBoneAnim.
namespace BoneFrame
{
    enum { Override = 1, Dual = 4 };
}

#endif
