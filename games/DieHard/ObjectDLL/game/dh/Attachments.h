// (c) 1997-2000 Monolith Productions, Inc.  All Rights Reserved

#ifndef __ATTACHMENTS_H__
#define __ATTACHMENTS_H__

#include "iaggregate.h"
#include "ltengineobjects.h"
#include "Weapons_dh.h"	// DIEHARD: Die Hard's CWeapons
#include "iobjectplugin.h"
#include "AttachButeMgr.h"

#define NO_ATTACHMENT	"<none>"

#define ADD_ATTACHMENTS_AGGREGATE() \
	PROP_DEFINEGROUP(Attachments, PF_GROUP6) \

#define ADD_HUMANATTACHMENTS_AGGREGATE() \
	ADD_ATTACHMENTS_AGGREGATE() \
		ADD_STRINGPROP_FLAG(LeftHand,	NO_ATTACHMENT,		PF_GROUP6|PF_STATICLIST) \
		ADD_STRINGPROP_FLAG(RightHand,	NO_ATTACHMENT,		PF_GROUP6|PF_STATICLIST) \
		ADD_STRINGPROP_FLAG(Head,		NO_ATTACHMENT,		PF_GROUP6|PF_STATICLIST) \
		ADD_STRINGPROP_FLAG(Eyes,		NO_ATTACHMENT,		PF_GROUP6|PF_STATICLIST) \
		ADD_STRINGPROP_FLAG(Nose,		NO_ATTACHMENT,		PF_GROUP6|PF_STATICLIST) \
		ADD_STRINGPROP_FLAG(Chin,		NO_ATTACHMENT,		PF_GROUP6|PF_STATICLIST) \
		ADD_STRINGPROP_FLAG(Back,		NO_ATTACHMENT,		PF_GROUP6|PF_STATICLIST) \
		ADD_STRINGPROP_FLAG(LeftFoot,	NO_ATTACHMENT,		PF_GROUP6|PF_STATICLIST) \
		ADD_STRINGPROP_FLAG(RightFoot,	NO_ATTACHMENT,		PF_GROUP6|PF_STATICLIST) \
		ADD_STRINGPROP_FLAG(Motorcycle,	NO_ATTACHMENT,		PF_GROUP6|PF_STATICLIST) \
		ADD_STRINGPROP_FLAG(Snowmobile,	NO_ATTACHMENT,		PF_GROUP6|PF_STATICLIST) \

#define ADD_PLAYERATTACHMENTS_AGGREGATE() \
	ADD_HUMANATTACHMENTS_AGGREGATE() \

#define ADD_VEHICLEATTACHMENTS_AGGREGATE() \
	ADD_ATTACHMENTS_AGGREGATE() \
		ADD_STRINGPROP_FLAG(Driver,		NO_ATTACHMENT,		PF_GROUP6|PF_STATICLIST) \

#define ADD_HELICOPTERATTACHMENTS_AGGREGATE() \
	ADD_VEHICLEATTACHMENTS_AGGREGATE() \
		ADD_STRINGPROP_FLAG(Driver,			"Helicopter Window",	PF_GROUP6|PF_STATICLIST) \
		ADD_STRINGPROP_FLAG(FrontBelly,		NO_ATTACHMENT,			PF_GROUP6|PF_STATICLIST) \
		ADD_STRINGPROP_FLAG(RearBelly,		NO_ATTACHMENT,			PF_GROUP6|PF_STATICLIST) \
		ADD_STRINGPROP_FLAG(RightSkid,		NO_ATTACHMENT,			PF_GROUP6|PF_STATICLIST) \
		ADD_STRINGPROP_FLAG(LeftSkid,		NO_ATTACHMENT,			PF_GROUP6|PF_STATICLIST) \
		ADD_STRINGPROP_FLAG(RightGunner,	NO_ATTACHMENT,			PF_GROUP6|PF_STATICLIST) \
		ADD_STRINGPROP_FLAG(TopRotor,		NO_ATTACHMENT,			PF_GROUP6|PF_STATICLIST) \
		ADD_STRINGPROP_FLAG(BackRotor,		NO_ATTACHMENT,			PF_GROUP6|PF_STATICLIST) \

#define ADD_ANIMALATTACHMENTS_AGGREGATE() \
	ADD_ATTACHMENTS_AGGREGATE() \

