// lt2_5_math.h: LT 2.5 math that Jupiter lacks (Euler angles, plane intersections, rotation compare),
// transcribed step for step so AVP2 gets the same numbers.

#ifndef __LT2_5_MATH_H__
#define __LT2_5_MATH_H__

#include <math.h>
#include "iltmath.h"
#include "ltplane.h"

inline LTRESULT LT2_5_GetEulerAngles(ILTMath *pMath, const LTRotation &rRot,
                                     float *pitch, float *yaw, float *roll)
{
    if (!pMath) return LT_ERROR;

    LTRotation rTemp;
    LTVector vRight, vUp, vForward, vRef, vRefUp, vRefForward;
    float dot, side;

    rTemp = rRot;
    pMath->GetRotationVectors(rTemp, vRight, vUp, vForward);

    // Roll: the angle between the right vector and the level right vector.
    vRef = vForward.Cross(LTVector(0.0f, 1.0f, 0.0f));
    vRef.Normalize();
    vRefUp = vRef.Cross(vForward);
    if (roll)
    {
        dot = vRight.Dot(vRef);
        side = vRight.Dot(vRefUp);
        if (dot > 1.0f) dot = 1.0f; else if (dot < -1.0f) dot = -1.0f;
        if (side > 1.0f) side = 1.0f; else if (side < -1.0f) side = -1.0f;
        *roll = (float)acos(dot);
        if (side < 0.0f)
            *roll = -*roll;
    }

    // Take the roll out.
    pMath->AlignRotation(rTemp, vForward, vRefUp);
    pMath->GetRotationVectors(rTemp, vRight, vUp, vForward);

    // Pitch: the angle between the forward vector and the level forward vector.
    vRefUp.Init(0.0f, 1.0f, 0.0f);
    vRefForward = vRefUp.Cross(vRight);
    vRefForward.Normalize();
    if (pitch)
    {
        dot = vRefForward.Dot(vForward);
        side = vForward.Dot(vRefUp);
        if (dot > 1.0f) dot = 1.0f; else if (dot < -1.0f) dot = -1.0f;
        if (side > 1.0f) side = 1.0f; else if (side < -1.0f) side = -1.0f;
        *pitch = (float)acos(dot);
        if (side > 0.0f)
            *pitch = -*pitch;
    }

    // Take the pitch out.
    pMath->AlignRotation(rTemp, vRefForward, vRefUp);
    pMath->GetRotationVectors(rTemp, vRight, vUp, vForward);

    // Yaw.
    if (yaw)
    {
        dot = vForward.Dot(LTVector(0.0f, 0.0f, 1.0f));
        side = vForward.Dot(LTVector(1.0f, 0.0f, 0.0f));
        if (dot > 1.0f) dot = 1.0f; else if (dot < -1.0f) dot = -1.0f;
        if (side > 1.0f) side = 1.0f; else if (side < -1.0f) side = -1.0f;
        *yaw = (float)acos(dot);
        if (side < 0.0f)
            *yaw = -*yaw;
    }

    return LT_OK;
}

// LT 2.5's vector overload of SetupEuler, taking (pitch, yaw, roll).
inline LTRESULT LT2_5_SetupEuler(ILTMath *pMath, LTRotation &rRot, const LTVector &vAngles)
{
    return pMath ? pMath->SetupEuler(rRot, vAngles.x, vAngles.y, vAngles.z) : LT_ERROR;
}

inline LTRESULT LT2_5_GetEulerAngles(ILTMath *pMath, const LTRotation &rRot, LTVector &vAngles)
{
    return LT2_5_GetEulerAngles(pMath, rRot, &vAngles.x, &vAngles.y, &vAngles.z);
}

#ifndef LTPLANE_INTERSECT_NONE
#define LTPLANE_INTERSECT_NONE          0
#define LTPLANE_INTERSECT_HIT           1
#define LTPLANE_INTERSECT_FRONT         1
#define LTPLANE_INTERSECT_ON            2
#define LTPLANE_INTERSECT_BACK          3
#endif

