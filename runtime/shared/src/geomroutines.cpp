//------------------------------------------------------------------
//
//	FILE	  : GeomRoutines.cpp
//
//	PURPOSE	  : Implementation for non-inlined GeomRoutines functions.
//
//	CREATED	  : 1st May 1996
//
//	COPYRIGHT : Microsoft 1996 All Rights Reserved
//
//------------------------------------------------------------------

#include "bdefs.h"
#include "geomroutines.h"
#include "ltsysoptim.h"
#include "era_vars.h"

// LT2_5RotationX87: SetupEuler, SetupRot, MatrixToRotation and RotateAroundAxis in Die Hard's order of operations
int32 g_bLT2_5RotationX87 = 0;
// LT2_5LoadPrecision: Die Hard's server rotations at 53 bits from a world's load until its first rendered frame
int32 g_bLT2_5LoadPrecision = 0;
// Whether Die Hard would be at 53 bits now: set by the server when a world starts loading, cleared by the client's next flip
int32 g_nLT2_5Fpu53 = 0;
// Nonzero while server code runs, because only Die Hard's server converts at 53 bits
int32 g_nLT2_5InServer = 0;
// LT2_5NodeEval: a model's node transforms as Die Hard's server evaluates them
int32 g_bLT2_5NodeEval = 0;
// LT2_5SlerpExe: quat_SlerpLT2_5 in the form Die Hard's executable has, which single player runs
int32 g_bLT2_5SlerpExe = 0;


// LT1Rotation: angles, axes and quaternions are turned into each other in LT1's order of arithmetic, which changes the last
// bits of a rotation. The templates take the width VC6's compiler kept a value in, float for most of a program and double
// where the x87 unit was set to 53 bits. Set on both client and server
int32 g_bLT1Rotation = 0;

static inline bool LT1Rotation53()
{
	return g_nLT2_5Fpu53 && g_nLT2_5InServer;
}

template<class T> static void ScaleTo1(LTVector *v, T fSquares)
{
	const T inv = (T)1 / (T)sqrt((double)fSquares);
	v->x = (float)(v->x * inv);
	v->y = (float)(v->y * inv);
	v->z = (float)(v->z * inv);
}

template<class T> static void GetPerpendicularVectorLT1(const LTVector *v, const LTVector *pRef, LTVector *p)
{
	const T vx = v->x, vy = v->y, vz = v->z;
	*p = *pRef;
	T dot = (vx * p->x + vy * p->y) + vz * p->z;
	if (dot > 0.99f || dot < -0.99f)
	{
		p->x += 5.0f;
		p->y += 5.0f;
		T z = (T)p->z + 5.0f;
		p->z = (float)z;
		ScaleTo1<T>(p, (z * z + (T)p->y * p->y) + (T)p->x * p->x);
		dot = (vy * p->y + vz * p->z) + vx * p->x;
		if (dot > 0.99f || dot < -0.99f)
		{
			const T x = (T)p->x + 5.0f, y = (T)p->y - 2.0f;
			z = (T)p->z - 5.0f;
			p->x = (float)x;
			p->y = (float)y;
			p->z = (float)z;
			ScaleTo1<T>(p, (y * y + x * x) + z * z);
		}
	}
	const T t = -((vx * p->x + vz * p->z) + vy * p->y);
	const T x = (T)(float)(vx * t) + p->x, y = (T)(float)(vy * t) + p->y, z = (T)(float)(vz * t) + p->z;
	p->x = (float)x;
	p->y = (float)y;
	p->z = (float)z;
	ScaleTo1<T>(p, (z * z + y * y) + x * x);
}

template<class T> static void BuildFrameOfReferenceLT1(const LTVector *pVec, const LTVector *pUpRef, LTVector *pRight, LTVector *pUp, LTVector *pForward)
{
	LTVector ref(0.0f, 1.0f, 0.0f);
	const LTVector v = *pVec;
	*pForward = v;
	ScaleTo1<T>(pForward, ((T)v.x * v.x + (T)v.y * v.y) + (T)v.z * v.z);
	if (pUpRef)
	{
		ref = *pUpRef;
		ScaleTo1<T>(&ref, ((T)ref.x * ref.x + (T)ref.y * ref.y) + (T)ref.z * ref.z);
	}
	GetPerpendicularVectorLT1<T>(pForward, &ref, pUp);
	pRight->x = (float)((T)pUp->y * pForward->z - (T)pUp->z * pForward->y);
	pRight->y = (float)((T)pUp->z * pForward->x - (T)pForward->z * pUp->x);
	pRight->z = (float)((T)pUp->x * pForward->y - (T)pUp->y * pForward->x);
}

// LT1_5AxisRotation: KISS keeps other values in floats
template<class T> static void GetPerpendicularVectorLT1_5(const LTVector *v, const LTVector *pRef, LTVector *p)
{
	const T vx = v->x, vy = v->y, vz = v->z;
	*p = *pRef;
	T dot = (vx * p->x + vy * p->y) + vz * p->z;
	if (dot > 0.99f || dot < -0.99f)
	{
		T x = (T)p->x + 5.0f, z = (T)p->z + 5.0f;
		p->y += 5.0f;
		p->z = (float)z;
		float inv = (float)((T)1 / (T)sqrt((double)((z * z + (T)p->y * p->y) + x * x)));
		x *= inv;
		p->x = (float)x;
		p->y *= inv;
		p->z *= inv;
		dot = (vy * p->y + vz * p->z) + x * vx;
		if (dot > 0.99f || dot < -0.99f)
		{
			x += 5.0f;
			p->y -= 2.0f;
			z = (T)p->z - 5.0f;
			p->z = (float)z;
			inv = (float)((T)1 / (T)sqrt((double)(((T)p->y * p->y + x * x) + z * z)));
			p->x = (float)(x * inv);
			p->y *= inv;
			p->z *= inv;
		}
	}
	const T t = -((vx * p->x + vz * p->z) + vy * p->y);
	const T z = t * vz + p->z;
	p->x = (float)((T)(float)(t * vx) + p->x);
	p->y = (float)((T)(float)(t * vy) + p->y);
	p->z = (float)z;
	ScaleTo1<T>(p, (z * z + (T)p->y * p->y) + (T)p->x * p->x);
}

