// Die Hard's copy of NOLF's DamageTypes.cpp for the client, the same text as the server's copy,
// edited where Die Hard differs (DIEHARD marks)

// ----------------------------------------------------------------------- //
//
// MODULE  : DamageTypes.cpp
//
// PURPOSE : Implementation of damage types
//
// CREATED : 01/11/00
//
// (c) 2000 Monolith Productions, Inc.  All Rights Reserved
//
// ----------------------------------------------------------------------- //

#include "stdafx.h"
#include "DamageTypes.h"

// DIEHARD: three damage types NOLF does not have, between MELEE and the gadgets
#define DT_FIREEXT			((DamageType)14)
#define DT_MULTITRIGGER		((DamageType)15)
#define DT_AXE				((DamageType)16)

// DIEHARD: CHOKE does not jar the camera; the gadget flags follow AXE's, so every gadget's is NOLF's shifted up by three
DTINFO DTInfoArray[] =
{
	//		DAMAGE TYPE					FLAG		   NAME					  JAR CAMERA   IS GADGET  PLAYER ACCURACY
	//
	DTINFO(DT_UNSPECIFIED,				(1<<0),		"UNSPECIFIED",				LTFALSE,	LTFALSE,	LTFALSE),
	DTINFO(DT_BLEEDING,					(1<<1),		"BLEEDING",					LTFALSE,	LTFALSE,	LTFALSE),
	DTINFO(DT_BULLET,					(1<<2),		"BULLET",					LTTRUE,		LTFALSE,	LTTRUE),
	DTINFO(DT_BURN,						(1<<3),		"BURN",						LTFALSE,	LTFALSE,	LTFALSE),
	DTINFO(DT_CHOKE,					(1<<4),		"CHOKE",					LTFALSE,	LTFALSE,	LTFALSE),
	DTINFO(DT_CRUSH,					(1<<5),		"CRUSH",					LTFALSE,	LTFALSE,	LTFALSE),
	DTINFO(DT_ELECTROCUTE,				(1<<6),		"ELECTROCUTE",				LTFALSE,	LTFALSE,	LTTRUE),
	DTINFO(DT_EXPLODE,					(1<<7),		"EXPLODE",					LTFALSE,	LTFALSE,	LTFALSE),
	DTINFO(DT_FREEZE,					(1<<8),		"FREEZE",					LTFALSE,	LTFALSE,	LTFALSE),
	DTINFO(DT_POISON,					(1<<9),		"POISON",					LTFALSE,	LTFALSE,	LTFALSE),
	DTINFO(DT_ENDLESS_FALL,				(1<<10),	"ENDLESS FALL",				LTFALSE,	LTFALSE,	LTFALSE),
	DTINFO(DT_SLEEPING,					(1<<11),	"SLEEPING",					LTFALSE,	LTFALSE,	LTFALSE),
	DTINFO(DT_STUN,						(1<<12),	"STUN",						LTFALSE,	LTFALSE,	LTFALSE),
	DTINFO(DT_MELEE,					(1<<13),	"MELEE",					LTFALSE,	LTFALSE,	LTFALSE),
	DTINFO(DT_FIREEXT,					(1<<14),	"FIREEXT",					LTFALSE,	LTFALSE,	LTFALSE),
	DTINFO(DT_MULTITRIGGER,				(1<<15),	"MULTITRIGGER",				LTFALSE,	LTFALSE,	LTFALSE),
	DTINFO(DT_AXE,						(1<<16),	"AXE",						LTFALSE,	LTFALSE,	LTFALSE),
	DTINFO(DT_GADGET_CAMERA_DISABLER,	(1<<17),	"GADGET CAMERA DISABLER",	LTFALSE,	LTTRUE,	LTFALSE),
	DTINFO(DT_GADGET_CODE_DECIPHERER,	(1<<18),	"GADGET CODE DECIPHERER",	LTFALSE,	LTTRUE,	LTFALSE),
	DTINFO(DT_GADGET_POODLE,			(1<<19),	"GADGET POODLE",			LTFALSE,	LTTRUE,	LTFALSE),
	DTINFO(DT_GADGET_LOCK_PICK,			(1<<20),	"GADGET LOCK PICK",			LTFALSE,	LTTRUE,	LTFALSE),
	DTINFO(DT_GADGET_WELDER,			(1<<21),	"GADGET WELDER",			LTFALSE,	LTTRUE,	LTFALSE),
	DTINFO(DT_GADGET_LIGHTER,			(1<<22),	"GADGET LIGHTER",			LTFALSE,	LTTRUE,	LTFALSE),
	DTINFO(DT_GADGET_CAMERA,			(1<<23),	"GADGET CAMERA",			LTFALSE,	LTTRUE,	LTFALSE),
	DTINFO(DT_GADGET_MINE_DETECTOR,		(1<<24),	"GADGET MINE DETECTOR",		LTFALSE,	LTTRUE,	LTFALSE),
	DTINFO(DT_GADGET_INFRA_RED,			(1<<25),	"GADGET INFRA RED",			LTFALSE,	LTTRUE,	LTFALSE),
	DTINFO(DT_GADGET_ZIPCORD,			(1<<26),	"GADGET ZIPCORD",			LTFALSE,	LTTRUE,	LTFALSE),
	DTINFO(DT_GADGET_DECAYPOWDER,		(1<<27),	"GADGET DECAY POWDER",		LTFALSE,	LTTRUE,	LTFALSE),
	// DT_INVALID must be the last entry...lots of bad things will happen if this isn't the last entry.
	DTINFO(DT_INVALID,					0,			"INVALID",					LTFALSE,	LTFALSE)
};