#define ADD_SHARKATTACHMENTS_AGGREGATE() \
	ADD_ANIMALATTACHMENTS_AGGREGATE() \
		ADD_STRINGPROP_FLAG(Mouth,			"Shark Bite",			PF_GROUP6|PF_STATICLIST) \

#define MAX_ATTACHMENT_POSITIONS		16

#define ATTACHMENT_TYPE_PROP			0
#define ATTACHMENT_TYPE_OBJECT			1
#define ATTACHMENT_TYPE_WEAPON			100 // not directly specifiable in butes file

#define ATTACHMENTS_TYPE_HUMAN			100
#define ATTACHMENTS_TYPE_PLAYER			200
#define ATTACHMENTS_TYPE_ANIMAL			300
#define ATTACHMENTS_TYPE_SHARK			310
#define ATTACHMENTS_TYPE_VEHICLE		400
#define ATTACHMENTS_TYPE_HELICOPTER		410

class CHHWeaponModel;
class Prop;
class Body;
class CAttachmentPosition;

class CAttachment
{
	public :

		// Create/Destroy

		static CAttachment* Create(uint32 nAttachmentType);
		static void Destroy(CAttachment* pAttachment);

		// Ctors/dtors/etc

		// DIEHARD: the constructor is inline
		CAttachment()
		{
		    m_hModel        = LTNULL;
		    m_hObject       = LTNULL;
			m_nAttachmentID	= -1;
		}
		virtual ~CAttachment();

		// DIEHARD: inline
		virtual void Init(HOBJECT hObject, HOBJECT hModel, int nAttachmentID)
		{
			m_hObject = hObject;
			m_hModel = hModel;
			m_nAttachmentID = nAttachmentID;
		}

		// Methods

		virtual void CreateSpawnString(char* szSpawn) = 0;

		// DIEHARD: no HandleProjectileImpact, Save or Load

		// Engine stuff

		virtual uint32 ObjectMessageFn(LPBASECLASS pObject, HOBJECT hSender, uint32 messageID, HMESSAGEREAD hRead) { return 0; }

		// Simple accessors

		HOBJECT GetObject() { return m_hObject; }
		HOBJECT GetModel() { return m_hModel; }
		int GetID() { return m_nAttachmentID; }

		virtual uint32 GetType() = 0;

	protected :

		int				m_nAttachmentID;	// The ID in the attachments butes file.
		HOBJECT			m_hObject;			// The object we're attaching to
		HOBJECT			m_hModel;			// The engine object handle to the attachment.
};

class CAttachmentProp : public CAttachment
{
	public :

		// Methods

		void CreateSpawnString(char* szSpawn);

		// Simple accessors

		uint32 GetType() { return ATTACHMENT_TYPE_PROP; }
};

class CAttachmentObject : public CAttachment
{
	public :

		// Methods

		void CreateSpawnString(char* szSpawn);

		// Simple accessors

		uint32 GetType() { return ATTACHMENT_TYPE_OBJECT; }
};

class CAttachmentWeapon : public CAttachment
{
	public :

		// Ctors/dtors/etc

		// DIEHARD: inline, and only the two Inits, so no weapon is obtained or selected here
		void Init(HOBJECT hObject, HOBJECT hWeaponModel, int nAttachmentID, int nWeaponID, int nAmmoID)
		{
			CAttachment::Init(hObject, hWeaponModel, nAttachmentID);
			m_Weapons.Init(hObject, hWeaponModel);
		}

		// Methods

		void CreateSpawnString(char* szSpawn);

		// Engine stuff

		uint32 ObjectMessageFn(LPBASECLASS pObject, HOBJECT hSender, uint32 messageID, HMESSAGEREAD hRead);

		// Simple accessors

		uint32 GetType() { return ATTACHMENT_TYPE_WEAPON; }
		CWeapons* GetWeapons() { return &m_Weapons; }

	protected :

		CWeapons	m_Weapons;			// The weapons aggregate for this weapon attachment
};

class CAttachmentPosition
{
	public :

		// Ctors/dtors/etc

		// DIEHARD: inline
		CAttachmentPosition()
		{
		    m_szName = LTNULL;
		    m_hstrAttachmentName = LTNULL;
		    m_pAttachment = LTNULL;
		}
		~CAttachmentPosition();

		// Engine stuff

		uint32 ObjectMessageFn(LPBASECLASS pObject, HOBJECT hSender, uint32 messageID, HMESSAGEREAD hRead);