template<class T> static void BuildFrameOfReferenceLT1_5(const LTVector *pVec, const LTVector *pUpRef, LTVector *pRight, LTVector *pUp, LTVector *pForward)
{
	LTVector ref(0.0f, 1.0f, 0.0f);
	const LTVector v = *pVec;
	*pForward = v;
	ScaleTo1<T>(pForward, ((T)v.x * v.x + (T)v.y * v.y) + (T)v.z * v.z);
	if (pUpRef)
	{
		ref = *pUpRef;
		const T inv = (T)1 / (T)sqrt((double)(((T)ref.z * ref.z + (T)ref.y * ref.y) + (T)ref.x * ref.x));
		ref.x = (float)(ref.x * inv);
		ref.y *= (float)inv;
		ref.z *= (float)inv;
	}
	GetPerpendicularVectorLT1_5<T>(pForward, &ref, pUp);
	pRight->x = (float)((T)pUp->y * pForward->z - (T)pUp->z * pForward->y);
	pRight->y = (float)((T)pUp->z * pForward->x - (T)pForward->z * pUp->x);
	pRight->z = (float)((T)pUp->x * pForward->y - (T)pUp->y * pForward->x);
}

void gr_GetPerpendicularVector(LTVector *pVec, LTVector *pRef, LTVector *pPerp)
{
	float dot, t;
	LTVector temp, tempRef;

	if(!pRef)
	{
		tempRef.Init(0, 1, 0);
		pRef = &tempRef;
	}

	if (g_bLT1_5AxisRotation)
	{
		if (LT1Rotation53())
			GetPerpendicularVectorLT1_5<double>(pVec, pRef, pPerp);
		else
			GetPerpendicularVectorLT1_5<float>(pVec, pRef, pPerp);
		return;
	}
	if (g_bLT1Rotation)
	{
		if (LT1Rotation53())
			GetPerpendicularVectorLT1<double>(pVec, pRef, pPerp);
		else
			GetPerpendicularVectorLT1<float>(pVec, pRef, pPerp);
		return;
	}

	*pPerp = *pRef;

	// Are pRef and pVec the same?  If not, we can exit.
	dot = pVec->Dot(*pPerp);
	if(dot > 0.99f || dot < -0.99f)
	{
		// Try to modify it as little as possible.
		pPerp->z += 5.0f;
		pPerp->Norm();
		dot = VEC_DOT(*pVec, *pPerp);
		if(dot > 0.99f || dot < -0.99f)
		{
			pPerp->x += 5.0f;
			pPerp->y += 5.0f;
			pPerp->Norm();

			dot = pVec->Dot(*pPerp);
			if(dot > 0.99f || dot < -0.99f)
			{
				pPerp->x += 5.0f;
				pPerp->y -= 2.0f;
				pPerp->z -= 5.0f;
				pPerp->Norm();
			}
		}
	}
	
	// Make pVec and pPerp linear independent.
	t = -pVec->Dot(*pPerp);
	temp = *pVec * t;
	*pPerp += temp;
	pPerp->Norm();
}


void gr_BuildFrameOfReference(LTVector *pVec, LTVector *pUpRef, LTVector *pRight, LTVector *pUp, LTVector *pForward)
{
	LTVector tempRef;

	if (g_bLT1_5AxisRotation)
	{
		if (LT1Rotation53())
			BuildFrameOfReferenceLT1_5<double>(pVec, pUpRef, pRight, pUp, pForward);
		else
			BuildFrameOfReferenceLT1_5<float>(pVec, pUpRef, pRight, pUp, pForward);
		return;
	}
	if (g_bLT1Rotation)
	{
		if (LT1Rotation53())
			BuildFrameOfReferenceLT1<double>(pVec, pUpRef, pRight, pUp, pForward);
		else
			BuildFrameOfReferenceLT1<float>(pVec, pUpRef, pRight, pUp, pForward);
		return;
	}

	*pForward = *pVec;
	pForward->Norm();

	// Treat the vector as the forward vector and come up with 2 other vectors.
	if(pUpRef)
	{
		tempRef = *pUpRef;
		tempRef.Norm();
		gr_GetPerpendicularVector(pForward, &tempRef, pUp);
	}
	else
	{
		gr_GetPerpendicularVector(pForward, LTNULL, pUp);
	}

	// Create the right vector.	
	*pRight = pForward->Cross(*pUp);
}


template<class T> static void SetupMatrixEulerLT1(const LTVector &v, float mat[4][4])
{
	const T yc = (float)cos((double)v.y), ys = (float)sin((double)v.y);
	const T pc = (float)cos((double)v.x), ps = (float)sin((double)v.x);
	const T rc = (float)cos((double)v.z);
	const double rs = sin((double)v.z);
	const T rsps = (T)(rs * ps), rcps = rc * ps;
	const T rcpsF = (float)rcps;
	mat[0][0] = (float)(rsps * ys + rc * yc);
	mat[0][1] = (float)(rcps * ys - (T)(rs * yc));
	mat[0][2] = (float)(pc * ys);
	mat[1][0] = (float)(rs * pc);
	mat[1][1] = (float)(rc * pc);
	mat[1][2] = (float)-ps;
	mat[2][0] = (float)(rsps * yc - rc * ys);
	mat[2][1] = (float)(rcpsF * yc + (T)(rs * ys));
	mat[2][2] = (float)(pc * yc);
	mat[0][3] = mat[1][3] = mat[2][3] = 0.0f;
	mat[3][0] = mat[3][1] = mat[3][2] = 0.0f;
	mat[3][3] = 1.0f;
}

