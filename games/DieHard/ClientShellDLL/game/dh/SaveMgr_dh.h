// The save slot manager's declaration, shared by its unit and the client shell

#ifndef __DH_SAVEMGR_H__
#define __DH_SAVEMGR_H__

#include <windows.h>

// One save slot
struct DHSAVESLOT
{
	int			m_bUsed;				// 0 empty, or 1, 2 and 3 by how it was saved
	char		m_szName[0x100];		// the text the menus show
	char		m_szWorld[0x100];		// the world it was saved in
	int			m_nIndex;				// the slot's own index
	SYSTEMTIME	m_Time;					// when it was saved (GetLocalTime)
};

#define DHSAVE_NUM_SLOTS	7

// Everything after m_pCur is the options file's image
class CDHSaveMgr
{
public:
	CDHSaveMgr();

	void		Init();
	int			Reset();
	int			LoadOptions();
	int			SaveOptions();
	DHSAVESLOT*	GetSlot(int nSlot);
	int			Save(char* szWorld, char* szUnused);
	int			QuickSave(char* szWorld);
	int			AutoSave(char* szWorld, char* szName);
	int			SaveToSlot(char* szWorld, int nSlot, char* szName);
	static char* GetSavePath(char* szPath, int nSlot);
	int			SelectQuickSlot();
	int			SelectAutoSaveSlot();
	int			SelectSlot(int nSlot);
	LTBOOL		Term();				// called from OnEngineTerm, answers TRUE

	DHSAVESLOT*	m_pCur;										// the slot being saved or loaded
	int			m_n4;										// only ever read and written with the file
	int			m_n8;										// set once anything is saved (ShellGlue.cpp's DieHard_HasSavedGame)
	DHSAVESLOT	m_aSlots[DHSAVE_NUM_SLOTS];					// slot 5 and slot 6 are the two special ones
};

extern CDHSaveMgr* g_pDHSaveMgr;

#endif // __DH_SAVEMGR_H__
