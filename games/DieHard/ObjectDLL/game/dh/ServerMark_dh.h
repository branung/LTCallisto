// Die Hard's CServerMark, shared by the units that call it

#ifndef __SERVERMARK_DH_H__
#define __SERVERMARK_DH_H__

#include "ltengineobjects.h"

struct CLIENTWEAPONFX;

class CServerMark : public BaseClass
{
	public :

		CServerMark() : BaseClass(OT_SPRITE) {}
		virtual ~CServerMark();

		void Setup(CLIENTWEAPONFX & theStruct);
		void RemoveMark();

		static void RemoveAllMarks();

	protected :

        uint32 EngineMessageFn(uint32 messageID, void *pData, LTFLOAT fData);
};

#endif