template<class T> static void SetupMatrixEulerLT1_5(const LTVector &v, float mat[4][4])
{
	const double yc = cos((double)v.y), ys = sin((double)v.y), ps = sin((double)v.x), rs = sin((double)v.z);
	const float pc = (float)cos((double)v.x), rc = (float)cos((double)v.z), rsF = (float)rs;
	const T rsps = (T)(rs * ps), rcps = (T)(rc * ps);
	mat[0][0] = (float)((T)(rsps * ys) + (T)(rc * yc));
	mat[0][1] = (float)((T)(rcps * ys) - (T)(rsF * yc));
	mat[0][2] = (float)(pc * ys);
	mat[1][0] = (float)((T)rsF * pc);
	mat[1][1] = (float)((T)rc * pc);
	mat[1][2] = (float)-ps;
	mat[2][0] = (float)((T)((float)rsps * yc) - (T)(rc * ys));
	mat[2][1] = (float)((T)((float)rcps * yc) + (T)(rsF * ys));
	mat[2][2] = (float)(pc * yc);
	mat[0][3] = mat[1][3] = mat[2][3] = 0.0f;
	mat[3][0] = mat[3][1] = mat[3][2] = 0.0f;
	mat[3][3] = 1.0f;
}

void gr_SetupMatrixEuler(const LTVector vAngles, float mat[4][4])
{
	/*	
	CMatrix		yawMat( yaw_cos,	0.0f,	yaw_sin,	0.0f,
						0.0f,		1.0f,	0.0f,		0.0f,
						-yaw_sin,	0.0f,	yaw_cos,	0.0f,
						0.0f,		0.0f,	0.0f,		1.0f );

	CMatrix		pitchMat(	1.0f,	0.0f,		0.0f,		0.0f,
							0.0f,	pitch_cos,	-pitch_sin,	0.0f,
							0.0f,	pitch_sin,	pitch_cos,	0.0f,
							0.0f,	0.0f,		0.0f,		1.0f );

	CMatrix		rollMat(	roll_cos,	-roll_sin,	0.0f,	0.0f,
							roll_sin,	roll_cos,	0.0f,	0.0f,
							0.0f,		0.0f,		1.0f,	0.0f,
							0.0f,		0.0f,		0.0f,	1.0f );

	CMatrix fullMat = yawMat * pitchMat * rollMat;
	*/	


	if (g_bLT2_5RotationX87)
	{
		// Die Hard's: the sines and cosines stay wide, and only cos(pitch) and sin(roll) round to floats.
		// Every product and sum rounds to a float.
		const double yc = cos((double)vAngles.y), ys = sin((double)vAngles.y);
		const double pc = cos((double)vAngles.x), ps = sin((double)vAngles.x);
		const double rc = cos((double)vAngles.z), rs = sin((double)vAngles.z);
		const float pcF = (float)pc, rsF = (float)rs;
		const float rsps = (float)(rs * ps);
		const float rcps = (float)(rc * ps);
		mat[0][0] = (float)(rc * yc) + (float)(rsps * ys);
		mat[0][1] = (float)(rcps * ys) - (float)(rsF * yc);
		mat[0][2] = (float)(pc * ys);
		mat[0][3] = 0.0f;
		mat[1][0] = (float)(rsF * pc);
		mat[1][1] = (float)(rc * pc);
		mat[1][2] = (float)(-ps);
		mat[1][3] = 0.0f;
		mat[2][0] = (float)(rsps * yc) - (float)(rc * ys);
		mat[2][1] = (float)(rcps * yc) + (float)(rsF * ys);
		mat[2][2] = (float)(pcF * yc);
		mat[2][3] = 0.0f;
		mat[3][0] = mat[3][1] = mat[3][2] = 0.0f;
		mat[3][3] = 1.0f;
		return;
	}

	if (g_bLT1_5AxisRotation)
	{
		if (LT1Rotation53())
			SetupMatrixEulerLT1_5<double>(vAngles, mat);
		else
			SetupMatrixEulerLT1_5<float>(vAngles, mat);
		return;
	}
	if (g_bLT1Rotation)
	{
		if (LT1Rotation53())
			SetupMatrixEulerLT1<double>(vAngles, mat);
		else
			SetupMatrixEulerLT1<float>(vAngles, mat);
		return;
	}

	float yc = ltcosf(vAngles.y), ys = ltsinf(vAngles.y);
	float pc = ltcosf(vAngles.x), ps = ltsinf(vAngles.x);
	float rc = ltcosf(vAngles.z), rs = ltsinf(vAngles.z);

	mat[0][0] = rc*yc + rs*ps*ys;
	mat[0][1] = -rs*yc + rc*ps*ys;
	mat[0][2] = pc*ys;
	mat[0][3] = 0.0f;
	
	mat[1][0] = rs*pc;
	mat[1][1] = rc*pc;
	mat[1][2] = -ps;
	mat[1][3] = 0.0f;

	mat[2][0] = -rc*ys + rs*ps*yc;
	mat[2][1] = rs*ys + rc*ps*yc;
	mat[2][2] = pc*yc;
	mat[2][3] = 0.0f;

	mat[3][0] = mat[3][1] = mat[3][2] = 0.0f;
	mat[3][3] = 1.0f;
}


void gr_SetupMatrixEuler(float mat[4][4], float pitch, float yaw, float roll)
{
	gr_SetupMatrixEuler(LTVector(pitch, yaw, roll), mat);
}


