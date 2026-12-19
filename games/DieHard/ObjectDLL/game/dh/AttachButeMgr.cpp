// Die Hard's copy of NOLF's AttachButeMgr.cpp, on Die Hard's own bute manager (dhbute.h).
// Die Hard's edits are marked DIEHARD:.

// (c) 1997-2000 Monolith Productions, Inc.  All Rights Reserved

#include "dhbute.h"	// DIEHARD: Die Hard's CButeMgr and CGameButeMgr (not stdafx.h)
#include "AttachButeMgr.h"

// Globals/statics

CAttachButeMgr* g_pAttachButeMgr = LTNULL;

static char s_aTagName[30];

// Defines

#define	ABM_ATTACHMENT						"Attachment"
#define	ABM_ATTACHMENT_NAME					"Name"
#define	ABM_ATTACHMENT_PROPERTIES			"Properties"
#define	ABM_ATTACHMENT_TYPE					"Type"
#define	ABM_ATTACHMENT_CLASS				"Class"
#define	ABM_ATTACHMENT_MODEL				"Model"
#define	ABM_ATTACHMENT_SKIN					"Skin"

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CAttachButeMgr::CAttachButeMgr()
//
//	PURPOSE:	Constructor
//
// ----------------------------------------------------------------------- //

CAttachButeMgr::CAttachButeMgr()
{
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CAttachButeMgr::~CAttachButeMgr()
//
//	PURPOSE:	Destructor
//
// ----------------------------------------------------------------------- //

CAttachButeMgr::~CAttachButeMgr()
{
	// DIEHARD: Term's body inline
	m_buteMgr.Term();
    g_pAttachButeMgr = LTNULL;
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CAttachButeMgr::Init()
//
//	PURPOSE:	Init mgr
//
// ----------------------------------------------------------------------- //

// DIEHARD: sets the global and nothing else, with no parse and no counts
LTBOOL CAttachButeMgr::Init(const char* szAttributeFile)
{
    if (g_pAttachButeMgr || !szAttributeFile) return LTFALSE;

	// Set up global pointer

	g_pAttachButeMgr = this;

    return LTTRUE;
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CAttachButeMgr::Term()
//
//	PURPOSE:	Clean up.
//
// ----------------------------------------------------------------------- //

void CAttachButeMgr::Term()
{
	m_buteMgr.Term();
    g_pAttachButeMgr = LTNULL;
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	CAttachButeMgr::GetAttachment*()
//
//	PURPOSE:	Gets an attribute template property or information
//
// ----------------------------------------------------------------------- //

int CAttachButeMgr::GetAttachmentIDByName(const char *szName)
{
	for ( int iAttachmentID = 0 ; iAttachmentID < m_cAttachmentID ; iAttachmentID++ )
	{
		if ( !strcmp(szName, GetAttachmentName(iAttachmentID)) )
		{
			return iAttachmentID;
		}
	}

	return -1;
}

const char* CAttachButeMgr::GetAttachmentName(int nAttachmentID)
{
	if (nAttachmentID < 0 || nAttachmentID > m_cAttachmentID) return "";

	sprintf(s_aTagName, "%s%d", ABM_ATTACHMENT, nAttachmentID);

	return m_buteMgr.GetString(s_aTagName, ABM_ATTACHMENT_NAME);
}

int CAttachButeMgr::GetAttachmentType(int nAttachmentID)
{
	if (nAttachmentID < 0 || nAttachmentID > m_cAttachmentID) return 255;

	sprintf(s_aTagName, "%s%d", ABM_ATTACHMENT, nAttachmentID);

	return m_buteMgr.GetInt(s_aTagName, ABM_ATTACHMENT_TYPE);
}

const char* CAttachButeMgr::GetAttachmentProperties(int nAttachmentID)
{
	if (nAttachmentID < 0 || nAttachmentID > m_cAttachmentID) return "";

	sprintf(s_aTagName, "%s%d", ABM_ATTACHMENT, nAttachmentID);

	return m_buteMgr.GetString(s_aTagName, ABM_ATTACHMENT_PROPERTIES);
}

const char* CAttachButeMgr::GetAttachmentClass(int nAttachmentID)
{
	if (nAttachmentID < 0 || nAttachmentID > m_cAttachmentID) return "";

	sprintf(s_aTagName, "%s%d", ABM_ATTACHMENT, nAttachmentID);

	return m_buteMgr.GetString(s_aTagName, ABM_ATTACHMENT_CLASS);
}

const char* CAttachButeMgr::GetAttachmentModel(int nAttachmentID)
{
	if (nAttachmentID < 0 || nAttachmentID > m_cAttachmentID) return "";

	sprintf(s_aTagName, "%s%d", ABM_ATTACHMENT, nAttachmentID);

	return m_buteMgr.GetString(s_aTagName, ABM_ATTACHMENT_MODEL);
}

const char* CAttachButeMgr::GetAttachmentSkin(int nAttachmentID)
{
	if (nAttachmentID < 0 || nAttachmentID > m_cAttachmentID) return "";

	sprintf(s_aTagName, "%s%d", ABM_ATTACHMENT, nAttachmentID);

	return m_buteMgr.GetString(s_aTagName, ABM_ATTACHMENT_SKIN);
}
