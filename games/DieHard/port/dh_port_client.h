// What Die Hard's client code needs to build on Jupiter, included ahead of every client unit. The preamble is
// NOLF's client Stdafx.h, because Die Hard's client is NOLF's extended, and this adds what Die Hard calls that
// NOLF did not. The server's half is not included, because its interface classes are the server's.

#ifndef __DH_PORT_CLIENT_H__
#define __DH_PORT_CLIENT_H__

#define DH_PORT 1
#define DH_PORT_CLIENT 1

#ifndef _CLIENTBUILD
#define _CLIENTBUILD 1
#endif

// Every unit sees Die Hard's own bute managers, as on the server
#define DH_BUTEMGR

// Read attributes out of the mounted archives, as NOLF's client does
#ifndef _REZFILE
#define _REZFILE 1
#endif

// LT2.5's message methods as members of Jupiter's, before anything reaches iltmessage.h
#include "dh_ltmessage.h"

#define WIN32_LEAN_AND_MEAN
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>
#include <limits.h>
#include "lt2_rand.h"
#ifdef _WIN32
#include <windows.h>
#include <wingdi.h>
#include <mbstring.h>
#include <cguid.h>	// GUID_NULL, which WIN32_LEAN_AND_MEAN leaves out. Linux has it in the client windows.h.
#undef GetObject
#else
// GCC: the Win32 names the units use, as on the server
#include <windows.h>
#include "ltbasedefs.h"
#include <assert.h>
#ifdef _DEBUG
#define _ASSERT(expr)   assert(expr)
#else
#define _ASSERT(expr)   ((void)0)
#endif
#define _snprintf snprintf
#include "VKDefs.h"
#endif

#include "mfcstub.h"
#include "DebugNew.h"
#include "iltclient.h"
#include "iltserver.h"
#include "iltmessage.h"
#include "Globals.h"
#include "iltmodel.h"
#include "ilttransform.h"
#include "iltphysics.h"
#include "iltmath.h"
// The client has no chain to ObjectCreateStruct's own header
#include "ltobjectcreate.h"
#include "ltanimtracker.h"
#include "Factory.h"

#define LT2_WINDOW_TITLE "Die Hard: Nakatomi Plaza"
#include "lt2_client.h"
#include "LTGUIFont.h"
#include "iltcustomdraw.h"
// The music enum Die Hard's CMusic declarations name
#include "iltdirectmusic.h"

// LT2's physics and tracker pointer animation calls, shared with the server
#include "dh_ltiface.h"

// LT2's sound manager answered IsSoundDone in an LTBOOL, and Jupiter's in a bool.
// A view that adds only a member function, as CDHLTModel is.
class CDHLTClientSoundMgr : public ILTClientSoundMgr
{
public:
	using ILTClientSoundMgr::IsSoundDone;
	LTRESULT IsSoundDone(HLTSOUND hSound, LTBOOL &bDone)
	{
		// Through the base pointer, so the call dispatches. A qualified call reaches the pure virtual itself,
		// which links to nothing.
		bool b = true; LTRESULT r = static_cast<ILTSoundMgr *>(this)->IsSoundDone(hSound, b); bDone = b ? LTTRUE : LTFALSE; return r;
	}
	// STUB: LT2.5's filter for one sound. Jupiter's interface has no such slots, so filtered sounds play unfiltered.
	LTRESULT SetSoundFilter(HLTSOUND, const char *) { return LT_ERROR; }
	LTRESULT SetSoundFilterParam(HLTSOUND, const char *, float) { return LT_ERROR; }
};
#define ILTClientSoundMgr CDHLTClientSoundMgr

// LT2's LTVector multiplied by a vector component by component, and Jupiter's TVector3 only by a scalar
inline LTVector& operator*=(LTVector &a, const LTVector &b) { a.x *= b.x; a.y *= b.y; a.z *= b.z; return a; }

// The client interface Die Hard's code sees: LT2Compat's CLTClient, plus what LT2Compat gives only its server
// class. Defined before the GetStringData mapping below.
class CDHLTClient : public CLTClient
{
public:
	// LT2's GetStringData returned char*, which Die Hard assigns to char*, and Jupiter's returns const char*
	char* GetStringData_LT2(HSTRING hString) { return const_cast<char*>(GetStringData(hString)); }
	CDHLTModel* GetModelLT() { return static_cast<CDHLTModel*>(CLTClient::GetModelLT()); }
	// Die Hard's SDK defaults bForce to false and Jupiter's to true. Unforced, the engine drops a move under
	// 0.001 squared, so a camera whose head bob ends with a tiny step stays where it was. Calls that pass true
	// keep it. Hides the base's, and calls through the base pointer, so it dispatches.
	LTRESULT SetObjectPos(HLOCALOBJ hObj, const LTVector *pPos, bool bForce = false)
		{ ILTClient *pBase = this; return pBase->SetObjectPos(hObj, pPos, bForce); }
	CDHLTPhysics* Physics() { return static_cast<CDHLTPhysics*>(static_cast<ILTCSBase*>(this)->Physics()); }
	// Through the base pointer, so the call dispatches. On the client the object is always the derived client
	// manager.
	CDHLTClientSoundMgr* SoundMgr() { return static_cast<CDHLTClientSoundMgr*>(static_cast<ILTCSBase*>(this)->SoundMgr()); }
	// LT2.5's End3D took flags, as Jupiter's does, and LT2Compat's has none and hides it
	LTRESULT End3D(uint32 nFlags) { return ILTClient::End3D(nFlags); }
	// LT2's RenderCamera took no frame time either
	LTRESULT RenderCamera(HLOCALOBJ hCamera) { return CLTClient::RenderCamera(hCamera, GetFrameTime()); }
	// LT2's RenderObjects took no frame time, and Jupiter's takes the time to advance sprites and texture
	// scripts by, normally the frame's. Hides the base's function pointer member of the same name.
	LTRESULT RenderObjects(HLOCALOBJ hCamera, HLOCALOBJ *pObjects, int nObjects)
		{ return CLTClient::RenderObjects(hCamera, pObjects, nObjects, GetFrameTime()); }

