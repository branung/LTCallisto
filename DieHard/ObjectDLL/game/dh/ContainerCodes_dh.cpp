// The two container code helpers Die Hard compiles out of line (ContainerCodes_dh.h), with NOLF's bodies

#include "dhstdafx.h"
#include "ContainerCodes_dh.h"

// DIEHARD: Die Hard's visible user flag
#define DH_USRFLG_VISIBLE	0x10000

ContainerCode GetContainerCode(ILTCSBase *pInterface, LTVector vPos)
{
	ContainerCode eContainerCode = CC_NO_CONTAINER;

	HOBJECT objList[1];
    uint32 dwNum = pInterface->GetPointContainers(&vPos, objList, 1);

    uint32 dwUserFlags = 0;
	if (dwNum > 0 && objList[0])
	{
        dwUserFlags = g_pLTServer->GetObjectUserFlags(objList[0]);
    }

	if (dwNum > 0 && (dwUserFlags & DH_USRFLG_VISIBLE))
	{
        uint16 code;
        if (pInterface->GetContainerCode(objList[0], &code))
		{
			eContainerCode = (ContainerCode)code;
		}
	}

	return eContainerCode;
}

LTBOOL IsLiquid(ContainerCode code)
{
    LTBOOL bRet = LTFALSE;

	switch (code)
	{
		case CC_WATER:
		case CC_CORROSIVE_FLUID:
		case CC_FREEZING_WATER:
            bRet = LTTRUE;
		break;

		default : break;
	}

	return bRet;
}
