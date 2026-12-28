#ifndef REH2_HM2BASECAMERA_INLINE_H
#define REH2_HM2BASECAMERA_INLINE_H

#include "engine/enginedata/scenecom_inline.h"
#include "engine/system/actions.h"
#include "engine/zstdlib/trigonometry.h"

// LookAround owns a separate four-vector bank. Base and first person
// have one additional vector for sneaking. Slot three has no known read.
struct CameraActionOffset
{
    enum { Lean, AlternateLean, Crouch, Unknown, Sneak };

    static void Init(V3* offsets, float lean, float alternate, float crouch, float z)
    {
        vset(offsets[Lean], lean, 0.0f, 0.0f);
        vset(offsets[AlternateLean], alternate, 0.0f, 0.0f);
        vset(offsets[Crouch], 0.0f, crouch, 0.0f);
        vset(offsets[Unknown], 0.0f, -100.0f, z);
    }

    static void LeanRight(ZHM2BaseCamera& camera, const float* left)
    {
        V3 target;
        vcpy(target, left);
        target[0] = -target[0];
        vpul(camera.m_offset, camera.m_offset, target, 0.025f);
    }

    static void ReturnToCenter(ZHM2BaseCamera& camera, float step)
    {
        if (vlen2(camera.m_offset) != 0.0f)
        {
            V3 zero;
            vset(zero, 0.0f, 0.0f, 0.0f);
            vpul(camera.m_offset, camera.m_offset, zero, step);
        }
    }
};

// Stick keeps the preferred distance in a separate interpolation target.
static inline void ReadCameraDistances(float& current, float& preferred)
{
    current = ReadSceneCom("CameraCurrentDist");
    preferred = ReadSceneCom("CameraPreferredDist");
}

// Shared by the stick and first-person cameras.
static inline void ConstrainCameraYaw(float& yaw)
{
    if (yaw < -REH2_RADIANS(20.0f))
        yaw = -REH2_RADIANS(20.0f);
    else if (yaw > REH2_RADIANS(20.0f))
        yaw = REH2_RADIANS(20.0f);
}

inline float ZHM2BaseCamera::InitialPitch(float* position)
{
    float target[3];
    vcpy(target, static_cast<ZHITMAN2*>(FollowGeom())->m_aimCopy);
    static_cast<ZIKLNKOBJ*>(FollowGeom())->GetFocalPoint(position);
    vsub(target, position);
    FollowGeom()->GetLocalVect(target);
    vnorm(target);
    return ASIN(target[1]);
}

inline void ZHM2BaseCamera::ApplyActionOffset(float* position, float* offset)
{
    float matrix[9];
    FollowGeom()->GetRootTM(matrix, offset);
    vcpy(offset, m_offset);
    vmmul(offset, matrix);
    vadd(position, offset);
}

template<class Camera>
static inline void PlaceCamera(Camera* camera, float* position, float* direction, const float& distance)
{
    vsetlen(direction, distance);
    vadd(position, direction);
    vcpy(camera->m_positionA, position);
    camera->CalculateActionOffsets(camera->m_positionA);
}

inline void ZHM2BaseCamera::AdjustCameraLength(float* position, float length)
{
    float delta[3];
    vcpy(delta, position);
    GetFocalPos(position, true);
    vsub(delta, position);
    vsetlen(delta, length);
    vadd(position, delta);
}

inline void ZHM2CameraCollision::ResetColiLengthTimed()
{
    m_timedLength = m_length;
    m_time = g_pSysInterface->m_frameTime;
}

inline float ZHM2CameraCollision::TimedDistance() const
{
    float length = m_timedLength - m_radius;
    return length > 0.0f ? length : 0.0f;
}

inline bool ZHM2BaseCamera::CheckCameraLength(float* position, float* length)
{
    float focal[3];
    GetFocalPos(focal, true);
    bool collided = m_collision->CheckColi(FollowGeom(), focal, position);
    if (collided)
    {
        float distance = m_collision->m_length - m_collision->m_radius;
        *length = distance > 0.0f ? distance : 0.0f;
    }
    return collided;
}

inline void ZHM2BaseCamera::EndStickCamera()
{
    ZHM2BaseCamera::End();
    g_pSysInterface->m_actions->RemoveActionMap("HM2StickCam");
}

#endif