void RotationToMatrix(LTRotation *pRot, LTMatrix *pMatrix)
{
	quat_ConvertToMatrix((float*)pRot, pMatrix->m);
}


// Die Hard's quat_ConvertFromMatrix, which takes its other branch when trace + 1 < 1e-5. LT1's is the same
template<class T> static void ConvertFromMatrixLT2_5(float *pQuat, const float mat[4][4])
{
	static const int qnext[3] = { 1, 2, 0 };
	T diag = (((T)mat[1][1] + mat[0][0]) + mat[2][2]) + 1.0f;
	if (diag < 1e-5f)
	{
		int i = 0;
		if (mat[1][1] > mat[0][0])
			i = 1;
		if (mat[2][2] > mat[i][i])
			i = 2;
		int j = qnext[i];
		int k = qnext[j];
		T s = (T)sqrt((double)((T)mat[i][i] - ((T)mat[j][j] + mat[k][k]) + 1.0f));
		pQuat[i] = (float)(s * 0.5f);
		s = 0.5f / s;
		pQuat[3] = (float)(((T)mat[k][j] - mat[j][k]) * s);
		pQuat[j] = (float)(((T)mat[j][i] + mat[i][j]) * s);
		pQuat[k] = (float)(((T)mat[k][i] + mat[i][k]) * s);
		return;
	}
	T s = (T)sqrt((double)diag);
	pQuat[3] = (float)(s * 0.5f);
	s = 0.5f / s;
	pQuat[0] = (float)(((T)mat[2][1] - mat[1][2]) * s);
	pQuat[1] = (float)(((T)mat[0][2] - mat[2][0]) * s);
	pQuat[2] = (float)(((T)mat[1][0] - mat[0][1]) * s);
}

// Die Hard's SetupEuler at 53 bits, which its server runs from a world's load until the first rendered frame.
// Only the stores round: the matrix entries, the three temporaries it reloads and the quaternion
void gr_EulerToRotationLT2_5Load(const LTVector &vAngles, LTRotation *pRot)
{
	const double yc = cos((double)vAngles.y), ys = sin((double)vAngles.y);
	const double pc = cos((double)vAngles.x), ps = sin((double)vAngles.x);
	const double rc = cos((double)vAngles.z), rs = sin((double)vAngles.z);
	const double PC = (float)pc, RS = (float)rs;
	const double A = rs * ps;
	const double B = rc * ps;
	const double BF = (float)B;
	float m[4][4];
	m[0][0] = (float)(rc * yc + A * ys);
	m[0][1] = (float)(B * ys - RS * yc);
	m[0][2] = (float)(pc * ys);
	m[1][0] = (float)(RS * pc);
	m[1][1] = (float)(rc * pc);
	m[1][2] = (float)(-ps);
	m[2][0] = (float)(A * yc - rc * ys);
	m[2][1] = (float)(BF * yc + RS * ys);
	m[2][2] = (float)(PC * yc);
	m[0][3] = m[1][3] = m[2][3] = 0.0f;
	m[3][0] = m[3][1] = m[3][2] = 0.0f;
	m[3][3] = 1.0f;

	float *q = (float*)pRot;
	const double diag = (((double)m[1][1] + m[0][0]) + m[2][2]) + 1.0;
	if (diag < (double)1e-5f)
	{
		static const int qnext[3] = { 1, 2, 0 };
		int i = 0;
		if (m[1][1] > m[0][0])
			i = 1;
		if (m[2][2] > m[i][i])
			i = 2;
		const int j = qnext[i];
		const int k = qnext[j];
		const double s = sqrt((double)m[i][i] - ((double)m[k][k] + m[j][j]) + 1.0);
		q[i] = (float)(0.5 * s);
		const double t = 0.5 / s;
		q[3] = (float)(((double)m[k][j] - m[j][k]) * t);
		q[j] = (float)(((double)m[j][i] + m[i][j]) * t);
		q[k] = (float)(((double)m[k][i] + m[i][k]) * t);
		return;
	}
	const double s = sqrt(diag);
	q[3] = (float)(0.5 * s);
	const double t = 0.5 / s;
	q[0] = (float)(((double)m[2][1] - m[1][2]) * t);
	q[1] = (float)(((double)m[0][2] - m[2][0]) * t);
	q[2] = (float)(((double)m[1][0] - m[0][1]) * t);
}

// Die Hard's SetupRot: sin rounds to a float and cos stays wide, so 1 - c and the diagonal use the unrounded cosine
static void SetupRotLT2_5(LTMatrix *pMat, const LTVector &u, float a)
{
	const float s = (float)sin((double)a);
	const double c = cos((double)a);
	const float t = (float)(1.0 - c);
	const float tx = t * u.x, ty = t * u.y;
	const float sx = s * u.x, sy = s * u.y, sz = s * u.z;
	float (*m)[4] = pMat->m;
	m[0][0] = (float)((double)(tx * u.x) + c);
	m[1][0] = tx * u.y + sz;
	m[2][0] = tx * u.z - sy;
	m[0][1] = tx * u.y - sz;
	m[1][1] = (float)((double)(ty * u.y) + c);
	m[2][1] = sx + ty * u.z;
	m[0][2] = tx * u.z + sy;
	m[1][2] = ty * u.z - sx;
	m[2][2] = (float)((double)((t * u.z) * u.z) + c);
	m[3][0] = 0.0f; m[3][1] = 0.0f; m[3][2] = 0.0f;
	m[0][3] = 0.0f; m[1][3] = 0.0f; m[2][3] = 0.0f;
	m[3][3] = 1.0f;
}

