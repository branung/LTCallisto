// The camera's light add slots, the client shell's member. NOLF has no such class.
// Ten effects (flashes, tints) each set a light add color in a slot; the camera gets the largest
// component of each over all slots, capped at 1, through ILTClient::SetCameraLightAdd, and none
// at all while the camera is held. Slot 9 does not take a color while slot 7 holds one. The slots
// can be saved and restored as a set.

#include <windows.h>
#include "ltbasedefs.h"
#include "iltclient.h"

extern ILTClient* g_pLTClient;

int		DieHard_IsCameraHeld();
HOBJECT	DieHard_GetCamera();

#include "CameraLightAdd_dh.h"

CDHCameraLightAdd::CDHCameraLightAdd()
{
	for (int i = 0; i < DH_NUM_LIGHTADD_SLOTS; i++)
	{
		m_avSlots[i].Init(0.0f, 0.0f, 0.0f);
		m_avSaved[i].Init(0.0f, 0.0f, 0.0f);
	}

	m_bDirty = LTFALSE;
	m_bSaved = LTFALSE;
}

void CDHCameraLightAdd::Update()
{
	LTVector vAdd;

	if (DieHard_IsCameraHeld())
	{
		HOBJECT hCamera = DieHard_GetCamera();
		LTVector vZero(0.0f, 0.0f, 0.0f);
		g_pLTClient->SetCameraLightAdd(hCamera, &vZero);
	}
	else
	{
		if (!m_bDirty) return;

		vAdd.Init(0.0f, 0.0f, 0.0f);

		for (int i = 0; i < DH_NUM_LIGHTADD_SLOTS; i++)
		{
			vAdd.x = LTMAX(vAdd.x, m_avSlots[i].x);
			vAdd.y = LTMAX(vAdd.y, m_avSlots[i].y);
			vAdd.z = LTMAX(vAdd.z, m_avSlots[i].z);
		}

		if (vAdd.x > 1.0f) vAdd.x = 1.0f;
		if (vAdd.y > 1.0f) vAdd.y = 1.0f;
		if (vAdd.z > 1.0f) vAdd.z = 1.0f;

		m_bDirty = LTFALSE;
		HOBJECT hCamera = DieHard_GetCamera();
		g_pLTClient->SetCameraLightAdd(hCamera, &vAdd);
	}
}

void CDHCameraLightAdd::SetSlot(int nSlot, const LTVector & vColor)
{
	if (nSlot == 9)
	{
		if (m_avSlots[7].x != 0.0f || m_avSlots[7].y != 0.0f || m_avSlots[7].z != 0.0f) return;
	}

	m_bDirty = LTTRUE;
	m_avSlots[nSlot] = vColor;
}

void CDHCameraLightAdd::ClearSlot(int nSlot)
{
	m_bDirty = LTTRUE;
	m_avSlots[nSlot].Init(0.0f, 0.0f, 0.0f);
}

void CDHCameraLightAdd::ClearAll()
{
	for (int i = 0; i < DH_NUM_LIGHTADD_SLOTS; i++)
	{
		ClearSlot(i);
	}

	HOBJECT hCamera = DieHard_GetCamera();
	if (hCamera)
	{
		LTVector vZero(0.0f, 0.0f, 0.0f);
		g_pLTClient->SetCameraLightAdd(hCamera, &vZero);
	}
	else
	{
		m_bDirty = LTTRUE;
	}
}

void CDHCameraLightAdd::Save()
{
	for (int i = 0; i < DH_NUM_LIGHTADD_SLOTS; i++)
	{
		m_avSaved[i] = m_avSlots[i];
	}

	m_bSaved = LTTRUE;
}

void CDHCameraLightAdd::Restore()
{
	// Some menus close without having called Save
	if (!m_bSaved) return;
	m_bSaved = LTFALSE;

	for (int i = 0; i < DH_NUM_LIGHTADD_SLOTS; i++)
	{
		m_avSlots[i] = m_avSaved[i];
	}

	m_bDirty = LTTRUE;
}

// Drops the colors an open menu saved, for a load or a level change
void CDHCameraLightAdd::ForgetSaved()
{
	m_bSaved = LTFALSE;
}

// The empty destructor the shell's destructor calls
CDHCameraLightAdd::~CDHCameraLightAdd()
{
}
