// Die Hard's dialogue manager and the sound filter record the script's "con" task writes.
// The manager's layout is Die Hard's 32 bit one, and its unit is not compiled.

#ifndef __DIALOGMGR_DH_H__
#define __DIALOGMGR_DH_H__

#include "ltbasedefs.h"

class CharacterAI;
class DHPropList;

// One of the three speakers a line can be shown for, "charsel"
struct DHDialogChar
{
	int			m_nAlign;			// "align" and "loc"
	int			m_nOrigin;			// "origin" and "loc"
	LTVector	m_vPos;				// "pos" sets x and y
	HOBJECT		m_hObject;			// "object"
	uint32		m_dw18;
};

class DHDialogMgr
{
public:
	DHDialogMgr();
	void Load(HMESSAGEREAD hRead, uint32 dwLoadFlags);
	void Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags);
	void Forget(HOBJECT hObj, CharacterAI* pAI);
	void Send(int nChar);
	void Start(HOBJECT hObj, DHPropList* pProps);
	LTBOOL IsDone();

	uint8			m_bySaveMark;		// saved raw from one byte past it
	uint8			m_Pad1[3];
	int				m_nLines;
	char			m_aszLines[50][0x100];	// the language's line, one per "go"
	LTFLOAT			m_fTime;			// "time", or the sound's length
	LTFLOAT			m_fEndTime;
	char			m_szFile[0x100];	// "file", the sound
	char			m_szFont[0x14];		// "font", "font1" at first
	int				m_nChar;			// "charsel", 0 to 2
	LTBOOL			m_bWaitDone;		// "waitdone"
	CharacterAI*	m_pSpeaker;			// the AI saying it, or none
	DHDialogChar	m_aChars[3];
	uint32			m_dw3384;
	int				m_n3388;
	int				m_n338c;
	int				m_n3390;
	uint32			m_dw3394[2];
	int				m_n339c;			// 6 at first
	int				m_n33a0;			// 6 at first
	uint8			m_Pad33a4[0x3ab0 - 0x33a4];
	int				m_nPriority;		// "priority" of the line showing
};

extern DHDialogMgr g_DHDialogMgr;

// The record a script's sound filter command fills
struct DHSoundFilter
{
	void Write(HMESSAGEWRITE hWrite);

	char		m_szName[0x64];
	char		m_aszParams[10][0x32];
	LTFLOAT		m_afValues[10];
	int			m_nParams;
	LTBOOL		m_bActive;
};

#endif // __DIALOGMGR_DH_H__