// Die Hard's MatMul, which RotateAroundAxis calls: each entry's four products summed in Die Hard's order.
// The order differs from entry to entry, and at 24 bits a different order is a different float
void MatMulLT2_5(LTMatrix *pOut, const LTMatrix *pA, const LTMatrix *pB)
{
	const float (*a)[4] = pA->m;
	const float (*b)[4] = pB->m;
	float o[4][4];
	o[0][0] = ((b[2][0]*a[0][2] + a[0][1]*b[1][0]) + a[0][0]*b[0][0]) + a[0][3]*b[3][0];
	o[1][0] = ((b[2][0]*a[1][2] + a[1][1]*b[1][0]) + a[1][3]*b[3][0]) + b[0][0]*a[1][0];
	o[2][0] = ((a[2][3]*b[3][0] + a[2][0]*b[0][0]) + a[2][2]*b[2][0]) + a[2][1]*b[1][0];
	o[3][0] = ((b[2][0]*a[3][2] + a[3][0]*b[0][0]) + a[3][1]*b[1][0]) + a[3][3]*b[3][0];
	for (int c = 1; c < 4; c++)
	{
		o[0][c] = ((b[3][c]*a[0][3] + a[0][1]*b[1][c]) + b[2][c]*a[0][2]) + b[0][c]*a[0][0];
		o[1][c] = ((a[1][1]*b[1][c] + b[0][c]*a[1][0]) + a[1][3]*b[3][c]) + a[1][2]*b[2][c];
		o[2][c] = ((b[1][c]*a[2][1] + a[2][3]*b[3][c]) + a[2][2]*b[2][c]) + b[0][c]*a[2][0];
		o[3][c] = ((b[0][c]*a[3][0] + b[3][c]*a[3][3]) + b[2][c]*a[3][2]) + b[1][c]*a[3][1];
	}
	memcpy(pOut->m, o, sizeof(o));
}

// LT1's quat_ConvertToMatrix, SetupRot and MatMul, which its RotateAroundAxis calls
template<class T> static void ConvertToMatrixLT1(const float *q, float m[4][4])
{
	const T s = (T)2 / ((((T)q[0] * q[0] + (T)q[1] * q[1]) + (T)q[2] * q[2]) + (T)q[3] * q[3]);
	const float xs = (float)(q[0] * s), ys = (float)(q[1] * s);
	const T zs = q[2] * s, zz = zs * q[2];
	const T wx = (float)((T)xs * q[3]), wy = (float)((T)ys * q[3]), wz = (float)(zs * q[3]);
	const T xx = (float)((T)xs * q[0]), xy = (float)((T)ys * q[0]), xz = (float)(zs * q[0]);
	const T yy = (float)((T)ys * q[1]), yz = (float)(zs * q[1]);
	m[0][0] = (float)((T)1 - (zz + yy));
	m[0][1] = (float)(xy - wz);
	m[0][2] = (float)(xz + wy);
	m[1][0] = (float)(xy + wz);
	m[1][1] = (float)((T)1 - (zz + xx));
	m[1][2] = (float)(yz - wx);
	m[2][0] = (float)(xz - wy);
	m[2][1] = (float)(yz + wx);
	m[2][2] = (float)((T)1 - (yy + xx));
	m[0][3] = m[1][3] = m[2][3] = m[3][0] = m[3][1] = m[3][2] = 0.0f;
	m[3][3] = 1.0f;
}

template<class T> static void SetupRotLT1(const LTVector &u, float a, float m[4][4])
{
	const float s = (float)sin((double)a);
	const double c = cos((double)a);
	const T t = (T)(1.0 - c);
	const T tx = u.x * t, ty = (float)(u.y * t);
	const T sx = (float)((T)u.x * s), sy = (float)((T)u.y * s), sz = (T)u.z * s;
	const T txy = u.y * tx, txz = tx * u.z, tyz = u.z * ty;
	m[0][0] = (float)((double)(T)(u.x * tx) + c);
	m[1][0] = (float)(txy + sz);
	m[2][0] = (float)(txz - sy);
	m[0][1] = (float)((T)(float)txy - (T)(float)sz);
	m[1][1] = (float)((double)(T)(u.y * ty) + c);
	m[2][1] = (float)(tyz + sx);
	m[0][2] = (float)(txz + sy);
	m[1][2] = (float)((T)(float)tyz - sx);
	m[2][2] = (float)((double)(T)((T)(u.z * t) * u.z) + c);
	m[0][3] = m[1][3] = m[2][3] = m[3][0] = m[3][1] = m[3][2] = 0.0f;
	m[3][3] = 1.0f;
}

template<class T> static void SetupRotLT1_5(const LTVector &u, float a, float m[4][4])
{
	const double s = sin((double)a);
	const T c = (float)cos((double)a);
	const T t = (float)((T)1 - c);
	const T tx = (float)(u.x * t), ty = (float)(u.y * t);
	const T sx = (float)(u.x * s), sy = (float)(u.y * s), sz = (T)(s * u.z);
	const T txy = u.y * tx, txz = u.z * tx, tyz = u.z * ty;
	m[0][0] = (float)((T)(u.x * tx) + c);
	m[1][0] = (float)(txy + sz);
	m[2][0] = (float)(txz - sy);
	m[0][1] = (float)(txy - sz);
	m[1][1] = (float)((T)(u.y * ty) + c);
	m[2][1] = (float)(tyz + sx);
	m[0][2] = (float)((T)(float)txz + sy);
	m[1][2] = (float)(tyz - sx);
	m[2][2] = (float)((T)((T)(u.z * t) * u.z) + c);
	m[0][3] = m[1][3] = m[2][3] = m[3][0] = m[3][1] = m[3][2] = 0.0f;
	m[3][3] = 1.0f;
}

