// LithTech 2.5's message methods, which Die Hard calls on a message handle, as inline members of Jupiter's
// ILTMessage_Read and ILTMessage_Write. They use LT2Compat's encodings, and LT2.5's raw lengths in bytes.
// Included before anything includes iltmessage.h.

#ifndef __DH_LTMESSAGE_H__
#define __DH_LTMESSAGE_H__

#define LTMESSAGE_WRITE_PORT_MEMBERS \
	LTRESULT WriteByte(uint8 nVal)					{ Writeuint8(nVal); return LT_OK; } \
	LTRESULT WriteWord(uint16 nVal)					{ Writeuint16(nVal); return LT_OK; } \
	LTRESULT WriteDWord(uint32 nVal)				{ Writeuint32(nVal); return LT_OK; } \
	LTRESULT WriteFloat(float fVal)					{ Writefloat(fVal); return LT_OK; } \
	LTRESULT WriteVector(const LTVector &vVal)		{ WriteLTVector(vVal); return LT_OK; } \
	LTRESULT WriteCompVector(const LTVector &vVal)	{ WriteCompLTVector(vVal); return LT_OK; } \
	LTRESULT WriteRotation(const LTRotation &rVal)	{ WriteLTRotation(rVal); return LT_OK; } \
	LTRESULT WriteCompRotation(const LTRotation &rVal)	{ WriteCompLTRotation(rVal); return LT_OK; } \
	LTRESULT WriteRaw(const void *pData, uint32 nBytes)	{ WriteData(pData, nBytes * 8); return LT_OK; } \
	void WriteMessage(const ILTMessage_Read &cMsg)	{ WriteMessage(&cMsg); }

#define LTMESSAGE_READ_PORT_MEMBERS \
	LTRESULT ReadByteFL(uint8 &nVal)				{ nVal = Readuint8(); return LT_OK; } \
	LTRESULT ReadWordFL(uint16 &nVal)				{ nVal = Readuint16(); return LT_OK; } \
	LTRESULT ReadDWordFL(uint32 &nVal)				{ nVal = Readuint32(); return LT_OK; } \
	LTRESULT ReadFloatFL(float &fVal)				{ fVal = Readfloat(); return LT_OK; } \
	LTRESULT ReadStringFL(char *pDest, uint32 nMax)	{ ReadString(pDest, nMax); return LT_OK; } \
	LTRESULT ReadHStringFL(HSTRING &hVal)			{ hVal = ReadHString(); return LT_OK; } \
	LTRESULT ReadHStringAsStringFL(char *pDest, uint32 nMax)	{ ReadHStringAsString(pDest, nMax); return LT_OK; } \
	LTRESULT ReadRawFL(void *pData, uint32 nBytes)	{ ReadData(pData, nBytes * 8); return LT_OK; } \
	LTRESULT ReadVectorFL(LTVector &vVal)			{ vVal = ReadLTVector(); return LT_OK; } \
	LTRESULT ReadCompVectorFL(LTVector &vVal)		{ vVal = ReadCompLTVector(); return LT_OK; } \
	LTRESULT ReadCompPosFL(LTVector &vVal)			{ vVal = ReadCompPos(); return LT_OK; } \
	LTRESULT ReadRotationFL(LTRotation &rVal)		{ rVal = ReadLTRotation(); return LT_OK; } \
	LTRESULT ReadCompRotationFL(LTRotation &rVal)	{ rVal = ReadCompLTRotation(); return LT_OK; } \
	LTRESULT ReadObjectFL(HOBJECT &hVal)			{ hVal = ReadObject(); return LT_OK; } \
	LTRESULT ReadMessageFL(ILTMessage_Read *&pMsg)	{ pMsg = ReadMessage(); return LT_OK; } \
	uint8		ReadByte()			{ return Readuint8(); } \
	uint16		ReadWord()			{ return Readuint16(); } \
	uint32		ReadDWord()			{ return Readuint32(); } \
	float		ReadFloat()			{ return Readfloat(); } \
	LTVector	ReadVector()		{ return ReadLTVector(); } \
	LTVector	ReadCompVector()	{ return ReadCompLTVector(); } \
	LTRotation	ReadRotation()		{ return ReadLTRotation(); } \
	LTRotation	ReadCompRotation()	{ return ReadCompLTRotation(); }

#endif // __DH_LTMESSAGE_H__