const int c_nDTInfoArraySize = sizeof(DTInfoArray) / sizeof(DTInfoArray[0]);

// DIEHARD: a second table of (type, flag) pairs, which DamageTypeToFlag reads. It has no
// MULTITRIGGER and no ZIPCORD entry; DECAY POWDER takes ZIPCORD's flag, (1<<26), and every other flag is DTInfoArray's.
struct DTFLAG
{
	DTFLAG(DamageType e, uint32 d)
	{
		eType	= e;
		dwFlag	= d;
	}

	DamageType	eType;
	uint32		dwFlag;
};

DTFLAG DTFlagArray[] =
{
	DTFLAG(DT_UNSPECIFIED,				(1<<0)),
	DTFLAG(DT_BLEEDING,					(1<<1)),
	DTFLAG(DT_BULLET,					(1<<2)),
	DTFLAG(DT_BURN,						(1<<3)),
	DTFLAG(DT_CHOKE,					(1<<4)),
	DTFLAG(DT_CRUSH,					(1<<5)),
	DTFLAG(DT_ELECTROCUTE,				(1<<6)),
	DTFLAG(DT_EXPLODE,					(1<<7)),
	DTFLAG(DT_FREEZE,					(1<<8)),
	DTFLAG(DT_POISON,					(1<<9)),
	DTFLAG(DT_ENDLESS_FALL,				(1<<10)),
	DTFLAG(DT_SLEEPING,					(1<<11)),
	DTFLAG(DT_STUN,						(1<<12)),
	DTFLAG(DT_MELEE,					(1<<13)),
	DTFLAG(DT_FIREEXT,					(1<<14)),
	DTFLAG(DT_AXE,						(1<<16)),
	DTFLAG(DT_GADGET_CAMERA_DISABLER,	(1<<17)),
	DTFLAG(DT_GADGET_CODE_DECIPHERER,	(1<<18)),
	DTFLAG(DT_GADGET_POODLE,			(1<<19)),
	DTFLAG(DT_GADGET_LOCK_PICK,			(1<<20)),
	DTFLAG(DT_GADGET_WELDER,			(1<<21)),
	DTFLAG(DT_GADGET_LIGHTER,			(1<<22)),
	DTFLAG(DT_GADGET_CAMERA,			(1<<23)),
	DTFLAG(DT_GADGET_MINE_DETECTOR,		(1<<24)),
	DTFLAG(DT_GADGET_INFRA_RED,			(1<<25)),
	DTFLAG(DT_GADGET_DECAYPOWDER,		(1<<26)),
	DTFLAG(DT_INVALID,					0)
};

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	DamageTypeToFlag()
//
//	PURPOSE:	Convert the damage type to its flag equivillent
//
// ----------------------------------------------------------------------- //

uint32 DamageTypeToFlag(DamageType eType)
{
	for (int i=0; DTFlagArray[i].eType != DT_INVALID; i++)
	{
		if (DTFlagArray[i].eType == eType)
		{
			return DTFlagArray[i].dwFlag;
		}
	}

	return 0;
}

// ----------------------------------------------------------------------- //
//
//	ROUTINE:	StringToDamageType()
//
//	PURPOSE:	Convert the string to its damage type equivillent
//
// ----------------------------------------------------------------------- //

DamageType StringToDamageType(const char* pDTName)
{
	for (int i=0; DTInfoArray[i].eType != DT_INVALID; i++)
	{
		if (_stricmp(DTInfoArray[i].pName, pDTName) == 0)
		{
			return DTInfoArray[i].eType;
		}
	}

	return DT_INVALID;
}
