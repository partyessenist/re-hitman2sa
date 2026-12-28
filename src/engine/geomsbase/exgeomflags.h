#ifndef REH2_EXGEOMFLAGS_H
#define REH2_EXGEOMFLAGS_H

// Inferred ExGeomData flags. The collision filter calls the
// second group moving objects, including vertex animation.
namespace ExGeomFlag
{
    enum
    {
        CameraMessages = 1,
        MovingObject = 2
    };
}

// Event owners must re-read m_geom after the virtual CreateExData.
template<class T>
inline void MarkMovingObject(T* const& geom)
{
    geom->CreateExData();
    geom->m_events->m_flags |= ExGeomFlag::MovingObject;
}

#endif