inline int LT2_5_LineIntersect(const LTPlane &plane, const LTVector &vStart, const LTVector &vEnd,
                               int &pInfo, LTVector *vIntersectPt = 0)
{
    float fStartDist = plane.DistTo(vStart);
    float fEndDist = plane.DistTo(vEnd);

    if ((fStartDist > 0.0f && fEndDist > 0.0f) || (fStartDist < 0.0f && fEndDist < 0.0f))
    {
        pInfo = (fStartDist > 0.0f) ? LTPLANE_INTERSECT_FRONT : LTPLANE_INTERSECT_BACK;
        return LTPLANE_INTERSECT_NONE;
    }

    if (fStartDist == 0.0f)
    {
        pInfo = LTPLANE_INTERSECT_ON;
        if (vIntersectPt) *vIntersectPt = vStart;
        return LTPLANE_INTERSECT_HIT;
    }

    if (fEndDist == 0.0f)
    {
        pInfo = (fStartDist > 0.0f) ? LTPLANE_INTERSECT_FRONT : LTPLANE_INTERSECT_BACK;
        if (vIntersectPt) *vIntersectPt = vEnd;
        return LTPLANE_INTERSECT_HIT;
    }

    pInfo = (fStartDist > 0.0f) ? LTPLANE_INTERSECT_FRONT : LTPLANE_INTERSECT_BACK;
    if (!vIntersectPt)
        return LTPLANE_INTERSECT_HIT;

    // The direction scaled to length fT, as LT 2.5 wrote it.
    LTVector vDir = vEnd - vStart;
    float fLength = vDir.Mag();
    float fT = fStartDist * fLength / (fStartDist - fEndDist);
    vDir.Norm(fT);
    *vIntersectPt = vStart + vDir;
    return LTPLANE_INTERSECT_HIT;
}

#ifndef LTPLANE_RAY_INTERSECT_OFFSET
#define LTPLANE_RAY_INTERSECT_OFFSET    5000.0f
#endif

inline int LT2_5_RayIntersect(const LTPlane &plane, const LTVector &vOrigin, const LTVector &vDir,
                              int &pInfo, LTVector *vIntersectPt = 0)
{
    float fOriginDist = plane.DistTo(vOrigin);

    if (fOriginDist == 0.0f)
    {
        pInfo = LTPLANE_INTERSECT_ON;
        if (vIntersectPt) *vIntersectPt = vOrigin;
        return LTPLANE_INTERSECT_HIT;
    }

    LTVector vPerpDir = plane.m_Normal * -fOriginDist;
    float fAngle = vPerpDir.Dot(vDir);

    if (fAngle <= 0.0f)
    {
        pInfo = (fOriginDist > 0.0f) ? LTPLANE_INTERSECT_FRONT : LTPLANE_INTERSECT_BACK;
        return LTPLANE_INTERSECT_NONE;
    }

    if (!vIntersectPt)
        return LTPLANE_INTERSECT_HIT;

    LTVector vOffset = vDir * LTPLANE_RAY_INTERSECT_OFFSET;
    LTVector vDest = vOrigin + vOffset;
    float fDestDist = plane.DistTo(vDest);

    if (fOriginDist > 0.0f)
    {
        while (fDestDist >= 0.0f)
        {
            vDest += vOffset;
            fDestDist = plane.DistTo(vDest);
        }
    }
    else
    {
        while (fDestDist <= 0.0f)
        {
            vDest += vOffset;
            fDestDist = plane.DistTo(vDest);
        }
    }

    pInfo = (fOriginDist > 0.0f) ? LTPLANE_INTERSECT_FRONT : LTPLANE_INTERSECT_BACK;

    LTVector vFinalDir = vDest - vOrigin;
    float fLength = vFinalDir.Mag();
    float fT = fOriginDist * fLength / (fOriginDist - fDestDist);
    vFinalDir.Norm(fT);
    *vIntersectPt = vOrigin + vFinalDir;
    return LTPLANE_INTERSECT_HIT;
}

// LT 2.5's LTPlane::Init from three points, which Jupiter lacks: normal (pt3-pt1) x (pt2-pt1), through pt1.
inline void LT2_5_PlaneInit(LTPlane &plane, const LTVector &pt1, const LTVector &pt2, const LTVector &pt3)
{
    LTVector vAxis1 = pt3 - pt1;
    LTVector vAxis2 = pt2 - pt1;

    plane.m_Normal = vAxis1.Cross(vAxis2);
    plane.m_Normal.Norm();

    plane.m_Dist = plane.m_Normal.Dot(pt1);
}

inline LTBOOL LT2_5_RotEquals(const LTRotation &a, const LTRotation &b, float fVariance)
{
    return ((fabs(a.m_Quat[0] - b.m_Quat[0]) <= fVariance) &&
            (fabs(a.m_Quat[1] - b.m_Quat[1]) <= fVariance) &&
            (fabs(a.m_Quat[2] - b.m_Quat[2]) <= fVariance) &&
            (fabs(a.m_Quat[3] - b.m_Quat[3]) <= fVariance)) ? LTTRUE : LTFALSE;
}

#endif // __LT2_5_MATH_H__
