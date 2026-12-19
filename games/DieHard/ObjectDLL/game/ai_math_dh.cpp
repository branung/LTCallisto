// AI angle helpers: the unit axes, yaws from directions and objects, angle wrapping and differences,
// and two volume queries.

#include "characterai_dh.h"
#include "port_fpu_dh.h"
#include <math.h>

// The server interface CreateServerShell stores
extern ILTServer* g_pDHServerDE;

LTVector g_vDHRight = LTVector(1.0f, 0.0f, 0.0f);

LTVector g_vDHUp = LTVector(0.0f, 1.0f, 0.0f);

LTVector g_vDHForward = LTVector(0.0f, 0.0f, 1.0f);

LTFLOAT DH_WrapAngle(LTFLOAT fAngle);

// The yaw of a direction in the XZ plane, 0 along +Z, in [0, 2 pi).
LTFLOAT DH_VectorYaw(LTVector* pvDir)
{
	// The dot is summed as z, y, x and passed to acos as a double, as retail's x87 code did (port_fpu_dh.h)
	LTFLOAT fAngle;
	if (DH_PortFpu53())
	{
		const double fDot = ((double)g_vDHForward.z * pvDir->z + (double)g_vDHForward.y * pvDir->y)
			+ (double)g_vDHForward.x * pvDir->x;
		fAngle = (LTFLOAT)DH_PortAcos(fDot, true);
	}
	else
	{
		const float fDot = (g_vDHForward.z * pvDir->z + g_vDHForward.y * pvDir->y) + g_vDHForward.x * pvDir->x;
		fAngle = (LTFLOAT)DH_PortAcos(fDot, false);
	}
	if (pvDir->x < 0.0f)
	{
		fAngle = -fAngle;
	}

	return DH_WrapAngle(fAngle);
}

void DH_DirTo(HOBJECT hFrom, HOBJECT hTo, LTVector* pvDir);
void DH_DirToPos(HOBJECT hFrom, LTVector* pvPos, LTVector* pvDir);

LTFLOAT DH_YawTo(HOBJECT hFrom, HOBJECT hTo)
{
	LTVector vDir;
	DH_DirTo(hFrom, hTo, &vDir);
	return DH_VectorYaw(&vDir);
}

LTFLOAT DH_YawToPos(HOBJECT hFrom, LTVector* pvPos)
{
	LTVector vDir;
	DH_DirToPos(hFrom, pvPos, &vDir);
	return DH_VectorYaw(&vDir);
}

// The yaw an object faces.
LTFLOAT DH_ObjectYaw(HOBJECT hObj)
{
	LTRotation rRot;
	g_pDHServerDE->GetObjectRotation(hObj, &rRot);

	LTVector vU, vR, vF;
	g_pDHServerDE->GetRotationVectors(&rRot, &vU, &vR, &vF);
	return DH_VectorYaw(&vF);
}

// The flat unit direction from one object to another.
void DH_DirTo(HOBJECT hFrom, HOBJECT hTo, LTVector* pvDir)
{
	LTVector vFrom;
	g_pDHServerDE->GetObjectPos(hFrom, &vFrom);
	g_pDHServerDE->GetObjectPos(hTo, pvDir);

	pvDir->x -= vFrom.x;
	pvDir->z -= vFrom.z;
	pvDir->y = 0.0f;

	if (pvDir->x == 0.0f)
	{
		pvDir->x = 1.0f;
	}
	else
	{
		pvDir->Normalize();
	}
}

// The unit direction from an object to a position. Retail reads the object's
// position into *pvPos, so the caller's position is overwritten.
void DH_DirToPos(HOBJECT hFrom, LTVector* pvPos, LTVector* pvDir)
{
	*pvDir = *pvPos;
	g_pDHServerDE->GetObjectPos(hFrom, pvPos);
	*pvDir -= *pvPos;

	if (pvDir->x == 0.0f && pvDir->y == 0.0f)
	{
		pvDir->x = 1.0f;
	}
	else
	{
		pvDir->Normalize();
	}
}

// Into [0, 2 pi), giving up after 100 turns; 0 for NaN or anything past 1000.
LTFLOAT DH_WrapAngle(LTFLOAT fAngle)
{
	if (fabs(fAngle) > 1000.0) return 0.0f;
	if (*(uint32*)&fAngle == 0x7fc00000) return 0.0f;
	if (*(uint32*)&fAngle == 0xffc00000) return 0.0f;

	int nGuard = 100;
	while (fAngle > MATH_CIRCLE && nGuard)
	{
		fAngle -= MATH_CIRCLE;
		nGuard--;
	}
	while (fAngle < 0.0f)
	{
		if (!nGuard) break;
		fAngle += MATH_CIRCLE;
		nGuard--;
	}

	return fAngle;
}

// The signed turn from fA to fB, in [-pi, pi].
LTFLOAT DH_AngleDiff(LTFLOAT fA, LTFLOAT fB)
{
	fA = DH_WrapAngle(fA);
	fB = DH_WrapAngle(fB);

	LTFLOAT fDiff = fB - fA;
	if (fDiff > MATH_PI) return fB - MATH_CIRCLE - fA;
	if (fDiff < -MATH_PI) return fB + MATH_CIRCLE - fA;
	return fDiff;
}

// The angle between two unit vectors.
LTFLOAT DH_VectorAngle(LTVector* pvA, LTVector* pvB)
{
	return (LTFLOAT)acos(VEC_DOT(*pvA, *pvB));
}

// The yaw a directed volume at pvPos points along.
LTBOOL DH_VolumeYaw(LTVector* pvPos, LTFLOAT* pfYaw)
{
	DHAIVolume* pVolume = g_pDHAINodeMgr->GetVolume(g_pDHAINodeMgr->FindNearestNode(pvPos));
	if (!pVolume) return LTFALSE;
	if (!pVolume->m_bDirected) return LTFALSE;

	LTVector vDir = pVolume->m_vTo;
	vDir -= pVolume->m_vFrom;
	vDir.Normalize();
	*pfYaw = DH_VectorYaw(&vDir);
	return LTTRUE;
}

// Clamps pvPos back through the one-way edges of its volume, at most ten
// times; the volume, or -1.
int DH_ClampToVolume(LTVector* pvPos)
{
	int nVolume = g_pDHAINodeMgr->FindNearestNode(pvPos);
	if (nVolume != -1)
	{
		DHAIVolume* pVolume = g_pDHAINodeMgr->GetVolume(nVolume);
		int nEdge = pVolume->FindEdge(pvPos);
		if (nEdge != -1 && (pVolume->GetEdge(nEdge)->m_dwFlags & 2))
		{
			int nGuard = 0;
			while (nEdge != -1)
			{
				if (++nGuard > 10)
				{
					nVolume = -1;
					break;
				}

				DHAIEdge* pEdge = pVolume->GetEdge(nEdge);
				pEdge->m_Poly.Clamp(pvPos, pvPos, 1.0f);
				nEdge = pVolume->FindEdge(pvPos);
			}
		}
	}

	return nVolume;
}