template<class T> static void MatMulLT1(LTMatrix *pOut, const LTMatrix *pA, const LTMatrix *pB)
{
	const float (*a)[4] = pA->m;
	const float (*b)[4] = pB->m;
	float o[4][4];
	o[0][0] = (float)((((T)b[2][0]*a[0][2] + (T)b[1][0]*a[0][1]) + (T)b[0][0]*a[0][0]) + (T)a[0][3]*b[3][0]);
	o[0][1] = (float)((((T)b[1][1]*a[0][1] + (T)b[2][1]*a[0][2]) + (T)a[0][0]*b[0][1]) + (T)b[3][1]*a[0][3]);
	o[0][2] = (float)((((T)b[2][2]*a[0][2] + (T)b[0][2]*a[0][0]) + (T)b[3][2]*a[0][3]) + (T)b[1][2]*a[0][1]);
	o[0][3] = (float)((((T)b[0][3]*a[0][0] + (T)a[0][3]*b[3][3]) + (T)b[1][3]*a[0][1]) + (T)b[2][3]*a[0][2]);
	for (int i = 1; i < 4; i++)
	{
		o[i][0] = (float)((((T)b[1][0]*a[i][1] + (T)a[i][0]*b[0][0]) + (T)a[i][3]*b[3][0]) + (T)b[2][0]*a[i][2]);
		o[i][1] = (float)((((T)b[1][1]*a[i][1] + (T)a[i][0]*b[0][1]) + (T)b[3][1]*a[i][3]) + (T)b[2][1]*a[i][2]);
		o[i][2] = (float)((((T)a[i][1]*b[1][2] + (T)b[3][2]*a[i][3]) + (T)b[2][2]*a[i][2]) + (T)a[i][0]*b[0][2]);
		o[i][3] = (float)((((T)a[i][0]*b[0][3] + (T)a[i][3]*b[3][3]) + (T)a[i][2]*b[2][3]) + (T)a[i][1]*b[1][3]);
	}
	memcpy(pOut->m, o, sizeof(o));
}

template<class T> static void RotateAroundAxisLT1(LTRotation *pRot, const LTVector &vAxis, float fAngle)
{
	LTMatrix mat, rot, out;
	ConvertToMatrixLT1<T>((const float*)pRot, mat.m);
	if (g_bLT1_5AxisRotation)
		SetupRotLT1_5<T>(vAxis, fAngle, rot.m);
	else
		SetupRotLT1<T>(vAxis, fAngle, rot.m);
	MatMulLT1<T>(&out, &rot, &mat);
	ConvertFromMatrixLT2_5<T>((float*)pRot, out.m);
}

void gr_RotateAroundAxisLT1(LTRotation *pRot, const LTVector &vAxis, float fAngle)
{
	if (LT1Rotation53())
		RotateAroundAxisLT1<double>(pRot, vAxis, fAngle);
	else
		RotateAroundAxisLT1<float>(pRot, vAxis, fAngle);
}

// Die Hard's quat_Slerp at 24 bits: the cosine summed w, z, y, x, and the linear case below 1e-5.
// Omega rounds to a float for the two sines, and each weight is a sine divided by sin(omega).
// The library's acos and sin run wider than the precision control, which double stands in for
void quat_SlerpLT2_5(float *pDest, const float *pQ1, const float *pQ2, float t)
{
	float cosom = ((pQ1[3] * pQ2[3] + pQ1[2] * pQ2[2]) + pQ1[1] * pQ2[1]) + pQ1[0] * pQ2[0];
	float rot1q[4];
	int i;
	if (cosom < 0.0f)
	{
		cosom = -cosom;
		for (i = 0; i < 4; i++)
			rot1q[i] = -pQ2[i];
	}
	else
	{
		for (i = 0; i < 4; i++)
			rot1q[i] = pQ2[i];
	}

	float s0, s1;
	const float d = 1.0f - cosom;
	if ((double)d > 9.999999747378752e-06)
	{
		const double omega = acos((double)cosom);
		const float omegaF = (float)omega;
		if (g_bLT2_5SlerpExe)
		{
			// The executable's form: a float 1 / sin(omega) multiplies both sines,
			// and the first angle is (1 - t) times the unrounded omega
			const float inv = (float)(1.0 / sin(omega));
			s0 = (float)sin((double)(float)((double)(1.0f - t) * omega)) * inv;
			s1 = (float)sin((double)(omegaF * t)) * inv;
		}
		else
		{
			const float sinom = (float)sin(omega);
			s0 = (float)(sin((double)((1.0f - t) * omegaF)) / (double)sinom);
			s1 = (float)(sin((double)(omegaF * t)) / (double)sinom);
		}
	}
	else
	{
		s0 = 1.0f - t;
		s1 = t;
	}

	for (i = 0; i < 4; i++)
		pDest[i] = s0 * pQ1[i] + s1 * rot1q[i];
}

// KISS's quat_ConvertToMatrix and quat_ConvertFromMatrix, for its model nodes and LT1_5AxisRotation
void quat_ConvertToMatrixLT1_5(const float *q, float m[4][4])
{
	const float s = 2.0f / (((q[1] * q[1] + q[2] * q[2]) + q[3] * q[3]) + q[0] * q[0]);
	const float xs = q[0] * s, ys = q[1] * s, zs = q[2] * s;
	const float wx = xs * q[3], wy = ys * q[3], wz = zs * q[3];
	const float xx = xs * q[0], xy = ys * q[0], xz = zs * q[0];
	const float yy = ys * q[1], yz = zs * q[1], zz = zs * q[2];
	m[0][0] = 1.0f - (zz + yy);
	m[0][1] = xy - wz;
	m[0][2] = xz + wy;
	m[1][0] = xy + wz;
	m[1][1] = 1.0f - (zz + xx);
	m[1][2] = yz - wx;
	m[2][0] = xz - wy;
	m[2][1] = yz + wx;
	m[2][2] = 1.0f - (yy + xx);
	m[0][3] = m[1][3] = m[2][3] = m[3][0] = m[3][1] = m[3][2] = 0.0f;
	m[3][3] = 1.0f;
}

