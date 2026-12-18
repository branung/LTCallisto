// CSpriteFX, the "Sprite" effect: one sprite placed at the parent, aligned to Normal, then moved,
// colored and scaled by CBaseFX::Update. Also the module's random tables.

#include <time.h>
#include "clientfx.h"
#include "spritefx.h"

//------------------------------------------------------------------
//
//   FUNCTION : CSpriteFX()
//
//   PURPOSE  : Standard constuctor
//
//------------------------------------------------------------------

CSpriteFX::CSpriteFX()
{
	m_bFacing		= false;
	m_bParentRotate	= false;
}

//------------------------------------------------------------------
//
//   FUNCTION : ~CSpriteFX
//
//   PURPOSE  : Standard destructor
//
//------------------------------------------------------------------

CSpriteFX::~CSpriteFX()
{
	if (m_hObject) m_pClientDE->DeleteObject(m_hObject);
	m_hObject = NULL;
}

//------------------------------------------------------------------
//
//   FUNCTION : Init()
//
//   PURPOSE  : Initialises class CSpriteFX
//
//------------------------------------------------------------------

bool CSpriteFX::Init(ILTClient *pClientDE, FX_BASEDATA *pData, CLinkList<FX_PROP> *pProps)
{
	ObjectCreateStruct ocs;
	INIT_OBJECTCREATESTRUCT(ocs);

	// Perform base class initialisation

	if (!CBaseFX::Init(pClientDE, pData, pProps)) return false;

	CLinkListNode<FX_PROP> *pNode = pProps->GetHead();

	while (pNode)
	{
		if (!stricmp(pNode->m_Data.m_sName, "Sprite"))
		{
			char sTmp[128];
			strcpy(sTmp, pNode->m_Data.m_data.m_sVal);

			strtok(sTmp, "|");
			char *sFile = strtok(NULL, "|");
			if (sFile) strcpy(m_sSpriteName, sFile);
		}

		if (!stricmp(pNode->m_Data.m_sName, "Facing"))
		{
			m_bFacing = pNode->m_Data.GetComboVal();
		}

		if (!stricmp(pNode->m_Data.m_sName, "ParentRotate"))
		{
			m_bParentRotate = pNode->m_Data.GetComboVal();
		}
		else if (!stricmp(pNode->m_Data.m_sName, "Normal"))
		{
			m_vNormal.x = pNode->m_Data.m_data.m_fVec[0];
			m_vNormal.y = pNode->m_Data.m_data.m_fVec[1];
			m_vNormal.z = pNode->m_Data.m_data.m_fVec[2];
		}

		pNode = pNode->m_pNext;
	}

	// The parent's position, whether or not there is a parent.
	// CBaseFX::Update moves the object to m_vPos on its first frame.

	LTVector vPos;
	m_pClientDE->GetObjectPos(m_hParent, &vPos);

	ocs.m_ObjectType = OT_SPRITE;
	ocs.m_Flags		 = (m_bFacing ? FLAG_ROTATEABLESPRITE : 0) | FLAG_NOLIGHT;
	ocs.m_Pos		 = vPos + m_vRandOffset;

	LTVector vScale;
	vScale.x = 1.0f;
	vScale.y = 1.0f;
	vScale.z = 1.0f;
	ocs.m_Scale = vScale;

	strcpy(ocs.m_Filename, m_sSpriteName);

	m_hObject = m_pClientDE->CreateObject(&ocs);

	// Face along the normal

	LTVector vUp(0.0f, 1.0f, 0.0f);
	if (vUp == m_vNormal) vUp.Init(-1.0f, 0.0f, 0.0f);

	LTRotation rRot;
	m_pClientDE->AlignRotation(&rRot, &m_vNormal, &vUp);
	m_pClientDE->SetObjectRotation(m_hObject, &rRot);

	// Success !!

	return true;
}

//------------------------------------------------------------------
//
//   FUNCTION : Term()
//
//   PURPOSE  : Terminates class CSpriteFX
//
//------------------------------------------------------------------

void CSpriteFX::Term()
{
	if (m_hObject) m_pClientDE->DeleteObject(m_hObject);
	m_hObject = NULL;

	delete this;
}

//------------------------------------------------------------------
//
//   FUNCTION : Update()
//
//   PURPOSE  : Updates class CSpriteFX
//
//------------------------------------------------------------------

bool CSpriteFX::Update(float tmCur)
{
	// Shutdown....

	if (m_dwState & FS_SHUTDOWN)
	{
		m_pClientDE->SetObjectFlags(m_hObject, 0);
	}

	// Base class update first

	if (!CBaseFX::Update(tmCur)) return false;

	// Align to the rotation of our parent. m_bFacing is a bool, so this compare is never true.

	if ((m_hParent) && (m_bFacing == FACE_PARENTALIGN))
	{
		LTRotation rParentRot;
		m_pClientDE->GetObjectRotation(m_hParent, &rParentRot);
		m_pClientDE->SetObjectRotation(m_hObject, &rParentRot);
	}

	// Success !!

	return true;
}

//------------------------------------------------------------------
//
//   FUNCTION : fxGetSpriteProps()
//
//   PURPOSE  : Returns a list of properties for this FX
//
//------------------------------------------------------------------

void fxGetSpriteProps(CFastList<FX_PROP> *pList)
{
	FX_PROP fxProp;
	float fVec[3];
	fVec[0] = 0.0f;
	fVec[1] = 0.0f;
	fVec[2] = 1.0f;

	// Add the base props

	AddBaseProps(pList);

	// Add all the props to the list

	fxProp.Path("Sprite", "spr|...");
	pList->AddTail(fxProp);

	fxProp.Vector("Normal", fVec);
	pList->AddTail(fxProp);

	fxProp.Combo("Facing", "0,CameraFacing,AlongNormal,ParentAlign");
	pList->AddTail(fxProp);

	fxProp.Combo("ParentRotate", "0,No,Yes");
	pList->AddTail(fxProp);
}

//------------------------------------------------------------------
//
//   The module's random tables
//
//------------------------------------------------------------------

LTVector			g_vFxRandomDir[FX_NUM_RANDOM];
float				g_fFxRandom[FX_NUM_RANDOM];

// The static object whose constructor fills them

class CFxRandomTables
{
	public :

		CFxRandomTables();
};

CFxRandomTables		g_FxRandomTables;

CFxRandomTables::CFxRandomTables()
{
	srand(time(NULL));

	int i;

	for (i = 0; i < FX_NUM_RANDOM; i ++)
	{
		g_fFxRandom[i] = (float)((rand() % 20000) - 10000) * 0.0001f;
	}

	for (i = 0; i < FX_NUM_RANDOM; i ++)
	{
		g_vFxRandomDir[i].x = g_fFxRandom[rand() & (FX_NUM_RANDOM - 1)];
		g_vFxRandomDir[i].y = g_fFxRandom[rand() & (FX_NUM_RANDOM - 1)];
		g_vFxRandomDir[i].z = g_fFxRandom[rand() & (FX_NUM_RANDOM - 1)];
		g_vFxRandomDir[i].Norm();
	}
}



