// Die Hard's copy of NOLF's AttachButeMgr.h, for the units built on dhbute.h.
// Die Hard's edits are marked DIEHARD:.
// ----------------------------------------------------------------------- //
//
// MODULE  : AttachButeMgr.h
//
// PURPOSE : AttachButeMgr definition
//
// CREATED : 1997-2000
//
// (c) 1997-2000 Monolith Productions, Inc.  All Rights Reserved
//
// ----------------------------------------------------------------------- //

#ifndef __ATTACHBUTE_MGR_H__
#define __ATTACHBUTE_MGR_H__

#include "GameButeMgr.h"
#include "ltbasetypes.h"

class CAttachButeMgr;
extern CAttachButeMgr* g_pAttachButeMgr;

#define ATTACH_DEFAULT_FILE		"Attributes\\Attachments.txt"

// DIEHARD: Init sets the global and parses nothing, so the counts keep whatever was there.
// The getters answer the bute manager's pooled strings where NOLF's answer CString.
class CAttachButeMgr : public CGameButeMgr
{
	public : // Public member variables

		CAttachButeMgr();
		~CAttachButeMgr();

        LTBOOL       Init(const char* szAttributeFile = ATTACH_DEFAULT_FILE);
		void		Term();

		// Attachments

		int			GetAttachmentIDByName(const char *szName);

		int			GetNumAttachments() { return m_cAttachmentID; }

		const char*	GetAttachmentName(int nAttachmentID);
		int			GetAttachmentType(int nAttachmentID);
		const char*	GetAttachmentProperties(int nAttachmentID);
		const char*	GetAttachmentClass(int nAttachmentID);
		const char*	GetAttachmentModel(int nAttachmentID);
		const char*	GetAttachmentSkin(int nAttachmentID);

	private :

		int			m_cAttachmentID;
		// DIEHARD: NOLF's m_cRequirementID is gone
};

#endif // __ATTACHBUTE_MGR_H__

