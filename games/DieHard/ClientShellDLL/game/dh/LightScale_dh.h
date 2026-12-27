// Die Hard's light scale object, the class LightScale_dh.cpp implements

#ifndef __LIGHTSCALE_DH_H__
#define __LIGHTSCALE_DH_H__

#include "ltbasedefs.h"
#include "iltclient.h"
#include "iltmessage.h"

// The color applies only while m_bColor is set, and the scale always does: Apply hands color * scale,
// or the scale alone, to ILTClient::SetGlobalLightScale.
class CDHLightScale
{
public:
	CDHLightScale()
	{
		m_n0c = 0;
		m_vColor.x = 0.0f;
		m_vColor.y = 0.0f;
		m_vColor.z = 0.0f;
		m_vScale.x = 0.0f;
		m_vScale.y = 0.0f;
		m_vScale.z = 0.0f;
	}
	~CDHLightScale() { Term(); }
	void	Term();	// scale to 1, color off, apply
	LTBOOL	Init();	// scale to 1, color and darkness off
	void	SetColor(float fR, float fG, float fB, int n);	// sets the color and turns it on
	void	ClearLightScale(float fR, float fG, float fB, int n);	// turns the color off; NOLF's ClearLightScale in role
	void	Apply();
	void	Save(ILTMessage* pMsg, uint32 dwFlags);
	void	Load(ILTMessage* pMsg, uint32 dwFlags);
	int		IsDark();	// m_n20
	// The color alone, with the flag off
	void	SetScale(const LTVector & v) { SetColor(v.x, v.y, v.z, 0); }

	LTVector	m_vColor;
	int		m_n0c;
	int		m_n10;
	LTVector	m_vScale;					// halved by ResetGlobalFog
	int		m_n20;	// set while the screen fade runs
	LTBOOL	m_bColor;
};

#endif // __LIGHTSCALE_DH_H__