		void Save(HMESSAGEWRITE hWrite);
		void Load(HMESSAGEREAD hRead);

		// Remove

		void RemoveWeapon();

		// Simple accessors

		void SetAttachment(CAttachment* pAttachment) { m_pAttachment = pAttachment; }
		CAttachment* GetAttachment() { return m_pAttachment; }
		LTBOOL HasAttachment() { return !!m_pAttachment; }

		const char* GetName() { return m_szName; }
		void SetName(const char* szName) { m_szName = szName; }

		void SetAttachmentName(HSTRING hstrAttachmentName) { m_hstrAttachmentName = hstrAttachmentName; }
		HSTRING GetAttachmentName() { return m_hstrAttachmentName; }
		LTBOOL HasAttachmentName() { return !!m_hstrAttachmentName; }

	protected :

		// DIEHARD: CAttachments::ObjectMessageFn reads the members directly
		friend class CAttachments;

		const char*		m_szName;				// The name of the position. Assumes pointing to a const global string.
		HSTRING			m_hstrAttachmentName;	// The name of an attachment specified at this position
		CAttachment*	m_pAttachment;			// The attachment, if any, on this position
};

// The aggregate base is LT2Aggregate, because Jupiter's IAggregate::ObjectMessageFn has no message ID.
// LT2BaseClass hands each aggregate the LT2 shaped call through LT2Aggregate's vtable.
#define DH_ATTACHMENTS_BASE	LT2Aggregate

class CAttachments : public DH_ATTACHMENTS_BASE
{
	public :

		// Create/Destroy

		static CAttachments* Create(uint32 nAttachmentsType);
		static void Destroy(CAttachments* pAttachments);

		// Ctors/dtors/etc

		// DIEHARD: inline, with an implicit destructor
		CAttachments() : DH_ATTACHMENTS_BASE()
		{
		    m_hObject = LTNULL;

			m_cAttachmentPositions = 0;

			m_cWeapons = 0;
			m_cObjects = 0;
			m_cProps = 0;
		}

		int EnumerateWeapons(CWeapon** apWeapons, CAttachmentPosition** apAttachmentPositions, int cMaxWeapons);
		int EnumerateProps(Prop** apProps, CAttachmentPosition** apAttachmentPositions, int cMaxProps);
		int EnumerateObjects(LPBASECLASS* apObjects, CAttachmentPosition** apAttachmentPositions, int cMaxObjects);

		LTBOOL HasWeapons() { return m_cWeapons > 0; }
		LTBOOL HasProps() { return m_cProps > 0; }
		LTBOOL HasObjects() { return m_cObjects > 0; }

		void GetInfiniteAmmo();

		// DIEHARD: the virtuals in Die Hard's order, with no HandleProjectileImpact, Save or Load
		virtual void HandleDeath();

		virtual void ReInit(HOBJECT hObject);

		void ResetRequirements();

		virtual void Attach(const char* szAttachmentPosition, const char* szAttachment);
		virtual void Detach(const char* szAttachmentPosition);

		// Simple accessors

		virtual uint32 GetType() = 0;

		// DIEHARD: Init takes the object
		virtual void Init(LPBASECLASS pObject);

	protected :

		// Engine message functions

		uint32 EngineMessageFn(LPBASECLASS pObject, uint32 messageID, void *pData, LTFLOAT lData);
		uint32 ObjectMessageFn(LPBASECLASS pObject, HOBJECT hSender, uint32 messageID, HMESSAGEREAD hRead);

		// Methods

		virtual void	Update();

		virtual void	CreateAttachment(CAttachmentPosition *pAttachmentPosition);
        void            CreateWeaponAttachment(CAttachmentPosition *pAttachmentPosition, const char* szAttachmentName, uint8 nWeaponID, uint8 nAmmoID);
		void			CreateObjectAttachment(CAttachmentPosition *pAttachmentPosition, int nAttachmentID);
		void			CreatePropAttachment(CAttachmentPosition *pAttachmentPosition, int nAttachmentID);

		// DIEHARD: empty. HandleDeath calls it with (position, TRUE).
		virtual void	DetachPosition(CAttachmentPosition* pAttachmentPosition, LTBOOL bDeath) {}

		// Handlers

		virtual void	HandleTrigger(LPBASECLASS pObject, HOBJECT hSender, HMESSAGEREAD hRead);

		// Engine stuff

