// Die Hard's copy of NOLF's VolumeBrushTypes.h, with changes marked DIEHARD:

// ----------------------------------------------------------------------- //
//
// MODULE  : VolumeBrushTypes.h
//
// PURPOSE : VolumeBrushTypes definition
//
// CREATED : 2/16/98
//
// ----------------------------------------------------------------------- //

#ifndef __VOLUME_BRUSH_TYPES_H__
#define __VOLUME_BRUSH_TYPES_H__

#include "VolumeBrush.h"

// DIEHARD: no LiquidFilterFn.


class Water : public VolumeBrush
{
	public:

		Water() : VolumeBrush()
		{
			m_eContainerCode = CC_WATER;
			m_dwFlags |= FLAG_RAYHIT;
		}
};

// DIEHARD: new. A volume that rides on a TrackObject.
// UsedForAI and UsedForPlayer are bits 0 and 1 of GetUsedFlags.
class ElevatorVB : public VolumeBrush
{
	public:

		ElevatorVB() : VolumeBrush()
		{
			m_hTrackObject		= LTNULL;
			m_eContainerCode	= (ContainerCode)15;
			m_vTrackOffset.Init();
		}

		// Where hObj stands on the elevator, if it does
		LTBOOL GetStandPos(HOBJECT hObj, IntersectInfo* pInfo);
		// For DHPort_ReadVolume
		HOBJECT		DHPort_TrackObject() const { return m_hTrackObject; }
		LTVector	DHPort_TrackOffset() const { return m_vTrackOffset; }

	protected:

		virtual LTBOOL DH_SetProps(DHPropList* pPropList);
        virtual void Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags);
        virtual void Load(HMESSAGEREAD hRead, uint32 dwLoadFlags);
		virtual uint32 GetUsedFlags() { return m_dwUsedFlags; }
		virtual void ReadProp(ObjectCreateStruct *pStruct);

		uint8		m_bf8;				// the raw save block begins after it
		LTVector	m_vTrackOffset;
		HOBJECT		m_hTrackObject;
		uint32		m_dwUsedFlags;
		uint32		m_dw110;
};

class Ice : public VolumeBrush
{
	public:

		Ice() : VolumeBrush()
		{
			m_eContainerCode = CC_ICE;
			m_dwFlags |= FLAG_RAYHIT;
		}
};

class CorrosiveFluid : public VolumeBrush
{
	public:

		CorrosiveFluid() : VolumeBrush()
		{
			m_eContainerCode = CC_CORROSIVE_FLUID;
			m_dwFlags |= FLAG_RAYHIT;
		}
};

class FreezingWater : public VolumeBrush
{
	public:

		FreezingWater() : VolumeBrush()
		{
			m_eContainerCode = CC_FREEZING_WATER;
			m_dwFlags |= FLAG_RAYHIT;
		}
};

class PoisonGas : public VolumeBrush
{
	public:

		PoisonGas() : VolumeBrush()
		{
			m_eContainerCode = CC_POISON_GAS;
		}
};

class Electricity : public VolumeBrush
{
	public:

		Electricity() : VolumeBrush()
		{
			m_eContainerCode = CC_ELECTRICITY;
		}
};

class EndlessFall : public VolumeBrush
{
	public:

		EndlessFall() : VolumeBrush()
		{
			m_eContainerCode = CC_ENDLESS_FALL;
		}
};

class Wind : public VolumeBrush
{
	public:

		Wind() : VolumeBrush()
		{
			m_eContainerCode = CC_WIND;
		}
};

class ColdAir : public VolumeBrush
{
	public:

		ColdAir() : VolumeBrush()
		{
			m_eContainerCode = CC_COLDAIR;
		}
};

class Filter : public VolumeBrush
{
	public:

		Filter() : VolumeBrush()
		{
			m_eContainerCode = CC_FILTER;
		}
};

class SafteyNet : public VolumeBrush
{
	public:

		SafteyNet() : VolumeBrush()
		{
			m_eContainerCode = CC_SAFTEY_NET;
		}
};

class Ladder : public VolumeBrush
{
	public:

		Ladder() : VolumeBrush()
		{
			m_eContainerCode = CC_LADDER;
		}

	protected:

		// DIEHARD: empty, where NOLF's tells the character it is on a ladder
		virtual void UpdatePhysics(ContainerPhysics* pCPStruct) {}
};

class Weather : public VolumeBrush
{
	public:

		Weather() : VolumeBrush()
		{
			m_eContainerCode = CC_WEATHER;
			m_dwWeatherFlags = 0;
			m_fViewDist		 = 1000.0f;
		}

	protected:

		virtual void UpdatePhysics(ContainerPhysics* pCPStruct) {}

		virtual void ReadProp(ObjectCreateStruct *pStruct);
		virtual void WriteSFXMsg(HMESSAGEWRITE hMessage);

		// DIEHARD: Save and Load add one raw block
        virtual void Save(HMESSAGEWRITE hWrite, uint32 dwSaveFlags);
        virtual void Load(HMESSAGEREAD hRead, uint32 dwLoadFlags);

	private:

		uint8	m_bf8;					// DIEHARD: the raw block begins after it
        uint32  m_dwWeatherFlags;
        LTFLOAT  m_fViewDist;
		uint32	m_dw104;
};


// The volume fields the player's container scan reads, copied by name because x64 moves the offsets.
// The track fields are ElevatorVB's, read for a volume whose code is 0xf.
struct DHPortVolumeCopy
{
	uint32		GetUsedFlags() { return m_dwUsedFlags; }
	LTVector	GetCurrent() const { return m_vCurrent; }
	LTVector	GetFogColor() const { return m_vFogColor; }

	uint32		m_dwUsedFlags;
	LTVector	m_vCurrent;
	LTFLOAT		m_fViscosity;
	LTFLOAT		m_fFriction;
	LTFLOAT		m_fGravity;
	int			m_eContainerCode;
	LTBOOL		m_bHidden;
	LTVector	m_vFogColor;
	LTVector	m_vDHfc;
	HOBJECT		m_hDH108;
};
void DHPort_ReadVolume(void* pObject, DHPortVolumeCopy* pOut);

#endif // __VOLUME_BRUSH_TYPES_H__