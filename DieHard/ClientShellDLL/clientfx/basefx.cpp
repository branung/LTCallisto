// The two CBaseFX members basefx.h declares and does not define: the color and scale key interpolation.
// The rest of CBaseFX is inline in the header.

#include <math.h>
#include "basefx.h"

//------------------------------------------------------------------
//
//   FUNCTION : CalcColour()
//
//   PURPOSE  : Calculates the color at tmCur from the color keys.
//              Each channel is clamped to [0, 1] and the alpha is
//              stored inverted.
//
//------------------------------------------------------------------

void CBaseFX::CalcColour(float tmStart, float tmCur, float tmLifespan, float *pRed, float *pGreen, float *pBlue, float *pAlpha)
{
	float tmActual;

	if (tmLifespan != 0.0f)
	{
		tmActual = (float)fmod(tmCur - tmStart, tmLifespan) / tmLifespan;
	}

	CLinkListNode<FX_COLOURKEY> *pKey = m_collColourKeys.GetHead();

	while (pKey->m_pNext)
	{
		if ((tmActual >= pKey->m_Data.m_tmKey) && (tmActual < pKey->m_pNext->m_Data.m_tmKey))
		{
			FX_COLOURKEY startKey = pKey->m_Data;
			FX_COLOURKEY endKey   = pKey->m_pNext->m_Data;

			float r, g, b, a;

			float tmDist = endKey.m_tmKey - startKey.m_tmKey;

			if (tmDist > 0.0f)
			{
				float ratio = (tmActual - startKey.m_tmKey) / tmDist;

				r = ((startKey.m_red == endKey.m_red) ? startKey.m_red : startKey.m_red + ((endKey.m_red - startKey.m_red) * ratio)) / 255.0f;
				g = ((startKey.m_green == endKey.m_green) ? startKey.m_green : startKey.m_green + ((endKey.m_green - startKey.m_green) * ratio)) / 255.0f;
				b = ((startKey.m_blue == endKey.m_blue) ? startKey.m_blue : startKey.m_blue + ((endKey.m_blue - startKey.m_blue) * ratio)) / 255.0f;
				a = ((startKey.m_alpha == endKey.m_alpha) ? startKey.m_alpha : startKey.m_alpha + ((endKey.m_alpha - startKey.m_alpha) * ratio)) / 255.0f;
			}
			else
			{
				r = endKey.m_red / 255.0f;
				g = endKey.m_green / 255.0f;
				b = endKey.m_blue / 255.0f;
				a = endKey.m_alpha / 255.0f;
			}

			if (r < 0.0f) r = 0.0f; else if (r > 1.0f) r = 1.0f;
			if (g < 0.0f) g = 0.0f; else if (g > 1.0f) g = 1.0f;
			if (b < 0.0f) b = 0.0f; else if (b > 1.0f) b = 1.0f;
			if (a < 0.0f) a = 0.0f; else if (a > 1.0f) a = 1.0f;

			*pRed	= r;
			*pGreen = g;
			*pBlue	= b;
			*pAlpha = 1.0f - a;
		}

		pKey = pKey->m_pNext;
	}
}

//------------------------------------------------------------------
//
//   FUNCTION : CalcScale()
//
//   PURPOSE  : Calculates the scale at tmCur from the scale keys,
//              whose times are in this effect's own lifespan
//
//------------------------------------------------------------------

void CBaseFX::CalcScale(float tmStart, float tmCur, float tmLifespan, float *pScale)
{
	float tmActual = (float)fmod(((tmCur - tmStart) / tmLifespan) * m_tmLifespan, m_tmLifespan);

	CLinkListNode<FX_SCALEKEY> *pKey = m_collScaleKeys.GetHead();

	while (pKey->m_pNext)
	{
		if ((tmActual >= pKey->m_Data.m_tmKey) && (tmActual < pKey->m_pNext->m_Data.m_tmKey))
		{
			FX_SCALEKEY startKey = pKey->m_Data;
			FX_SCALEKEY endKey   = pKey->m_pNext->m_Data;

			float tmDist = endKey.m_tmKey - startKey.m_tmKey;

			if (tmDist > 0.0f)
			{
				float rat = (endKey.m_scale - startKey.m_scale) / tmDist;

				*pScale = startKey.m_scale + (rat * (tmActual - startKey.m_tmKey));
			}
			else
			{
				*pScale = startKey.m_scale;
			}
		}

		pKey = pKey->m_pNext;
	}
}