		virtual LTBOOL	ReadProp(LPBASECLASS pObject, ObjectCreateStruct *pInfo);

	protected :

		HOBJECT					m_hObject;	// The object I'm associated with
		CAttachmentPosition*	m_apAttachmentPositions[MAX_ATTACHMENT_POSITIONS];		// Array of pointers to attachment positions
		int						m_cAttachmentPositions;									// This should equal the size of the arrow below
		int						m_cWeapons;												// A count of our weapon attachments
		int						m_cObjects;												// A count of our Object attachments
		int						m_cProps;												// A count of our Prop attachments
};

class CHumanAttachments : public CAttachments
{
	public :

		// Ctor/dtor/etc

		CHumanAttachments();

		// Handlers

		void HandleCheatBigGuns();

		// Simple accessors

		CAttachmentPosition& GetRightHand() { return m_RightHand; }
		CAttachmentPosition& GetBack() { return m_Back; }

		uint32 GetType() { return ATTACHMENTS_TYPE_HUMAN; }

	protected :

		CAttachmentPosition		m_LeftHand;			// Our attachment positions...
		CAttachmentPosition		m_RightHand;
		CAttachmentPosition		m_Head;
		CAttachmentPosition		m_Eyes;
		CAttachmentPosition		m_Nose;
		CAttachmentPosition		m_Chin;
		CAttachmentPosition		m_Back;
		// DIEHARD: seven positions
};

class CPlayerAttachments : public CHumanAttachments
{
	public :

		// Ctors/dtors/etc

		CPlayerAttachments();
		// DIEHARD: a second constructor names the right hand position and arms it with the same string
		CPlayerAttachments(const char* szRightHand);

		// DIEHARD: overridden, forwarding to the base
		void HandleDeath();

		// Weapons aggregate methods

        inline CWeapon* GetWeapon(uint8 nWeaponId)
		{
			CAttachmentWeapon* pAttachmentWeapon = GetDefaultAttachmentWeapon();
			if ( pAttachmentWeapon )
			{
				return pAttachmentWeapon->GetWeapons()->GetWeapon(nWeaponId);
			}
			else
			{
				return NULL;
			}
		}

		inline CWeapon* GetWeapon()
		{
			CAttachmentWeapon* pAttachmentWeapon = GetDefaultAttachmentWeapon();
			if ( pAttachmentWeapon )
			{
				return pAttachmentWeapon->GetWeapons()->GetCurWeapon();
			}
			else
			{
				return NULL;
			}
		}

		inline int GetAmmoCount(int iAmmoType)
		{
			CAttachmentWeapon* pAttachmentWeapon = GetDefaultAttachmentWeapon();
			if ( pAttachmentWeapon )
			{
				return pAttachmentWeapon->GetWeapons()->GetAmmoCount(iAmmoType);
			}
			else
			{
				return 0;
			}
		}

		inline void DeselectWeapon()
		{
			CAttachmentWeapon* pAttachmentWeapon = GetDefaultAttachmentWeapon();
			if ( pAttachmentWeapon )
			{
				pAttachmentWeapon->GetWeapons()->DeselectCurWeapon();
			}
		}

		inline void ChangeWeapon(int nWeaponID)
		{
			CAttachmentWeapon* pAttachmentWeapon = GetDefaultAttachmentWeapon();
			if ( pAttachmentWeapon )
			{
				pAttachmentWeapon->GetWeapons()->ChangeWeapon(nWeaponID);
			}
		}

		inline void ObtainWeapon(int nWeaponID, int nAmmoID = AMMO_DEFAULT_ID,
            int nDefaultAmmo = -1, LTBOOL bNotifyClient=LTFALSE)
		{
			CAttachmentWeapon* pAttachmentWeapon = GetDefaultAttachmentWeapon();
			if ( pAttachmentWeapon )
			{
				pAttachmentWeapon->GetWeapons()->ObtainWeapon(nWeaponID, nAmmoID, nDefaultAmmo, bNotifyClient);
			}
		}

		inline void AddAmmo(int nAmmoId, int nAmount)
		{
			CAttachmentWeapon* pAttachmentWeapon = GetDefaultAttachmentWeapon();
			if ( pAttachmentWeapon )
			{
				pAttachmentWeapon->GetWeapons()->AddAmmo(nAmmoId, nAmount);
			}
		}