template<class T> static void ConvertFromMatrixLT1_5(float *q, const float m[4][4])
{
	static const int qnext[3] = { 1, 2, 0 };
	const T diag = (((T)m[1][1] + m[2][2]) + m[0][0]) + 1.0f;
	if (diag < 0.00001f)
	{
		int i = m[1][1] > m[0][0] ? 1 : 0;
		if (m[2][2] > m[i][i])
			i = 2;
		const int j = qnext[i], k = qnext[j];
		const T r = (T)sqrt((double)(((T)m[i][i] - ((T)m[k][k] + m[j][j])) + 1.0f));
		q[i] = (float)(r * 0.5f);
		const T t = 0.5f / r;
		q[3] = (float)(((T)m[k][j] - m[j][k]) * t);
		q[j] = (float)(((T)m[j][i] + m[i][j]) * t);
		q[k] = (float)(((T)m[k][i] + m[i][k]) * t);
		return;
	}
	const T r = (T)sqrt((double)diag);
	q[3] = (float)(r * 0.5f);
	const T t = 0.5f / r;
	q[0] = (float)(((T)m[2][1] - m[1][2]) * t);
	q[1] = (float)(((T)m[0][2] - m[2][0]) * t);
	q[2] = (float)(((T)m[1][0] - m[0][1]) * t);
}

void quat_ConvertFromMatrixLT1_5(float *q, const float m[4][4])
{
	if (LT1Rotation53())
		ConvertFromMatrixLT1_5<double>(q, m);
	else
		ConvertFromMatrixLT1_5<float>(q, m);
}

void MatrixToRotation(LTMatrix *pMatrix, LTRotation *pRot)
{
	if (g_bLT1Rotation && LT1Rotation53())
		ConvertFromMatrixLT2_5<double>((float*)pRot, pMatrix->m);
	else if (g_bLT2_5RotationX87 || g_bLT1Rotation)
		ConvertFromMatrixLT2_5<float>((float*)pRot, pMatrix->m);
	else
		quat_ConvertFromMatrix((float*)pRot, pMatrix->m);
}


// Die Hard's quat_GetVectors at 53 bits.
// The squares in s = 2 / |q|^2 are summed unrounded, so a unit quaternion gives s = 2 exactly
void gr_GetRotationVectorsLT2_5Load(const LTRotation *pRot, LTVector *pRight, LTVector *pUp, LTVector *pForward)
{
	const float *q = (const float*)pRot;
	const float s = (float)(2.0 / ((((double)q[0] * q[0] + (double)q[1] * q[1]) + (double)q[2] * q[2]) + (double)q[3] * q[3]));
	const float xs = q[0] * s, ys = q[1] * s, zs = q[2] * s;
	const float wx = q[3] * xs, wy = q[3] * ys, wz = q[3] * zs;
	const float xx = q[0] * xs, xy = q[0] * ys, xz = q[0] * zs;
	const float yy = q[1] * ys, yz = q[1] * zs, zz = q[2] * zs;
	pRight->x = (float)(1.0 - ((double)yy + zz));
	pRight->y = (float)((double)xy + wz);
	pRight->z = (float)((double)xz - wy);
	pUp->x = (float)((double)xy - wz);
	pUp->y = (float)(1.0 - ((double)xx + zz));
	pUp->z = (float)((double)yz + wx);
	pForward->x = (float)((double)xz + wy);
	pForward->y = (float)((double)yz - wx);
	pForward->z = (float)(1.0 - ((double)xx + yy));
}

void gr_GetRotationVectors(LTRotation *pRot, LTVector *pRight, LTVector *pUp, LTVector *pForward)
{
	if (g_bLT1Rotation && LT1Rotation53())
	{
		LTMatrix mat;
		ConvertToMatrixLT1<double>((const float*)pRot, mat.m);
		mat.GetBasisVectors(pRight, pUp, pForward);
	}
	else if (g_bLT2_5LoadPrecision && g_nLT2_5Fpu53 && g_nLT2_5InServer)
		gr_GetRotationVectorsLT2_5Load(pRot, pRight, pUp, pForward);
	else
		quat_GetVectors((float*)pRot, (float*)pRight, (float*)pUp, (float*)pForward);
}


// LT1's quat_Slerp
template<class T> static void SlerpLT1(float *pDest, const float *q1, const float *q2, float t)
{
	T c = (((T)q1[3] * q2[3] + (T)q1[2] * q2[2]) + (T)q1[1] * q2[1]) + (T)q1[0] * q2[0];
	const float fSign = c < 0 ? -1.0f : 1.0f;
	c *= fSign;
	float s0 = 1.0f - t;
	T s1 = t;
	if ((double)((T)1 - c) > 9.999999747378752e-06)
	{
		const T k = ((T)1 - c) * ((T)1 + c);
		const double omega = atan2((double)(T)sqrt((double)k), (double)c);
		const float omegaF = (float)omega, sinom = (float)sin(omega);
		s0 = (float)(sin((double)(((T)1 - t) * omegaF)) / sinom);
		s1 = (T)(sin((double)((T)omegaF * t)) / sinom);
	}
	for (int i = 0; i < 4; i++)
		pDest[i] = (float)((T)s0 * q1[i] + s1 * (fSign * q2[i]));
}

void quat_SlerpLT1_5(float *pDest, const float *pQ1, const float *pQ2, float t)
{
	SlerpLT1<float>(pDest, pQ1, pQ2, t);
}