	// The three ILTClient slots past NOLF's. Die Hard casts each slot to a function type and calls it, so they
	// are static members here.
	//
	// Set the scene callback, which LT2.5's scene draw called on RenderCamera only, after the object queues and
	// fog. Die Hard's runs the client effects. Jupiter's scene draw has no call point, so the shell calls it
	// after RenderCamera.
	static void SetSceneCallback(void (*pFn)()) { s_pfnDHSceneCallback = pFn; }
	static inline void (*s_pfnDHSceneCallback)() = 0;
	// Drive the load screen progress: 1 stop, 2 start, 3 pause, 4 resume. The engine's stop calls the shell's
	// progress hook with (5, -1), which closes the load screen. The hook is the linking module's.
	static void SetLoadProgress(int nMode, int) { DHPort_LoadProgress(nMode); }
	static void DHPort_LoadProgress(int nMode);
	// The load screen's first frame, drawn as Start ends
	static void DHPort_LoadScreenStarted();
	// Set one playing sound's volume, 0 to 100, as LT2.5's sound manager scaled it, with no class or global
	// multiplier. Jupiter's client interface has no volume for one sound, and the linking module provides one.
	static LTRESULT SetSoundInstanceVolume(HLTSOUND hSound, uint8 nVolume);
};

// Die Hard holds the client as ILTClient* and calls LT2's methods on it. LT2Compat's g_pLTClient is a cast
// expression, which cannot stand in Die Hard's `extern ILTClient* g_pLTClient;`, so the name is a variable
// of CDHLTClient's type, which the linking module defines and sets.
#define ILTClient CDHLTClient
#undef g_pLTClient
#define g_pLTClient g_pDHLTClient
extern CDHLTClient* g_pDHLTClient;

#define GetStringData(h) GetStringData_LT2(h)
// LT2.5's FlipScreen flag to copy, not flip. Jupiter dropped it for a console variable, so it asks for nothing.
#ifndef FLIPSCREEN_COPY
#define FLIPSCREEN_COPY 0
#endif
#define ILTModel CDHLTModel
// Die Hard keeps its own physics pointer and calls LT2's names on it
#define ILTPhysics CDHLTPhysics

