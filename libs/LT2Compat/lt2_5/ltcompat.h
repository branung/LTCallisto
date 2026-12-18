// ltcompat.h: LT 2.5's table of 1.5-era names (DBOOL, DDWORD, g_pServerDE, ...) that AVP2 uses.
// Each is guarded so an existing definition wins. Include it last so its macros cannot rewrite SDK names.

#ifndef __LT2_5_LTCOMPAT_H__
#define __LT2_5_LTCOMPAT_H__

// These don't exist anymore...
#ifndef bc_EngineMessageFn
#define	bc_EngineMessageFn	LTNULL
#endif
#ifndef bc_ObjectMessageFn
#define	bc_ObjectMessageFn	LTNULL
#endif
#ifndef g_pClientDE
#define g_pClientDE		g_pLTClient
#endif
#ifndef g_pServerDE
#define g_pServerDE		g_pLTServer
#endif
// Old types
#ifndef ServerShellDE
#define ServerShellDE	IServerShell
#endif
#ifndef CServerShellDE
#define CServerShellDE	IServerShell
#endif
#ifndef ClientDE
#define ClientDE		ILTClient
#endif
#ifndef CClientDE
#define CClientDE		ILTClient
#endif
#ifndef CClientShellDE
#define CClientShellDE	IClientShell
#endif
#ifndef ClientShellDE
#define ClientShellDE	IClientShell
#endif
#ifndef CommonLT
#define CommonLT		ILTCommon
#endif
#ifndef ServerDE
#define ServerDE		ILTServer
#endif
#ifndef CServerDE
#define CServerDE		ILTServer
#endif
#ifndef Aggregate
#define Aggregate		IAggregate
#endif
#ifndef CustomDrawLT
#define CustomDrawLT	ILTCustomDraw
#endif
#ifndef CSBase
#define CSBase			ILTCSBase
#endif
#ifndef LightAnimLT
#define LightAnimLT		ILTLightAnim
#endif
#ifndef LMessage
#define LMessage		ILTMessage
#endif
#ifndef PreLightLT
#define PreLightLT		ILTPreLight
#endif
#ifndef LVideoMgr
#define LVideoMgr		ILTVideoMgr
#endif
#ifndef MathLT
#define MathLT			ILTMath
#endif
#ifndef ModelLT
#define ModelLT			ILTModel
#endif
#ifndef PhysicsLT
#define PhysicsLT		ILTPhysics
#endif
#ifndef SpriteControl
#define SpriteControl	ILTSpriteControl
#endif
#ifndef TransformLT
#define TransformLT		ILTTransform
#endif
#ifndef DStream
#define DStream			ILTStream
#endif
#ifndef DStream_Read
#define DStream_Read	LTStream_Read
#endif
#ifndef DStream_Write
#define DStream_Write	LTStream_Write
#endif
#ifndef DECLARE_DLINK
#define DECLARE_DLINK	DECLARE_LTLINK
#endif
#ifndef DECLARE_DLIST
#define DECLARE_DLIST	DECLARE_LTLIST
#endif
#ifndef DLink
#define DLink			LTLink
#endif
#ifndef CheapDLink
#define CheapDLink		CheapLTLink
#endif
#ifndef DList
#define DList			LTList
#endif
#ifndef AnimTracker
#define AnimTracker		LTAnimTracker
#endif
#ifndef DPlane
#define DPlane			LTPlane
#endif
#ifndef CPlane
#define CPlane			LTPlane
#endif
#ifndef DRotation
#define DRotation		LTRotation
#endif
#ifndef DRect
#define DRect			LTRect
#endif
#ifndef CVector
#define CVector			LTVector
#endif
#ifndef DVector
#define DVector			LTVector
#endif
#ifndef CMatrix
#define CMatrix			LTMatrix
#endif
#ifndef DMatrix
#define DMatrix			LTMatrix
#endif
#ifndef DEParticle
#define DEParticle		LTParticle
#endif
#ifndef DELinePt
#define DELinePt		LTLinePt
#endif
#ifndef DELine
#define DELine			LTLine
#endif
#ifndef HDELINE
#define HDELINE			HLTLINE
#endif
#ifndef HDEFONT
#define HDEFONT			HLTFONT
#endif
#ifndef HDECOLOR
#define HDECOLOR		HLTCOLOR
#endif
#ifndef DCounter
#define DCounter		LTCounter
#endif
#ifndef HSOUNDDE
#define HSOUNDDE		HLTSOUND
#endif
#ifndef DObject
#define DObject			LTObject
#endif
#ifndef DIntPt
#define DIntPt			LTIntPt
#endif
#ifndef DGUID
#define DGUID			LTGUID
#endif
#ifndef LithVertex
#define LithVertex		LTVertex
#endif
// Old constants
#ifndef DNULL
#define DNULL	LTNULL
#endif
#ifndef DBOOL
#define DBOOL	LTBOOL
#endif
#ifndef DTRUE
#define DTRUE	LTTRUE
#endif
#ifndef DFALSE
#define DFALSE	LTFALSE
#endif
#ifndef DDWORD
#define DDWORD	uint32
#endif
#ifndef D_WORD
#define D_WORD	uint16
#endif
#ifndef DBYTE
#define DBYTE	uint8
#endif
#ifndef DFLOAT
#define DFLOAT	LTFLOAT
#endif
// Old defines
#ifndef DDIFF
#define DDIFF	LTDIFF
#endif
#ifndef DMIN
#define DMIN	LTMIN
#endif
#ifndef DMAX
#define DMAX	LTMAX
#endif
#ifndef DABS
#define DABS	LTABS
#endif
#ifndef DCLAMP
#define DCLAMP	LTCLAMP
#endif
#ifndef DLERP
#define DLERP	LTLERP
#endif
#ifndef DTOCVEC
#define DTOCVEC(_vec)
#endif
#ifndef CTODVEC
#define CTODVEC(_vec)
#endif
// Old result codes
#ifndef DRESULT
#define DRESULT							LTRESULT
#endif
#ifndef DE_OK
#define DE_OK							LT_OK
#endif
#ifndef DE_ERROR
#define DE_ERROR						LT_ERROR
#endif
#ifndef DE_FINISHED
#define DE_FINISHED						LT_FINISHED
#endif
#ifndef DE_TRIEDTOREMOVECLIENTOBJECT
#define DE_TRIEDTOREMOVECLIENTOBJECT	LT_TRIEDTOREMOVECLIENTOBJECT
#endif
#ifndef DE_NOTINWORLD
#define DE_NOTINWORLD					LT_NOTINWORLD
#endif
#ifndef DE_MISSINGFILE
#define DE_MISSINGFILE					LT_MISSINGFILE
#endif
#ifndef DE_MISSINGWORLDMODEL
#define DE_MISSINGWORLDMODEL			LT_MISSINGWORLDMODEL
#endif
#ifndef DE_INVALIDMODELFILE
#define DE_INVALIDMODELFILE				LT_INVALIDMODELFILE
#endif
#ifndef DE_OBJECTNOTINWORLD
#define DE_OBJECTNOTINWORLD				LT_OBJECTNOTINWORLD
#endif
#ifndef DE_CANTREMOVESERVEROBJECT
#define DE_CANTREMOVESERVEROBJECT		LT_CANTREMOVESERVEROBJECT
#endif
#ifndef DE_CANTLOADGAMERESOURCES
#define DE_CANTLOADGAMERESOURCES		LT_CANTLOADGAMERESOURCES
#endif
#ifndef DE_CANTINITIALIZEINPUT
#define DE_CANTINITIALIZEINPUT			LT_CANTINITIALIZEINPUT
#endif
#ifndef DE_MISSINGSHELLDLL
#define DE_MISSINGSHELLDLL				LT_MISSINGSHELLDLL
#endif
#ifndef DE_INVALIDSHELLDLL
#define DE_INVALIDSHELLDLL				LT_INVALIDSHELLDLL
#endif
#ifndef DE_INVALIDSHELLDLLVERSION
#define DE_INVALIDSHELLDLLVERSION		LT_INVALIDSHELLDLLVERSION
#endif
#ifndef DE_CANTCREATECLIENTSHELL
#define DE_CANTCREATECLIENTSHELL		LT_CANTCREATECLIENTSHELL
#endif
#ifndef DE_UNABLETOINITSOUND
#define DE_UNABLETOINITSOUND			LT_UNABLETOINITSOUND
#endif
#ifndef DE_MISSINGMUSICDLL
#define DE_MISSINGMUSICDLL				LT_MISSINGMUSICDLL
#endif
#ifndef DE_INVALIDMUSICDLL
#define DE_INVALIDMUSICDLL				LT_INVALIDMUSICDLL
#endif
#ifndef DE_UNABLETOINITMUSICDLL
#define DE_UNABLETOINITMUSICDLL			LT_UNABLETOINITMUSICDLL
#endif
#ifndef DE_CANTINITDIRECTPLAY
#define DE_CANTINITDIRECTPLAY			LT_CANTINITDIRECTPLAY
#endif
#ifndef DE_USERCANCELED
#define DE_USERCANCELED					LT_USERCANCELED
#endif
#ifndef DE_MISSINGWORLDFILE
#define DE_MISSINGWORLDFILE				LT_MISSINGWORLDFILE
#endif
#ifndef DE_INVALIDWORLDFILE
#define DE_INVALIDWORLDFILE				LT_INVALIDWORLDFILE
#endif
#ifndef DE_ERRORBINDINGWORLD
#define DE_ERRORBINDINGWORLD			LT_ERRORBINDINGWORLD
#endif
#ifndef DE_INVALIDSERVERPACKET
#define DE_INVALIDSERVERPACKET			LT_INVALIDSERVERPACKET
#endif
#ifndef DE_MISSINGSPRITEFILE
#define DE_MISSINGSPRITEFILE			LT_MISSINGSPRITEFILE
#endif
#ifndef DE_INVALIDSPRITEFILE
#define DE_INVALIDSPRITEFILE			LT_INVALIDSPRITEFILE
#endif
#ifndef DE_MISSINGMODELFILE
#define DE_MISSINGMODELFILE				LT_MISSINGMODELFILE
#endif
#ifndef DE_UNABLETORESTOREVIDEO
#define DE_UNABLETORESTOREVIDEO			LT_UNABLETORESTOREVIDEO
#endif
#ifndef DE_SERVERERROR
#define DE_SERVERERROR					LT_SERVERERROR
#endif
#ifndef DE_CANTCREATESERVER
#define DE_CANTCREATESERVER				LT_CANTCREATESERVER
#endif
#ifndef DE_ERRORLOADINGRENDERDLL
#define DE_ERRORLOADINGRENDERDLL		LT_ERRORLOADINGRENDERDLL
#endif
#ifndef DE_MISSINGCLASS
#define DE_MISSINGCLASS					LT_MISSINGCLASS
#endif
#ifndef DE_CANTCREATESERVERSHELL
#define DE_CANTCREATESERVERSHELL		LT_CANTCREATESERVERSHELL
#endif
#ifndef DE_INVALIDOBJECTDLL
#define DE_INVALIDOBJECTDLL				LT_INVALIDOBJECTDLL
#endif
#ifndef DE_INVALIDOBJECTDLLVERSION
#define DE_INVALIDOBJECTDLLVERSION		LT_INVALIDOBJECTDLLVERSION
#endif
#ifndef DE_ERRORINITTINGNETDRIVER
#define DE_ERRORINITTINGNETDRIVER		LT_ERRORINITTINGNETDRIVER
#endif
#ifndef DE_NOGAMERESOURCES
#define DE_NOGAMERESOURCES				LT_NOGAMERESOURCES
#endif
#ifndef DE_CANTRESTOREOBJECT
#define DE_CANTRESTOREOBJECT			LT_CANTRESTOREOBJECT
#endif
#ifndef DE_NODENOTFOUND
#define DE_NODENOTFOUND					LT_NODENOTFOUND
#endif
#ifndef DE_INVALIDPARAMS
#define DE_INVALIDPARAMS				LT_INVALIDPARAMS
#endif
#ifndef DE_NOTFOUND
#define DE_NOTFOUND						LT_NOTFOUND
#endif
#ifndef DE_ALREADYEXISTS
#define DE_ALREADYEXISTS				LT_ALREADYEXISTS
#endif
#ifndef DE_NOTCONNECTED
#define DE_NOTCONNECTED					LT_NOTCONNECTED
#endif
#ifndef DE_INSIDE
#define DE_INSIDE						LT_INSIDE
#endif
#ifndef DE_OUTSIDE
#define DE_OUTSIDE						LT_OUTSIDE
#endif
#ifndef DE_INVALIDDATA
#define DE_INVALIDDATA					LT_INVALIDDATA
#endif
#ifndef DE_OUTOFMEMORY
#define DE_OUTOFMEMORY					LT_OUTOFMEMORY
#endif
#ifndef DE_MISSINGPALETTE
#define DE_MISSINGPALETTE				LT_MISSINGPALETTE
#endif
#ifndef DE_INVALIDVERSION
#define DE_INVALIDVERSION				LT_INVALIDVERSION
#endif
#ifndef DE_NOCHANGE
#define DE_NOCHANGE						LT_NOCHANGE
#endif
#ifndef DE_INPUTBUFFEROVERFLOW
#define DE_INPUTBUFFEROVERFLOW			LT_INPUTBUFFEROVERFLOW
#endif
#ifndef DE_OVERFLOW
#define DE_OVERFLOW						LT_OVERFLOW
#endif
#ifndef DE_KEPTSAMEMODE
#define DE_KEPTSAMEMODE					LT_KEPTSAMEMODE
#endif
#ifndef DE_NOTINITIALIZED
#define DE_NOTINITIALIZED				LT_NOTINITIALIZED
#endif
#ifndef DE_ALREADYIN3D
#define DE_ALREADYIN3D					LT_ALREADYIN3D
#endif
#ifndef DE_NOTIN3D
#define DE_NOTIN3D						LT_NOTIN3D
#endif
#ifndef DE_ERRORCOPYINGFILE
#define DE_ERRORCOPYINGFILE				LT_ERRORCOPYINGFILE
#endif
#ifndef DE_INVALIDFILE
#define DE_INVALIDFILE					LT_INVALIDFILE
#endif
#ifndef DE_INVALIDNETVERSION
#define DE_INVALIDNETVERSION			LT_INVALIDNETVERSION
#endif
#ifndef DE_TIMEOUT
#define DE_TIMEOUT						LT_TIMEOUT
#endif
#ifndef DE_CANTBINDTOPORT
#define DE_CANTBINDTOPORT				LT_CANTBINDTOPORT
#endif
#ifndef DE_REJECTED
#define DE_REJECTED						LT_REJECTED
#endif
#ifndef DE_NOTSAMEGUID
#define DE_NOTSAMEGUID					LT_NOTSAMEGUID
#endif
#ifndef DE_UNSUPPORTED
#define DE_UNSUPPORTED					LT_UNSUPPORTED
#endif
#ifndef DE_INPROGRESS
#define DE_INPROGRESS					LT_INPROGRESS
#endif
#ifndef DE_NO3DSOUNDPROVIDER
#define DE_NO3DSOUNDPROVIDER			LT_NO3DSOUNDPROVIDER
#endif
#ifndef DE_YES
#define DE_YES							LT_YES
#endif
#ifndef DE_NO
#define DE_NO							LT_NO
#endif
// Old macros.. these shouldn't be used in new code.. their
// respective classes have functions to do the same thing.
#ifndef ROT_COPY
#define ROT_COPY(dest, src) ((dest) = (src))
#endif
#ifndef PLANE_COPY
#define PLANE_COPY(dest, src) ((dest) = (src))
#endif
#ifndef PLANE_SET
#define PLANE_SET(plane, _x, _y, _z, _dist) ((plane).Init(LTVector(_x,_y,_z), _dist))
#endif
// Get the distance from a point to a plane.
#ifndef DIST_TO_PLANE
#define DIST_TO_PLANE(vec, plane) ( VEC_DOT((plane).m_Normal, (vec)) - (plane).m_Dist )
#endif
// Initializes the rotation to look down the positive Z axis.
#ifndef ROT_INIT
#define ROT_INIT(r) ((r).Init())
#endif
#ifndef MAT_COPY
#define MAT_COPY(dest, src) ((dest) = (src))
#endif
#ifndef MAT_SET
#define MAT_SET(dest, \
	e00, e01, e02, e03,\
	e10, e11, e12, e13,\
	e20, e21, e22, e23,\
	e30, e31, e32, e33)\
	(dest).Init(\
	e00, e01, e02, e03,\
	e10, e11, e12, e13,\
	e20, e21, e22, e23,\
	e30, e31, e32, e33)
#endif
#ifndef INITSOUNDINFO_INIT
#define INITSOUNDINFO_INIT( initSoundInfo ) (initSoundInfo).Init()
#endif
// Functions with changed names

#endif // __LT2_5_LTCOMPAT_H__
