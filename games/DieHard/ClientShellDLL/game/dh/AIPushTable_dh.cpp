// A client object NOLF does not have: a table of up to 200 objects the player is pushed away from.
// The server sends the table in a message, and CMoveMgr::MoveLocalSolidObject calls PushOut with the player's new position and velocity.

#include "ltbasedefs.h"
#include "iltclient.h"

extern ILTClient* g_pLTClient;

void DieHard_SendAITouch(uint32 dwValue);

#include "AIPushTable_dh.h"
#include "dh_aibridge.h"
#include <stdlib.h>

// Pushes pPos out of every entry's sphere: an entry within the radius sends its id to the server and
// moves the position to the sphere's edge along the line from the entry, and the table is walked again,
// at most five times. The velocity is not read. Answers TRUE when a walk found nothing.
LTBOOL CDHPushTable::PushOut(LTVector* pPos, LTVector* pVel)
{
	LTBOOL bClear = LTFALSE;
	int nTries = 5;

	while (nTries > 0 && !bClear)
	{
		bClear = LTTRUE;

		// `this` is the server's bridge to the table
		const DHPortAIBridge* pBridge = (const DHPortAIBridge*)this;
		for (int i = 1; i < pBridge->GetNumEntries(); i++)
		{
			LTVector vObjPos;
			uint32 dwId;
			LTBOOL bEntry = pBridge->GetEntry(i, &vObjPos, &dwId);
			if (!bEntry) continue;
			struct { uint32 m_dwId; } entry = { dwId }, *pEntry = &entry;

			if (vObjPos.DistSqr(*pPos) < 2500.0f)
			{
				DieHard_SendAITouch(pEntry->m_dwId);

				LTVector vDir;
				vDir = *pPos - vObjPos;
				vDir.Normalize();
				*pPos = vObjPos + vDir * 49.9f;

				nTries--;
				bClear = LTFALSE;
				if (nTries <= 0) break;
			}
		}
	}

	return bClear;
}