void gr_InterpolateRotation(LTRotation *pDest, LTRotation *pRot1, LTRotation *pRot2, float t)
{
	if (g_bLT1Rotation)
	{
		float q[4];
		if (LT1Rotation53())
			SlerpLT1<double>(q, (const float*)pRot1, (const float*)pRot2, t);
		else
			SlerpLT1<float>(q, (const float*)pRot1, (const float*)pRot2, t);
		memcpy(pDest, q, sizeof(q));
		return;
	}
	quat_Slerp((float*)pDest, (float*)pRot1, (float*)pRot2, t);
}


void gr_EulerToRotation(const LTVector vAngles, LTRotation *pRot)
{
	const bool b53 = g_bLT2_5LoadPrecision && g_nLT2_5Fpu53 && g_nLT2_5InServer;
	if (b53)
	{
		gr_EulerToRotationLT2_5Load(vAngles, pRot);
	}
	else
	{
		LTMatrix mat;

		gr_SetupMatrixEuler(mat.m, VEC_EXPAND(vAngles));
		if (g_bLT1_5AxisRotation)
			quat_ConvertFromMatrixLT1_5((float*)pRot, mat.m);
		else
			MatrixToRotation(&mat, pRot);
	}
}


void gr_EulerToRotation(float pitch, float yaw, float roll, LTRotation *pRot)
{
	gr_EulerToRotation(LTVector(pitch, yaw, roll), pRot);
}


void gr_GetEulerVectors(
	const LTVector vAngles,
	LTVector &vRight,
	LTVector &vUp,
	LTVector &vForward)
{
	LTMatrix mTemp;

	gr_SetupMatrixEuler(vAngles, mTemp.m);
	mTemp.GetBasisVectors(&vRight, &vUp, &vForward);
}


void gr_SetupTransformation(LTVector *pPos, LTRotation *pQuat, LTVector *pScale, LTMatrix *pMat)
{
	if( pQuat )
	{
		quat_ConvertToMatrix((float*)pQuat, pMat->m);
	}
	else	
	{
		Mat_Identity( pMat );
	}

	if( pScale )
	{
		pMat->m[0][0] *= pScale->x;
		pMat->m[1][0] *= pScale->x;
		pMat->m[2][0] *= pScale->x;

		pMat->m[0][1] *= pScale->y;
		pMat->m[1][1] *= pScale->y;
		pMat->m[2][1] *= pScale->y;

		pMat->m[0][2] *= pScale->z;
		pMat->m[1][2] *= pScale->z;
		pMat->m[2][2] *= pScale->z;
	}

	if( pPos )
	{
		pMat->m[0][3] = pPos->x;
		pMat->m[1][3] = pPos->y;
		pMat->m[2][3] = pPos->z;
	}
}


void gr_SetupRotationAroundVector(LTMatrix *pMat, LTVector v, float angle)
{
	if (g_bLT2_5RotationX87)
		SetupRotLT2_5(pMat, v, angle);
	else
		pMat->SetupRot(v, angle);
}


void gr_SetupWMTransform(
	LTVector *pWorldTranslation,
	const LTVector *pPos,			// Position and rotation.
	LTRotation *pRot,
	LTMatrix *pOutForward,	// Output forward and backwards transforms.
	LTMatrix *pOutBack)
{
	LTVector pos;
	LTMatrix mBack, mForward, mRotation;


	pos = *pPos - *pWorldTranslation;

	// Setup the matrices we'll be using.
	mBack.Init(
		1.0f, 0.0f, 0.0f, -pWorldTranslation->x,
		0.0f, 1.0f, 0.0f, -pWorldTranslation->y,
		0.0f, 0.0f, 1.0f, -pWorldTranslation->z,
		0.0f, 0.0f, 0.0f, 1);

	mForward.Init(
		1.0f, 0.0f, 0.0f, pWorldTranslation->x + pos.x,
		0.0f, 1.0f, 0.0f, pWorldTranslation->y + pos.y,
		0.0f, 0.0f, 1.0f, pWorldTranslation->z + pos.z,
		0.0f, 0.0f, 0.0f, 1);

	RotationToMatrix(pRot, &mRotation);

	// Transform order = tBack, Rotate, tForward
	// So multiply matrices as tForward*Rotate*tBack
	*pOutForward = mForward * mRotation * mBack;
	*pOutBack = pOutForward->MakeInverseTransform();
}


LTBOOL gr_IntersectPlanes(
	LTPlane &plane0,
	LTPlane &plane1,
	LTPlane &plane2,
	LTVector &vOut)
{
	LTMatrix mPlanes;

	/*
		Math behind this:

		Plane equation is Ax + By + Cz - D = 0
		Standard matrix equation Ax = b.

		So stick the plane equations into the A matrix:

		A B C -D	(from plane 0)
		A B C -D	(from plane 1)
		A B C -D	(from plane 2)
		0 0 0  1

		then the b vector is:
		[0 0 0 1]

		and we're solving for the x vector so:
		~AAx = ~Ab
		x = ~Ab
	*/

	mPlanes.Init(
		plane0.m_Normal[0], plane0.m_Normal[1], plane0.m_Normal[2], -plane0.m_Dist,
		plane1.m_Normal[0], plane1.m_Normal[1], plane1.m_Normal[2], -plane1.m_Dist,
		plane2.m_Normal[0], plane2.m_Normal[1], plane2.m_Normal[2], -plane2.m_Dist,
		0.0f, 0.0f, 0.0f, 1.0f);

	// If we can't invert the matrix, then two or more planes are equal.
	if(!mPlanes.Inverse())
		return LTFALSE;

	// Since our b vector is all zeros, we don't need to do a full matrix multiply.
	// vOut = mPlaneNormal * vPlaneDist;
	vOut.Init(
		mPlanes.m[0][3],
		mPlanes.m[1][3],
		mPlanes.m[2][3]);

	vOut *= (1.0f / mPlanes.m[3][3]);
	return LTTRUE;
}


