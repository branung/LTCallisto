// CDoorKnob, a CProp with its own property list and nothing else. NOLF's DoorKnob is another class.

#include "prop_dh.h"

class CDoorKnob : public CProp
{
public:
	CDoorKnob() {}
};

BEGIN_CLASS(CDoorKnob)
	ADD_REALPROP_FLAG(HitPoints, 100.0f, 0x41)
	ADD_REALPROP_FLAG(MaxHitPoints, 100.0f, 0x41)
	ADD_REALPROP_FLAG(Armor, 0.0f, 0x41)
	ADD_REALPROP_FLAG(MaxArmor, 0.0f, 0x41)
	ADD_BOOLPROP_FLAG(CanHeal, LTFALSE, 0x41)
	ADD_BOOLPROP_FLAG(CanRepair, LTFALSE, 0x41)
	ADD_BOOLPROP_FLAG(CanDamage, LTFALSE, 0x41)
	ADD_BOOLPROP_FLAG(NeverDestroy, LTTRUE, 0x41)
	ADD_STRINGPROP_FLAG(Skin0, "", 0x1)
	ADD_STRINGPROP_FLAG(Skin1, "", 0x1)
	ADD_STRINGPROP_FLAG(Filename, "Props\\Models\\Door_handles\\DoorKnob_01R.ltb", 0x4014)
	ADD_STRINGPROP_FLAG(Skin, "Props\\Texturtes\\DoorKnob_01b.dtx", 0x4000)
	ADD_BOOLPROP_FLAG(Visible, LTTRUE, 0x1)
	ADD_BOOLPROP_FLAG(Gravity, LTFALSE, 0x1)
	ADD_BOOLPROP_FLAG(MoveToFloor, LTFALSE, 0x1)
	ADD_REALPROP_FLAG(Alpha, 1.0f, 0x1)
	ADD_BOOLPROP_FLAG(Additive, LTFALSE, 0x1)
	ADD_BOOLPROP_FLAG(Multiply, LTFALSE, 0x1)
END_CLASS_DEFAULT(CDoorKnob, CProp, LTNULL, LTNULL)

