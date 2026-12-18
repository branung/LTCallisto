#ifndef __LT2_LTGUIMGR_H__
#define __LT2_LTGUIMGR_H__

/*!
    ltguimgr.h: LT2's own GUI umbrella, ahead of libs/LTGUIMgr on the include path because that is the later library.
    The .lib pragmas are dropped, and LTGUIFont.h supplies CLTGUIFont.
*/

#include "lithtech.h"
#include "iltclient.h"

#include "LithFontDefs.h"
#include "LTGUIFont.h"

// LT2's own, from lithshared/ltguimgr
#include "ltguicommandhandler.h"
#include "ltguictrl.h"
#include "ltguilistctrl.h"
#include "ltguifadecolorctrl.h"
#include "ltguifadeitemctrl.h"
#include "ltguitextitemctrl.h"
#include "ltguicolumntextctrl.h"
#include "ltguisliderctrl.h"
#include "ltguionoffctrl.h"
#include "ltguieditctrl.h"
#include "ltguicyclectrl.h"
#include "ltguimessagebox.h"

// ltguibitmapctrl.h and ltguiscrollbarctrl.h are left out, because NOLF uses neither

class CLTGUIMgr
{
public:
    CLTGUIMgr();
    virtual ~CLTGUIMgr();
};

#endif // __LT2_LTGUIMGR_H__