		// DIEHARD: both hands, the right's weapons and then the left's. NOLF's resets the right hand only.
		inline void ResetAllWeapons()
		{
			CAttachmentWeapon* pAttachmentWeapon = GetDefaultAttachmentWeapon();
			if ( pAttachmentWeapon )
			{
				pAttachmentWeapon->GetWeapons()->Reset();
			}

			pAttachmentWeapon = (CAttachmentWeapon*)m_LeftHand.GetAttachment();
			if ( pAttachmentWeapon )
			{
				pAttachmentWeapon->GetWeapons()->Reset();
			}
		}

		// Handlers

		void HandleCheatFullAmmo();
		void HandleCheatFullWeapon();
		void HandleCheatFullMods();

		// Simple accessors

		uint32 GetType() { return ATTACHMENTS_TYPE_PLAYER; }

		// Used by aiglue_dh.cpp: the AI's second weapon is the left hand's

		inline CAttachmentWeapon* GetLeftAttachmentWeapon()
		{
			return (CAttachmentWeapon*)m_LeftHand.GetAttachment();
		}

		inline CWeapon* GetLeftWeapon()
		{
			CAttachmentWeapon* pAttachmentWeapon = GetLeftAttachmentWeapon();
			if ( pAttachmentWeapon )
			{
				return pAttachmentWeapon->GetWeapons()->GetCurWeapon();
			}
			else
			{
				return NULL;
			}
		}

		inline void ChangeLeftWeapon(int nWeaponID)
		{
			CAttachmentWeapon* pAttachmentWeapon = GetLeftAttachmentWeapon();
			if ( pAttachmentWeapon )
			{
				pAttachmentWeapon->GetWeapons()->ChangeWeapon(nWeaponID);
			}
		}

		inline void ObtainLeftWeapon(int nWeaponID, int nAmmoID = AMMO_DEFAULT_ID,
            int nDefaultAmmo = -1, LTBOOL bNotifyClient=LTFALSE)
		{
			CAttachmentWeapon* pAttachmentWeapon = GetLeftAttachmentWeapon();
			if ( pAttachmentWeapon )
			{
				pAttachmentWeapon->GetWeapons()->ObtainWeapon(nWeaponID, nAmmoID, nDefaultAmmo, bNotifyClient);
			}
		}

		inline void AddLeftAmmo(int nAmmoId, int nAmount)
		{
			CAttachmentWeapon* pAttachmentWeapon = GetLeftAttachmentWeapon();
			if ( pAttachmentWeapon )
			{
				pAttachmentWeapon->GetWeapons()->AddAmmo(nAmmoId, nAmount);
			}
		}

	public :	// DIEHARD: aiglue_dh.cpp reads the right hand's too

		inline CAttachmentWeapon* GetDefaultAttachmentWeapon()
		{
			return (CAttachmentWeapon*)m_RightHand.GetAttachment();
		}

};

class CVehicleAttachments : public CAttachments
{
	public :

		// Ctor/dtor/etc

		CVehicleAttachments();

		// Simple accessors

		uint32 GetType() { return ATTACHMENTS_TYPE_VEHICLE; }

	protected :

		CAttachmentPosition		m_Driver;
};

class CHelicopterAttachments : public CVehicleAttachments
{
	public :

		// Ctor/dtor/etc

		CHelicopterAttachments();

		// Simple accessors

		uint32 GetType() { return ATTACHMENTS_TYPE_HELICOPTER; }

	protected :

		CAttachmentPosition		m_FrontBelly;		// Our attchment positions...
		CAttachmentPosition		m_RearBelly;
		CAttachmentPosition		m_LeftSkid;
		CAttachmentPosition		m_RightSkid;
		CAttachmentPosition		m_RightGunner;
		CAttachmentPosition		m_TopRotor;
		CAttachmentPosition		m_BackRotor;
};

class CAnimalAttachments : public CAttachments
{
	public :

		// Ctor/dtor/etc

		CAnimalAttachments() {}

		// Simple accessors

		uint32 GetType() { return ATTACHMENTS_TYPE_ANIMAL; }
};


class CSharkAttachments : public CAnimalAttachments
{
	public :

		// Ctor/dtor/etc

		CSharkAttachments();

		// Simple accessors

		uint32 GetType() { return ATTACHMENTS_TYPE_SHARK; }

	protected :

		CAttachmentPosition		m_Mouth;
};

// DIEHARD: NOLF's DEdit plugins are left out

#endif // __ATTACHMENTS_H__