// LT2's one message class, which read and wrote, and Jupiter split in two. Die Hard passes an ILTMessage* to
// Save and Load functions. The class has no data: each call treats the object as the Jupiter half the caller
// chose, with the LT2.5 method names dh_ltmessage.h gives both. A Jupiter pointer becomes one through DH_MSG.
class ILTMessage
{
	ILTMessage_Write *W() { return reinterpret_cast<ILTMessage_Write *>(this); }
	ILTMessage_Read *R() { return reinterpret_cast<ILTMessage_Read *>(this); }
public:
	LTRESULT WriteByte(uint8 n)						{ return W()->WriteByte(n); }
	LTRESULT WriteWord(uint16 n)					{ return W()->WriteWord(n); }
	LTRESULT WriteDWord(uint32 n)					{ return W()->WriteDWord(n); }
	LTRESULT WriteFloat(float f)					{ return W()->WriteFloat(f); }
	LTRESULT WriteVector(const LTVector &v)			{ return W()->WriteVector(v); }
	LTRESULT WriteRotation(const LTRotation &r)		{ return W()->WriteRotation(r); }
	LTRESULT WriteCompVector(const LTVector &v)		{ return W()->WriteCompVector(v); }
	LTRESULT WriteCompRotation(const LTRotation &r)	{ return W()->WriteCompRotation(r); }
	LTRESULT WriteRaw(const void *p, uint32 n)		{ return W()->WriteRaw(p, n); }
	LTRESULT WriteHString(HSTRING h)				{ W()->WriteHString(h); return LT_OK; }
	LTRESULT WriteObject(HOBJECT h)					{ W()->WriteObject(h); return LT_OK; }
	uint8		ReadByte()							{ return R()->ReadByte(); }
	uint16		ReadWord()							{ return R()->ReadWord(); }
	uint32		ReadDWord()							{ return R()->ReadDWord(); }
	float		ReadFloat()							{ return R()->ReadFloat(); }
	LTVector	ReadVector()						{ return R()->ReadVector(); }
	LTRotation	ReadRotation()						{ return R()->ReadRotation(); }
	LTVector	ReadCompVector()					{ return R()->ReadCompVector(); }
	LTVector	ReadCompPos()						{ return R()->ReadCompPos(); }
	LTRotation	ReadCompRotation()					{ return R()->ReadCompRotation(); }
	HSTRING		ReadHString()						{ return R()->ReadHString(); }
	HOBJECT		ReadObject()						{ return R()->ReadObject(); }
	LTRESULT ReadByteFL(uint8 &n)					{ return R()->ReadByteFL(n); }
	LTRESULT ReadWordFL(uint16 &n)					{ return R()->ReadWordFL(n); }
	LTRESULT ReadDWordFL(uint32 &n)					{ return R()->ReadDWordFL(n); }
	LTRESULT ReadFloatFL(float &f)					{ return R()->ReadFloatFL(f); }
	LTRESULT ReadVectorFL(LTVector &v)				{ return R()->ReadVectorFL(v); }
	LTRESULT ReadRotationFL(LTRotation &r)			{ return R()->ReadRotationFL(r); }
	LTRESULT ReadRawFL(void *p, uint32 n)			{ return R()->ReadRawFL(p, n); }
	LTRESULT ReadHStringFL(HSTRING &h)				{ return R()->ReadHStringFL(h); }
	LTRESULT ReadStringFL(char *p, uint32 n)		{ return R()->ReadStringFL(p, n); }
	LTRESULT ReadHStringAsStringFL(char *p, uint32 n)	{ return R()->ReadHStringAsStringFL(p, n); }
	LTRESULT ReadObjectFL(HOBJECT &h)				{ return R()->ReadObjectFL(h); }
	// LT2.5's message length and read position, getters whose results Die Hard discards.
	// The view cannot tell a reader from a writer, so both answer 0.
	LTRESULT GetLength()						{ return 0; }
	LTRESULT GetPos()						{ return 0; }
};

// The game client shell is an LT2 shell. IClientShellStub is the engine's base for what Jupiter's IClientShell
// adds. This base takes the three Jupiter forms whose signatures drifted, final, and calls the LT2 forms Die
// Hard's class overrides. It also answers the name Jupiter's interface database asks for.
#include "iclientshell.h"
class DHPortClientShell : public IClientShellStub
{
public:
	virtual const char *_InterfaceImplementation() { return "CGameClientShell"; }

	// LT2's forms, which Die Hard's CGameClientShell overrides
	virtual void OnMessage(uint8 messageID, HMESSAGEREAD hMessage) {}
	// LT2.5's load progress hook, which Jupiter does not have, declared here so the glue reaches Die Hard's override.
	// dwParam is pointer sized, because type 6 passes a string.
	virtual LTRESULT OnLoadProgress(int nType, uintptr_t dwParam) { return LT_OK; }
	virtual void PreLoadWorld(char *pWorldName) {}
	virtual LTRESULT OnObjectMove(HLOCALOBJ hObj, LTBOOL bTeleport, LTVector *pNewPos) { return LT_OK; }

	// Jupiter's forms. The id is the message's first byte, and LT2Compat's own records, light animations, are taken
	// first, as in NOLF's shell.
	void OnMessage(ILTMessage_Read *pMessage) override final
	{
		if (!pMessage)
			return;
		uint8 messageID = pMessage->Readuint8();
		if (LT2Compat_ClientMessage(messageID, pMessage))
			return;
		OnMessage(messageID, pMessage);
	}
	// LT2 took a writable name; Die Hard copies out of it.
	void PreLoadWorld(const char *pWorldName) override final { PreLoadWorld(const_cast<char *>(pWorldName)); }
	LTRESULT OnObjectMove(HLOCALOBJ hObj, bool bTeleport, LTVector *pNewPos) override final
		{ return OnObjectMove(hObj, (LTBOOL)(bTeleport ? LTTRUE : LTFALSE), pNewPos); }
};
#define IClientShell DHPortClientShell

// MSVC's forced inline, and GCC's equivalent, which also keeps the function local to each unit
#ifndef _WIN32
#define __forceinline inline __attribute__((always_inline))
#endif


// A temporary as an lvalue, as in dh_port.h
template <class T> inline T& DHPort_LValue(T&& t) { return t; }



// LT2.5 called a node control callback with (hObj, hNode, pGlobalMat, pUser), and Jupiter passes one
// NodeControlData. NOLF's NodeController.cpp hands m_pNodeTransform to the unchanged handler, and so does this.
template <void (*F)(HOBJECT, HMODELNODE, LTMatrix *, void *)>
void DH_NodeControlThunk(const NodeControlData &d, void *pUser)
{
	F(d.m_hModel, d.m_hNode, d.m_pNodeTransform, pUser);
}

// HUD scaling
#include "dh_port_hudscale.h"

#endif // __DH_PORT_CLIENT_H__
