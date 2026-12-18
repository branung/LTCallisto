
#ifndef __SPRINKLES_H__
#define __SPRINKLES_H__


#include "ltengineobjects.h"
#include "SharedFXStructs.h"


	class Sprinkles : public LT2BaseClass
	{
	public:

						Sprinkles();
		virtual			~Sprinkles();

        virtual uint32  EngineMessageFn(uint32 messageID, void *pData, LTFLOAT fData);

		void			OnPreCreate(ObjectCreateStruct *pStruct);
		void			OnInitialUpdate();
		void			DoUpdate();


	public:

		SPRINKLESCREATESTRUCT m_SprinkleStruct;
	};


#endif

