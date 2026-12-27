// The client move manager's player animation

#include <stddef.h>
#include "CMoveMgr_dh.h"
#include "iltmodel.h"
#include "iltcommon.h"
#include "iltphysics.h"
#include "GameSettings_dh.h"

extern ILTClient*	g_pLTClient;

// The player's character record: its two animation names
#include "CharacterButeMgr_dh.h"
class CPlayerButes; extern CPlayerButes* g_pPlayerButes;

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CMoveMgr::SetAnimation
//
//	PURPOSE:	NOLF's UpdatePlayerAnimation, given the animation by name:
//				when it differs from the current one, set it on the solid
//				object's main tracker (non-solid while it changes), take its
//				dims and resize to them, pushing the object up as NOLF does.
//				The model's current animation is read again at the end and
//				dropped.
//
// ----------------------------------------------------------------------- //

void CMoveMgr::SetAnimation(char* pAnim, LTBOOL bLoop)
{
	uint32 modelAnim, curFlags;
	LTVector oldDims, offset;

	modelAnim = g_pLTClient->GetAnimIndex(m_hObject, pAnim);
	if (modelAnim != (uint32)-1 && modelAnim != m_nDH1c0)
	{
		curFlags = g_pLTClient->GetObjectFlags(m_hObject);
		g_pLTClient->SetObjectFlags(m_hObject, (curFlags|FLAG_GOTHRUWORLD) & ~FLAG_SOLID);

		ILTModel* pModelLT = g_pLTClient->GetModelLT();
		LTAnimTracker* pTracker;
		pModelLT->GetMainTracker(m_hObject, pTracker);
		pModelLT->SetCurAnim(pTracker, modelAnim);
		pModelLT->SetLooping(pTracker, bLoop);
		pModelLT->ResetAnim(pTracker);
		HMODELANIM hCurAnim;
		pModelLT->GetCurAnim(pTracker, hCurAnim);

		m_nDH1c0 = g_pLTClient->GetModelAnimation(m_hObject);

		oldDims = m_vWantedDims;
		VEC_SET(m_vWantedDims, 1, 1, 1);
		g_pLTClient->Common()->GetModelAnimUserDims(m_hObject, &m_vWantedDims, m_nDH1c0);

		VEC_INIT(offset);
		if (m_vWantedDims.y < oldDims.y)
		{
			offset.y = -(oldDims.y - m_vWantedDims.y);
			offset.y += .01f;
		}

		g_pLTClient->SetObjectFlags(m_hObject, curFlags);

		if (!AreDimsCorrect())
		{
			ResetDims(&offset);
		}

		g_pLTClient->Physics()->SetObjectDims(m_hObject, &m_vWantedDims, m_dwDimsFlags);
	}

	g_pLTClient->GetModelAnimation(m_hObject);
}

// Update's animation step: while step bit 4 is set and the player is alive,
// the crouch animation with control flag 0x800, else the base one.
void CMoveMgr::UpdateAnimation(uint32* pMask)
{
	if ((*pMask & 4) && g_DHGameSettings.m_nGameState != 4)
	{
		if (m_dwControlFlags & 0x800)
			SetAnimation(g_pPlayerButes->m_szCrouch, LTTRUE);
		else
			SetAnimation(g_pPlayerButes->m_szBase, LTTRUE);
	}
}
