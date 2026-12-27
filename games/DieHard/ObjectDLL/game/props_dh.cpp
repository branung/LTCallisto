// The property arrays of Die Hard's game classes, each its class's data only

#include "ltserverobj.h"

// CBomb
static PropDef _CBomb_Props__[] = {
	PropDef("\"__NOPROP__!!\"", 0, NOCOLOR, 0.0f, "", 0x0),
	PropDef("Filename", 0, NOCOLOR, 0.0f, "Weapons\\Models\\w_bomb.ltb", 0x4014),
	PropDef("Skin", 0, NOCOLOR, 0.0f, "Weapons\\Textures\\w_bomb.dtx", 0x4000),
	PropDef("Scale", 1, LTVector(1.0f, 1.0f, 1.0f), 0.0f, (char*)0, 0x0),
	PropDef("FadeIn", 5, NOCOLOR, (float)0, (char*)0, 0x1),
	PropDef("FadeOut", 5, NOCOLOR, (float)1, (char*)0, 0x0),
	PropDef("FadeTime", 3, NOCOLOR, 1.5f, "", 0x0),
	PropDef("FadeStayTime", 3, NOCOLOR, 10.0f, "", 0x0),
	PropDef("FXObjectName", 0, NOCOLOR, 0.0f, "", 0x2000),
	PropDef("UseDLightFX", 5, NOCOLOR, (float)0, (char*)0, 0x0),
	PropDef("UseScaleFX", 5, NOCOLOR, (float)1, (char*)0, 0x0),
	PropDef("MoveToFloor", 5, NOCOLOR, (float)0, (char*)0, 0x0),
	PropDef("ActiveSound", 0, NOCOLOR, 0.0f, "Weapons\\Sound\\bomb_beep.wav", 0x4000),
	PropDef("DetonateSound", 0, NOCOLOR, 0.0f, "Weapons\\Sound\\bomb_explode.wav", 0x4000),
	PropDef("DisarmSound", 0, NOCOLOR, 0.0f, "Weapons\\Sound\\bomb_disarm.wav", 0x4000),
	PropDef("Sound Radius", 3, NOCOLOR, 50.0f, "", 0x0),
	PropDef("LifeTime", 3, NOCOLOR, 60.0f, "", 0x0),
	PropDef("StartOn", 5, NOCOLOR, (float)0, (char*)0, 0x0),
};

// CHHWeaponModel
static PropDef _CHHWeaponModel_Props__[] = {
	PropDef("\"__NOPROP__!!\"", 0, NOCOLOR, 0.0f, "", 0x0),
};

// Nail
static PropDef _Nail_Props__[] = {
	PropDef("\"__NOPROP__!!\"", 0, NOCOLOR, 0.0f, "", 0x0),
};

// PickupItem
static PropDef _PickupItem_Props__[] = {
	PropDef("\"__NOPROP__!!\"", 0, NOCOLOR, 0.0f, "", 0x0),
	PropDef("Filename", 0, NOCOLOR, 0.0f, "", 0x4014),
	PropDef("Skin", 0, NOCOLOR, 0.0f, "", 0x4000),
	PropDef("Visible", 5, NOCOLOR, (float)1, (char*)0, 0x0),
	PropDef("Shadow", 5, NOCOLOR, (float)1, (char*)0, 0x0),
	PropDef("Solid", 5, NOCOLOR, (float)0, (char*)0, 0x1),
	PropDef("Gravity", 5, NOCOLOR, (float)0, (char*)0, 0x0),
	PropDef("MoveToFloor", 5, NOCOLOR, (float)1, (char*)0, 0x0),
	PropDef("PickupTriggerTarget", 0, NOCOLOR, 0.0f, "", 0x2000),
	PropDef("PickupTriggerMessage", 0, NOCOLOR, 0.0f, "", 0x0),
	PropDef("Rotate", 5, NOCOLOR, (float)0, (char*)0, 0x0),
	PropDef("Bounce", 5, NOCOLOR, (float)0, (char*)0, 0x0),
	PropDef("RespawnTime", 3, NOCOLOR, 10.0f, "", 0x0),
	PropDef("RespawnSound", 0, NOCOLOR, 0.0f, "Snd\\Powerups\\Respawn.wav", 0x4000),
	PropDef("PickupSound", 0, NOCOLOR, 0.0f, "Snd\\Powerups\\Pickup.wav", 0x4000),
};

// CProjectile
static PropDef _CProjectile_Props__[] = {
	PropDef("\"__NOPROP__!!\"", 0, NOCOLOR, 0.0f, "", 0x0),
};

// CGrenade
static PropDef _CGrenade_Props__[] = {
	PropDef("\"__NOPROP__!!\"", 0, NOCOLOR, 0.0f, "", 0x0),
};

// CSpear
static PropDef _CSpear_Props__[] = {
	PropDef("\"__NOPROP__!!\"", 0, NOCOLOR, 0.0f, "", 0x0),
};

// PropaneTank
static PropDef _PropaneTank_Props__[] = {
	PropDef("\"__NOPROP__!!\"", 0, NOCOLOR, 0.0f, "", 0x0),
	PropDef("ModelFile", 0, NOCOLOR, 0.0f, "Props\\Models\\Misc\\propane\\propane.ltb", 0x4014),
	PropDef("SkinFile", 0, NOCOLOR, 0.0f, "Props\\Textures\\Misc\\invalid.dtx", 0x4000),
	PropDef("Visible", 5, NOCOLOR, (float)1, (char*)0, 0x0),
	PropDef("Solid", 5, NOCOLOR, (float)1, (char*)0, 0x0),
};

// WeaponItem
static PropDef _WeaponItem_Props__[] = {
	PropDef("\"__NOPROP__!!\"", 0, NOCOLOR, 0.0f, "", 0x0),
	PropDef("Filename", 0, NOCOLOR, 0.0f, "", 0x4005),
	PropDef("Skin", 0, NOCOLOR, 0.0f, "", 0x4001),
	PropDef("Rotate", 5, NOCOLOR, (float)0, (char*)0, 0x1),
	PropDef("PickupSound", 0, NOCOLOR, 0.0f, "", 0x1),
	PropDef("RespawnTime", 3, NOCOLOR, 30.0f, "", 0x0),
	PropDef("WeaponType", 0, NOCOLOR, 0.0f, "", 0x20000),
	PropDef("AmmoAmount", 6, NOCOLOR, (float)-1, (char*)0, 0x0),
};

// CCharacter
static PropDef _CCharacter_Props__[] = {
	PropDef("\"__NOPROP__!!\"", 0, NOCOLOR, 0.0f, "", 0x0),
	PropDef("DamageProperties", 6, NOCOLOR, (float)0, (char*)0, 0x60),
	PropDef("Mass", 3, NOCOLOR, 30.0f, "", 0x40),
	PropDef("HitPoints", 3, NOCOLOR, 100.0f, "", 0x40),
	PropDef("MaxHitPoints", 3, NOCOLOR, 100.0f, "", 0x40),
	PropDef("Armor", 3, NOCOLOR, 100.0f, "", 0x40),
	PropDef("MaxArmor", 3, NOCOLOR, 100.0f, "", 0x40),
	PropDef("DamageTriggerCounter", 6, NOCOLOR, (float)0, (char*)0, 0x40),
	PropDef("DamageTriggerTarget", 0, NOCOLOR, 0.0f, "", 0x40),
	PropDef("DamageTriggerMessage", 0, NOCOLOR, 0.0f, "", 0x40),
	PropDef("DamageTriggerNumSends", 6, NOCOLOR, (float)1, (char*)0, 0x40),
	PropDef("DamagerMessage", 0, NOCOLOR, 0.0f, "", 0x40),
	PropDef("DeathTriggerTarget", 0, NOCOLOR, 0.0f, "", 0x40),
	PropDef("DeathTriggerMessage", 0, NOCOLOR, 0.0f, "", 0x40),
	PropDef("PlayerDeathTriggerTarget", 0, NOCOLOR, 0.0f, "", 0x40),
	PropDef("PlayerDeathTriggerMessage", 0, NOCOLOR, 0.0f, "", 0x40),
	PropDef("KillerMessage", 0, NOCOLOR, 0.0f, "", 0x40),
	PropDef("CanHeal", 5, NOCOLOR, (float)1, (char*)0, 0x40),
	PropDef("CanRepair", 5, NOCOLOR, (float)1, (char*)0, 0x40),
	PropDef("CanDamage", 5, NOCOLOR, (float)1, (char*)0, 0x40),
	PropDef("NeverDestroy", 5, NOCOLOR, (float)0, (char*)0, 0x40),
	PropDef("Attachments", 6, NOCOLOR, (float)0, (char*)0, 0x820),
	PropDef("ModelName", 0, NOCOLOR, 0.0f, "", 0x20000),
	PropDef("HitPoints", 3, NOCOLOR, -1.0f, "", 0x0),
	PropDef("MoveToFloor", 5, NOCOLOR, (float)1, (char*)0, 0x0),
	PropDef("ShowDeadBody", 3, NOCOLOR, -1.0f, "", 0x0),
	PropDef("SpawnItem", 0, NOCOLOR, 0.0f, "", 0x0),
	PropDef("HeadExtension", 0, NOCOLOR, 0.0f, "_head", 0x0),
};

// Clip
static PropDef _Clip_Props__[] = {
	PropDef("\"__NOPROP__!!\"", 0, NOCOLOR, 0.0f, "", 0x0),
	PropDef("Visible", 5, NOCOLOR, (float)0, (char*)0, 0x0),
	PropDef("Solid", 5, NOCOLOR, (float)1, (char*)0, 0x0),
	PropDef("Chromakey", 5, NOCOLOR, (float)0, (char*)0, 0x0),
};

// CDoor
static PropDef _CDoor_Props__[] = {
	PropDef("\"__NOPROP__!!\"", 0, NOCOLOR, 0.0f, "", 0x0),
	PropDef("Properties", 6, NOCOLOR, (float)0, (char*)0, 0x60),
	PropDef("Mass", 3, NOCOLOR, 10000.0f, "", 0x40),
	PropDef("StateFlags", 6, NOCOLOR, (float)0, (char*)0, 0x220),
	PropDef("ActivateTrigger", 5, NOCOLOR, (float)1, (char*)0, 0x200),
	PropDef("StartOpen", 5, NOCOLOR, (float)0, (char*)0, 0x200),
	PropDef("TriggerClose", 5, NOCOLOR, (float)1, (char*)0, 0x200),
	PropDef("RemainsOpen", 5, NOCOLOR, (float)1, (char*)0, 0x200),
	PropDef("ForceMove", 5, NOCOLOR, (float)0, (char*)0, 0x200),
	PropDef("Visible", 5, NOCOLOR, (float)1, (char*)0, 0x0),
	PropDef("Solid", 5, NOCOLOR, (float)1, (char*)0, 0x0),
	PropDef("Locked", 5, NOCOLOR, (float)0, (char*)0, 0x0),
	PropDef("Speed", 3, NOCOLOR, 200.0f, "", 0x0),
	PropDef("ClosingSpeed", 3, NOCOLOR, 0.0f, "", 0x0),
	PropDef("MoveDist", 3, NOCOLOR, 124.0f, "", 0x0),
	PropDef("Chromakey", 5, NOCOLOR, (float)0, (char*)0, 0x0),
	PropDef("Trigger", 5, NOCOLOR, (float)0, (char*)0, 0x0),
	PropDef("TiggerObject", 0, NOCOLOR, 0.0f, "", 0x2000),
	PropDef("TriggerMessage", 0, NOCOLOR, 0.0f, "", 0x0),
	PropDef("OpenWaitTime", 3, NOCOLOR, 0.0f, "", 0x0),
	PropDef("CloseWaitTime", 3, NOCOLOR, 0.0f, "", 0x0),
	PropDef("MoveDir", 1, LTVector(1.0f, 0.0f, 0.0f), 0.0f, (char*)0, 0x0),
	PropDef("SoundPos", 1, NOCOLOR, 0.0f, (char*)0, 0x0),
	PropDef("OpenSound", 0, NOCOLOR, 0.0f, "Snd\\Doors\\01wood_o.wav", 0x4000),
	PropDef("CloseSound", 0, NOCOLOR, 0.0f, "Snd\\Doors\\01wood_c.wav", 0x4000),
	PropDef("LockedSound", 0, NOCOLOR, 0.0f, "Snd\\Doors\\01Locked.wav", 0x4000),
	PropDef("LoopSounds", 5, NOCOLOR, (float)0, (char*)0, 0x0),
	PropDef("BoxPhysics", 5, NOCOLOR, (float)0, (char*)0, 0x0),
	PropDef("PortalName", 0, NOCOLOR, 0.0f, "", 0x0),
	PropDef("Attachments", 0, NOCOLOR, 0.0f, "", 0x0),
	PropDef("RemoveAttachments", 5, NOCOLOR, (float)1, (char*)0, 0x0),
	PropDef("CheckForPlayer", 5, NOCOLOR, (float)1, (char*)0, 0x0),
	PropDef("AttachDir", 1, LTVector(0.0f, 200.0f, 0.0f), 0.0f, (char*)0, 0x0),
	PropDef("SoundRadius", 3, NOCOLOR, 1000.0f, "", 0x2),
	PropDef("DoorLink", 0, NOCOLOR, 0.0f, "", 0x2000),
};

// CProp
static PropDef _CProp_Props__[] = {
	PropDef("\"__NOPROP__!!\"", 0, NOCOLOR, 0.0f, "", 0x0),
	PropDef("Filename", 0, NOCOLOR, 0.0f, "", 0x4014),
	PropDef("Skin0", 0, NOCOLOR, 0.0f, "", 0x4000),
	PropDef("Skin1", 0, NOCOLOR, 0.0f, "", 0x4000),
	PropDef("Scale", 1, LTVector(1.0f, 1.0f, 1.0f), 0.0f, (char*)0, 0x0),
	PropDef("Visible", 5, NOCOLOR, (float)1, (char*)0, 0x0),
	PropDef("Solid", 5, NOCOLOR, (float)0, (char*)0, 0x0),
	PropDef("Gravity", 5, NOCOLOR, (float)0, (char*)0, 0x0),
	PropDef("Shadow", 5, NOCOLOR, (float)0, (char*)0, 0x0),
	PropDef("MoveToFloor", 5, NOCOLOR, (float)1, (char*)0, 0x0),
	PropDef("DetailTexture", 5, NOCOLOR, (float)0, (char*)0, 0x0),
	PropDef("Chrome", 5, NOCOLOR, (float)0, (char*)0, 0x0),
	PropDef("Alpha", 3, NOCOLOR, 1.0f, "", 0x0),
	PropDef("ObjectColor", 2, LTVector(255.0f, 255.0f, 255.0f), 0.0f, (char*)0, 0x0),
	PropDef("Chromakey", 5, NOCOLOR, (float)0, (char*)0, 0x0),
	PropDef("Additive", 5, NOCOLOR, (float)0, (char*)0, 0x0),
	PropDef("Multiply", 5, NOCOLOR, (float)0, (char*)0, 0x0),
	PropDef("RayHit", 5, NOCOLOR, (float)1, (char*)0, 0x0),
	PropDef("TouchSound", 0, NOCOLOR, 0.0f, "", 0x4000),
	PropDef("TouchSoundRadius", 3, NOCOLOR, 500.0f, "", 0x2),
	PropDef("Type", 0, NOCOLOR, 0.0f, "None", 0x20014),
};

// CRotating
static PropDef _CRotating_Props__[] = {
	PropDef("\"__NOPROP__!!\"", 0, NOCOLOR, 0.0f, "", 0x0),
	PropDef("Visible", 5, NOCOLOR, (float)1, (char*)0, 0x0),
	PropDef("Solid", 5, NOCOLOR, (float)1, (char*)0, 0x0),
	PropDef("Chromakey", 5, NOCOLOR, (float)0, (char*)0, 0x0),
	PropDef("RotateDir", 1, LTVector(0.0f, 0.1f, 0.0f), 0.0f, (char*)0, 0x0),
	PropDef("StartOn", 5, NOCOLOR, (float)0, (char*)0, 0x0),
	PropDef("Health", 3, NOCOLOR, 30.0f, "", 0x0),
	PropDef("FXObjectName", 0, NOCOLOR, 0.0f, "", 0x2000),
};

// CRotatingDoor
static PropDef _CRotatingDoor_Props__[] = {
	PropDef("\"__NOPROP__!!\"", 0, NOCOLOR, 0.0f, "", 0x0),
	PropDef("MoveDist", 3, NOCOLOR, 0.0f, "", 0x1),
	PropDef("MoveDir", 1, NOCOLOR, 0.0f, (char*)0, 0x1),
	PropDef("RotationPoint", 1, NOCOLOR, 0.0f, (char*)0, 0x0),
	PropDef("RotationAngles", 1, NOCOLOR, 0.0f, (char*)0, 0x0),
	PropDef("Speed", 3, NOCOLOR, 50.0f, "", 0x0),
	PropDef("BoxPhysics", 5, NOCOLOR, (float)0, (char*)0, 0x0),
	PropDef("OpenSound", 0, NOCOLOR, 0.0f, "Snd\\Doors\\02Start.wav", 0x0),
	PropDef("CloseSound", 0, NOCOLOR, 0.0f, "Snd\\Doors\\02Start.wav", 0x0),
	PropDef("LockedSound", 0, NOCOLOR, 0.0f, "Snd\\Doors\\02Locked.wav", 0x0),
};

// SecurityMonitor
static PropDef _SecurityMonitor_Props__[] = {
	PropDef("\"__NOPROP__!!\"", 0, NOCOLOR, 0.0f, "", 0x0),
	PropDef("ModelFile", 0, NOCOLOR, 0.0f, "Props\\Models\\Misc\\sec_monitor\\sec_monitor.ltb", 0x4014),
	PropDef("SkinFile", 0, NOCOLOR, 0.0f, "Props\\Textures\\Misc\\invalid.dtx", 0x4000),
	PropDef("ScriptName", 0, NOCOLOR, 0.0f, "", 0x2000),
	PropDef("Visible", 5, NOCOLOR, (float)1, (char*)0, 0x0),
	PropDef("Solid", 5, NOCOLOR, (float)1, (char*)0, 0x0),
};

// CSimpleWorldModel
static PropDef _CSimpleWorldModel_Props__[] = {
	PropDef("\"__NOPROP__!!\"", 0, NOCOLOR, 0.0f, "", 0x0),
	PropDef("Visible", 5, NOCOLOR, (float)1, (char*)0, 0x0),
	PropDef("Solid", 5, NOCOLOR, (float)1, (char*)0, 0x0),
	PropDef("Chromakey", 5, NOCOLOR, (float)0, (char*)0, 0x0),
	PropDef("Chromakey2", 5, NOCOLOR, (float)0, (char*)0, 0x0),
	PropDef("UseChromakey2", 5, NOCOLOR, (float)0, (char*)0, 0x0),
};

// Switch
static PropDef _Switch_Props__[] = {
	PropDef("\"__NOPROP__!!\"", 0, NOCOLOR, 0.0f, "", 0x0),
	PropDef("SoundPos", 1, NOCOLOR, 0.0f, (char*)0, 0x1),
	PropDef("PortalName", 0, NOCOLOR, 0.0f, "", 0x1),
	PropDef("LoopSounds", 5, NOCOLOR, (float)0, (char*)0, 0x1),
	PropDef("OpenSound", 0, NOCOLOR, 0.0f, "", 0x1),
	PropDef("CloseSound", 0, NOCOLOR, 0.0f, "", 0x1),
	PropDef("OpenWaitTime", 3, NOCOLOR, 4.0f, "", 0x1),
	PropDef("CloseWaitTime", 3, NOCOLOR, 0.0f, "", 0x1),
	PropDef("ClosingSpeed", 3, NOCOLOR, 0.0f, "", 0x1),
	PropDef("AITriggerable", 5, NOCOLOR, (float)1, (char*)0, 0x0),
	PropDef("Speed", 3, NOCOLOR, 200.0f, "", 0x1),
	PropDef("StateFlags", 6, NOCOLOR, (float)0, (char*)0, 0x220),
	PropDef("ActivateTrigger", 5, NOCOLOR, (float)1, (char*)0, 0x200),
	PropDef("StartOpen", 5, NOCOLOR, (float)0, (char*)0, 0x200),
	PropDef("TriggerClose", 5, NOCOLOR, (float)1, (char*)0, 0x200),
	PropDef("RemainsOpen", 5, NOCOLOR, (float)1, (char*)0, 0x200),
	PropDef("ForceMove", 5, NOCOLOR, (float)1, (char*)0, 0x200),
	PropDef("MoveDelay", 3, NOCOLOR, 0.0f, "", 0x0),
	PropDef("MoveDist", 3, NOCOLOR, 4.0f, "", 0x0),
	PropDef("MoveDir", 1, NOCOLOR, 0.0f, (char*)0, 0x0),
	PropDef("OnSound", 0, NOCOLOR, 0.0f, "Snd\\Switch\\01On.wav", 0x0),
	PropDef("OnTriggerTarget", 0, NOCOLOR, 0.0f, "", 0x0),
	PropDef("OnTriggerMessage", 0, NOCOLOR, 0.0f, "TRIGGER", 0x0),
	PropDef("OffSound", 0, NOCOLOR, 0.0f, "Snd\\Switch\\01Off.wav", 0x0),
	PropDef("OffTriggerTarget", 0, NOCOLOR, 0.0f, "", 0x0),
	PropDef("OffTriggerMessage", 0, NOCOLOR, 0.0f, "TRIGGER", 0x0),
	PropDef("OnWaitTime", 3, NOCOLOR, 0.0f, "", 0x0),
	PropDef("OnMoveSpeed", 3, NOCOLOR, 300.0f, "", 0x0),
	PropDef("OffMoveSpeed", 3, NOCOLOR, 0.0f, "", 0x0),
	PropDef("OffWaitTime", 3, NOCOLOR, 0.0f, "", 0x0),
};

// VolumeBrush
static PropDef _VolumeBrush_Props__[] = {
	PropDef("\"__NOPROP__!!\"", 0, NOCOLOR, 0.0f, "", 0x0),
	PropDef("Visible", 5, NOCOLOR, (float)0, (char*)0, 0x0),
	PropDef("Hidden", 5, NOCOLOR, (float)0, (char*)0, 0x0),
	PropDef("Viscosity", 3, NOCOLOR, 0.0f, "", 0x0),
	PropDef("Friction", 3, NOCOLOR, 1.0f, "", 0x0),
	PropDef("Current", 1, NOCOLOR, 0.0f, (char*)0, 0x0),
	PropDef("Damage", 3, NOCOLOR, 0.0f, "", 0x0),
	PropDef("DamageType", 0, NOCOLOR, 0.0f, "CHOKE", 0x20000),
	PropDef("TintColor", 2, LTVector(255.0f, 255.0f, 255.0f), 0.0f, (char*)0, 0x0),
	PropDef("LightAdd", 2, NOCOLOR, 0.0f, (char*)0, 0x0),
	PropDef("SoundFilter", 0, NOCOLOR, 0.0f, "Dynamic", 0x20000),
	PropDef("SurfaceStuff", 6, NOCOLOR, (float)0, (char*)0, 0x60),
	PropDef("ShowSurface", 5, NOCOLOR, (float)1, (char*)0, 0x40),
	PropDef("SpriteSurfaceName", 0, NOCOLOR, 0.0f, "", 0x4040),
	PropDef("XScaleMin", 3, NOCOLOR, 15.0f, "", 0x40),
	PropDef("XScaleMax", 3, NOCOLOR, 25.0f, "", 0x40),
	PropDef("YScaleMin", 3, NOCOLOR, 15.0f, "", 0x40),
	PropDef("YScaleMax", 3, NOCOLOR, 25.0f, "", 0x40),
	PropDef("XScaleDuration", 3, NOCOLOR, 60.0f, "", 0x40),
	PropDef("YScaleDuration", 3, NOCOLOR, 60.0f, "", 0x40),
	PropDef("SurfaceHeight", 3, NOCOLOR, 5.0f, "", 0x40),
	PropDef("SurfaceColor1", 2, LTVector(255.0f, 255.0f, 255.0f), 0.0f, (char*)0, 0x40),
	PropDef("SurfaceColor2", 2, LTVector(255.0f, 255.0f, 255.0f), 0.0f, (char*)0, 0x40),
	PropDef("SurfaceAlpha", 3, NOCOLOR, 0.7f, "", 0x40),
	PropDef("Additive", 5, NOCOLOR, (float)0, (char*)0, 0x40),
	PropDef("Multiply", 5, NOCOLOR, (float)0, (char*)0, 0x40),
	PropDef("NumSurfacePolies", 6, NOCOLOR, (float)160, (char*)0, 0x40),
	PropDef("FogStuff", 6, NOCOLOR, (float)0, (char*)0, 0xa0),
	PropDef("FogEnable", 5, NOCOLOR, (float)0, (char*)0, 0x80),
	PropDef("FogFarZ", 3, NOCOLOR, 300.0f, "", 0x80),
	PropDef("FogNearZ", 3, NOCOLOR, -100.0f, "", 0x80),
	PropDef("FogColor", 2, NOCOLOR, 0.0f, (char*)0, 0x80),
};

// Water
static PropDef _Water_Props__[] = {
	PropDef("\"__NOPROP__!!\"", 0, NOCOLOR, 0.0f, "", 0x0),
	PropDef("SpriteSurfaceName", 0, NOCOLOR, 0.0f, "Spr\\spr0001.spr", 0x4040),
	PropDef("SurfaceColor1", 2, LTVector(255.0f, 255.0f, 255.0f), 0.0f, (char*)0, 0x40),
	PropDef("SurfaceColor2", 2, LTVector(255.0f, 255.0f, 255.0f), 0.0f, (char*)0, 0x40),
	PropDef("Viscosity", 3, NOCOLOR, 0.035f, "", 0x0),
	PropDef("Damage", 3, NOCOLOR, 0.0f, "", 0x1),
	PropDef("DamageType", 0, NOCOLOR, 0.0f, "UNSPECIFIED", 0x20001),
	PropDef("SoundFilter", 0, NOCOLOR, 0.0f, "Underwater", 0x20000),
	PropDef("TintColor", 2, LTVector(0.0f, 127.0f, 178.5f), 0.0f, (char*)0, 0x0),
};

// ElevatorVB
static PropDef _ElevatorVB_Props__[] = {
	PropDef("\"__NOPROP__!!\"", 0, NOCOLOR, 0.0f, "", 0x0),
	PropDef("UsedForAI", 5, NOCOLOR, (float)1, (char*)0, 0x0),
	PropDef("UsedForPlayer", 5, NOCOLOR, (float)1, (char*)0, 0x0),
	PropDef("TrackObject", 0, NOCOLOR, 0.0f, "", 0x2000),
	PropDef("TrackOffset", 1, NOCOLOR, 0.0f, (char*)0, 0x0),
};

// CorrosiveFluid
static PropDef _CorrosiveFluid_Props__[] = {
	PropDef("\"__NOPROP__!!\"", 0, NOCOLOR, 0.0f, "", 0x0),
	PropDef("SpriteSurfaceName", 0, NOCOLOR, 0.0f, "Spr\\spr0001.spr", 0x4040),
	PropDef("SurfaceColor1", 2, LTVector(255.0f, 255.0f, 255.0f), 0.0f, (char*)0, 0x40),
	PropDef("SurfaceColor2", 2, LTVector(255.0f, 255.0f, 255.0f), 0.0f, (char*)0, 0x40),
	PropDef("Viscosity", 3, NOCOLOR, 0.035f, "", 0x0),
	PropDef("Damage", 3, NOCOLOR, 5.0f, "", 0x0),
	PropDef("DamageType", 0, NOCOLOR, 0.0f, "BURN", 0x20001),
	PropDef("SoundFilter", 0, NOCOLOR, 0.0f, "Underwater", 0x20000),
	PropDef("TintColor", 2, LTVector(76.5f, 102.0f, 0.0f), 0.0f, (char*)0, 0x0),
};

// FreezingWater
static PropDef _FreezingWater_Props__[] = {
	PropDef("\"__NOPROP__!!\"", 0, NOCOLOR, 0.0f, "", 0x0),
	PropDef("SpriteSurfaceName", 0, NOCOLOR, 0.0f, "Spr\\spr0001.spr", 0x4040),
	PropDef("SurfaceColor1", 2, LTVector(255.0f, 255.0f, 255.0f), 0.0f, (char*)0, 0x40),
	PropDef("SurfaceColor2", 2, LTVector(255.0f, 255.0f, 255.0f), 0.0f, (char*)0, 0x40),
	PropDef("Viscosity", 3, NOCOLOR, 0.035f, "", 0x0),
	PropDef("Damage", 3, NOCOLOR, 10.0f, "", 0x0),
	PropDef("DamageType", 0, NOCOLOR, 0.0f, "FREEZE", 0x20001),
	PropDef("SoundFilter", 0, NOCOLOR, 0.0f, "Underwater", 0x20000),
	PropDef("TintColor", 2, LTVector(0.0f, 127.0f, 178.5f), 0.0f, (char*)0, 0x0),
	PropDef("LightAdd", 2, LTVector(25.5f, 25.5f, 25.5f), 0.0f, (char*)0, 0x0),
};

// PoisonGas
static PropDef _PoisonGas_Props__[] = {
	PropDef("\"__NOPROP__!!\"", 0, NOCOLOR, 0.0f, "", 0x0),
	PropDef("ShowSurface", 5, NOCOLOR, (float)0, (char*)0, 0x41),
	PropDef("SpriteSurfaceName", 0, NOCOLOR, 0.0f, "", 0x41),
	PropDef("SurfaceHeight", 3, NOCOLOR, 0.0f, "", 0x41),
	PropDef("SurfaceColor1", 2, NOCOLOR, 0.0f, (char*)0, 0x41),
	PropDef("SurfaceColor2", 2, NOCOLOR, 0.0f, (char*)0, 0x41),
	PropDef("XScaleMin", 3, NOCOLOR, 15.0f, "", 0x41),
	PropDef("XScaleMax", 3, NOCOLOR, 25.0f, "", 0x41),
	PropDef("YScaleMin", 3, NOCOLOR, 15.0f, "", 0x41),
	PropDef("YScaleMax", 3, NOCOLOR, 25.0f, "", 0x41),
	PropDef("XScaleDuration", 3, NOCOLOR, 10.0f, "", 0x41),
	PropDef("YScaleDuration", 3, NOCOLOR, 10.0f, "", 0x41),
	PropDef("SurfaceHeight", 3, NOCOLOR, 5.0f, "", 0x41),
	PropDef("SurfaceAlpha", 3, NOCOLOR, 0.7f, "", 0x41),
	PropDef("NumSurfacePolies", 6, NOCOLOR, (float)160, (char*)0, 0x41),
	PropDef("Current", 1, NOCOLOR, 0.0f, (char*)0, 0x1),
	PropDef("Damage", 3, NOCOLOR, 5.0f, "", 0x0),
	PropDef("DamageType", 0, NOCOLOR, 0.0f, "POISON", 0x20001),
	PropDef("TintColor", 2, LTVector(255.0f, 255.0f, 76.7f), 0.0f, (char*)0, 0x0),
};

// Electricity
static PropDef _Electricity_Props__[] = {
	PropDef("\"__NOPROP__!!\"", 0, NOCOLOR, 0.0f, "", 0x0),
	PropDef("ShowSurface", 5, NOCOLOR, (float)0, (char*)0, 0x41),
	PropDef("SpriteSurfaceName", 0, NOCOLOR, 0.0f, "", 0x41),
	PropDef("SurfaceHeight", 3, NOCOLOR, 0.0f, "", 0x41),
	PropDef("SurfaceColor1", 2, NOCOLOR, 0.0f, (char*)0, 0x41),
	PropDef("SurfaceColor2", 2, NOCOLOR, 0.0f, (char*)0, 0x41),
	PropDef("XScaleMin", 3, NOCOLOR, 15.0f, "", 0x41),
	PropDef("XScaleMax", 3, NOCOLOR, 25.0f, "", 0x41),
	PropDef("YScaleMin", 3, NOCOLOR, 15.0f, "", 0x41),
	PropDef("YScaleMax", 3, NOCOLOR, 25.0f, "", 0x41),
	PropDef("XScaleDuration", 3, NOCOLOR, 10.0f, "", 0x41),
	PropDef("YScaleDuration", 3, NOCOLOR, 10.0f, "", 0x41),
	PropDef("SurfaceHeight", 3, NOCOLOR, 5.0f, "", 0x41),
	PropDef("SurfaceAlpha", 3, NOCOLOR, 0.7f, "", 0x41),
	PropDef("NumSurfacePolies", 6, NOCOLOR, (float)160, (char*)0, 0x41),
	PropDef("Current", 1, NOCOLOR, 0.0f, (char*)0, 0x1),
	PropDef("Damage", 3, NOCOLOR, 20.0f, "", 0x0),
	PropDef("DamageType", 0, NOCOLOR, 0.0f, "ELECTROCUTE", 0x20001),
	PropDef("LightAdd", 2, LTVector(25.5f, 25.5f, 25.5f), 0.0f, (char*)0, 0x0),
};

// EndlessFall
static PropDef _EndlessFall_Props__[] = {
	PropDef("\"__NOPROP__!!\"", 0, NOCOLOR, 0.0f, "", 0x0),
	PropDef("ShowSurface", 5, NOCOLOR, (float)0, (char*)0, 0x41),
	PropDef("SpriteSurfaceName", 0, NOCOLOR, 0.0f, "", 0x41),
	PropDef("SurfaceHeight", 3, NOCOLOR, 0.0f, "", 0x41),
	PropDef("SurfaceColor1", 2, NOCOLOR, 0.0f, (char*)0, 0x41),
	PropDef("SurfaceColor2", 2, NOCOLOR, 0.0f, (char*)0, 0x41),
	PropDef("XScaleMin", 3, NOCOLOR, 15.0f, "", 0x41),
	PropDef("XScaleMax", 3, NOCOLOR, 25.0f, "", 0x41),
	PropDef("YScaleMin", 3, NOCOLOR, 15.0f, "", 0x41),
	PropDef("YScaleMax", 3, NOCOLOR, 25.0f, "", 0x41),
	PropDef("XScaleDuration", 3, NOCOLOR, 10.0f, "", 0x41),
	PropDef("YScaleDuration", 3, NOCOLOR, 10.0f, "", 0x41),
	PropDef("SurfaceHeight", 3, NOCOLOR, 5.0f, "", 0x41),
	PropDef("SurfaceAlpha", 3, NOCOLOR, 0.7f, "", 0x41),
	PropDef("NumSurfacePolies", 6, NOCOLOR, (float)160, (char*)0, 0x41),
	PropDef("Damage", 3, NOCOLOR, 100000000.0f, "", 0x1),
	PropDef("DamageType", 0, NOCOLOR, 0.0f, "ENDLESS FALL", 0x20001),
};

// Wind
static PropDef _Wind_Props__[] = {
	PropDef("\"__NOPROP__!!\"", 0, NOCOLOR, 0.0f, "", 0x0),
	PropDef("ShowSurface", 5, NOCOLOR, (float)0, (char*)0, 0x41),
	PropDef("SpriteSurfaceName", 0, NOCOLOR, 0.0f, "", 0x41),
	PropDef("SurfaceHeight", 3, NOCOLOR, 0.0f, "", 0x41),
	PropDef("SurfaceColor1", 2, NOCOLOR, 0.0f, (char*)0, 0x41),
	PropDef("SurfaceColor2", 2, NOCOLOR, 0.0f, (char*)0, 0x41),
	PropDef("XScaleMin", 3, NOCOLOR, 15.0f, "", 0x41),
	PropDef("XScaleMax", 3, NOCOLOR, 25.0f, "", 0x41),
	PropDef("YScaleMin", 3, NOCOLOR, 15.0f, "", 0x41),
	PropDef("YScaleMax", 3, NOCOLOR, 25.0f, "", 0x41),
	PropDef("XScaleDuration", 3, NOCOLOR, 10.0f, "", 0x41),
	PropDef("YScaleDuration", 3, NOCOLOR, 10.0f, "", 0x41),
	PropDef("SurfaceHeight", 3, NOCOLOR, 5.0f, "", 0x41),
	PropDef("SurfaceAlpha", 3, NOCOLOR, 0.7f, "", 0x41),
	PropDef("NumSurfacePolies", 6, NOCOLOR, (float)160, (char*)0, 0x41),
	PropDef("Damage", 3, NOCOLOR, 0.0f, "", 0x1),
	PropDef("DamageType", 0, NOCOLOR, 0.0f, "UNSPECIFIED", 0x20001),
	PropDef("Friction", 3, NOCOLOR, 0.0f, "", 0x0),
};

// ColdAir
static PropDef _ColdAir_Props__[] = {
	PropDef("\"__NOPROP__!!\"", 0, NOCOLOR, 0.0f, "", 0x0),
	PropDef("ShowSurface", 5, NOCOLOR, (float)0, (char*)0, 0x41),
	PropDef("SpriteSurfaceName", 0, NOCOLOR, 0.0f, "", 0x41),
	PropDef("SurfaceHeight", 3, NOCOLOR, 0.0f, "", 0x41),
	PropDef("SurfaceColor1", 2, NOCOLOR, 0.0f, (char*)0, 0x41),
	PropDef("SurfaceColor2", 2, NOCOLOR, 0.0f, (char*)0, 0x41),
	PropDef("XScaleMin", 3, NOCOLOR, 15.0f, "", 0x41),
	PropDef("XScaleMax", 3, NOCOLOR, 25.0f, "", 0x41),
	PropDef("YScaleMin", 3, NOCOLOR, 15.0f, "", 0x41),
	PropDef("YScaleMax", 3, NOCOLOR, 25.0f, "", 0x41),
	PropDef("XScaleDuration", 3, NOCOLOR, 10.0f, "", 0x41),
	PropDef("YScaleDuration", 3, NOCOLOR, 10.0f, "", 0x41),
	PropDef("SurfaceHeight", 3, NOCOLOR, 5.0f, "", 0x41),
	PropDef("SurfaceAlpha", 3, NOCOLOR, 0.7f, "", 0x41),
	PropDef("NumSurfacePolies", 6, NOCOLOR, (float)160, (char*)0, 0x41),
	PropDef("Damage", 3, NOCOLOR, 5.0f, "", 0x1),
	PropDef("DamageType", 0, NOCOLOR, 0.0f, "FREEZE", 0x20001),
};

// Filter
static PropDef _Filter_Props__[] = {
	PropDef("\"__NOPROP__!!\"", 0, NOCOLOR, 0.0f, "", 0x0),
	PropDef("ShowSurface", 5, NOCOLOR, (float)0, (char*)0, 0x41),
	PropDef("SpriteSurfaceName", 0, NOCOLOR, 0.0f, "", 0x41),
	PropDef("SurfaceHeight", 3, NOCOLOR, 0.0f, "", 0x41),
	PropDef("SurfaceColor1", 2, NOCOLOR, 0.0f, (char*)0, 0x41),
	PropDef("SurfaceColor2", 2, NOCOLOR, 0.0f, (char*)0, 0x41),
	PropDef("XScaleMin", 3, NOCOLOR, 15.0f, "", 0x41),
	PropDef("XScaleMax", 3, NOCOLOR, 25.0f, "", 0x41),
	PropDef("YScaleMin", 3, NOCOLOR, 15.0f, "", 0x41),
	PropDef("YScaleMax", 3, NOCOLOR, 25.0f, "", 0x41),
	PropDef("XScaleDuration", 3, NOCOLOR, 10.0f, "", 0x41),
	PropDef("YScaleDuration", 3, NOCOLOR, 10.0f, "", 0x41),
	PropDef("SurfaceHeight", 3, NOCOLOR, 5.0f, "", 0x41),
	PropDef("SurfaceAlpha", 3, NOCOLOR, 0.7f, "", 0x41),
	PropDef("NumSurfacePolies", 6, NOCOLOR, (float)160, (char*)0, 0x41),
	PropDef("Damage", 3, NOCOLOR, 0.0f, "", 0x1),
	PropDef("DamageType", 0, NOCOLOR, 0.0f, "UNSPECIFIED", 0x20001),
	PropDef("Friction", 3, NOCOLOR, 0.0f, "", 0x1),
	PropDef("Viscosity", 3, NOCOLOR, 0.0f, "", 0x1),
	PropDef("Visible", 3, NOCOLOR, 0.0f, "", 0x1),
	PropDef("Current", 1, NOCOLOR, 0.0f, (char*)0, 0x1),
	PropDef("TintColor", 2, LTVector(255.0f, 255.0f, 255.0f), 0.0f, (char*)0, 0x1),
	PropDef("LightAdd", 2, NOCOLOR, 0.0f, (char*)0, 0x1),
	PropDef("SurfaceStuff", 6, NOCOLOR, (float)0, (char*)0, 0x61),
	PropDef("FogStuff", 6, NOCOLOR, (float)0, (char*)0, 0xa1),
};

// SafteyNet
static PropDef _SafteyNet_Props__[] = {
	PropDef("\"__NOPROP__!!\"", 0, NOCOLOR, 0.0f, "", 0x0),
	PropDef("ShowSurface", 5, NOCOLOR, (float)0, (char*)0, 0x41),
	PropDef("SpriteSurfaceName", 0, NOCOLOR, 0.0f, "", 0x41),
	PropDef("SurfaceHeight", 3, NOCOLOR, 0.0f, "", 0x41),
	PropDef("SurfaceColor1", 2, NOCOLOR, 0.0f, (char*)0, 0x41),
	PropDef("SurfaceColor2", 2, NOCOLOR, 0.0f, (char*)0, 0x41),
	PropDef("XScaleMin", 3, NOCOLOR, 15.0f, "", 0x41),
	PropDef("XScaleMax", 3, NOCOLOR, 25.0f, "", 0x41),
	PropDef("YScaleMin", 3, NOCOLOR, 15.0f, "", 0x41),
	PropDef("YScaleMax", 3, NOCOLOR, 25.0f, "", 0x41),
	PropDef("XScaleDuration", 3, NOCOLOR, 10.0f, "", 0x41),
	PropDef("YScaleDuration", 3, NOCOLOR, 10.0f, "", 0x41),
	PropDef("SurfaceHeight", 3, NOCOLOR, 5.0f, "", 0x41),
	PropDef("SurfaceAlpha", 3, NOCOLOR, 0.7f, "", 0x41),
	PropDef("NumSurfacePolies", 6, NOCOLOR, (float)160, (char*)0, 0x41),
	PropDef("Damage", 3, NOCOLOR, 0.0f, "", 0x1),
	PropDef("DamageType", 0, NOCOLOR, 0.0f, "UNSPECIFIED", 0x20001),
	PropDef("Friction", 3, NOCOLOR, 0.0f, "", 0x1),
	PropDef("Viscosity", 3, NOCOLOR, 0.0f, "", 0x1),
	PropDef("Visible", 3, NOCOLOR, 0.0f, "", 0x1),
	PropDef("Current", 1, NOCOLOR, 0.0f, (char*)0, 0x1),
	PropDef("TintColor", 2, LTVector(255.0f, 255.0f, 255.0f), 0.0f, (char*)0, 0x1),
	PropDef("LightAdd", 2, NOCOLOR, 0.0f, (char*)0, 0x1),
	PropDef("SurfaceStuff", 6, NOCOLOR, (float)0, (char*)0, 0x61),
	PropDef("FogStuff", 6, NOCOLOR, (float)0, (char*)0, 0xa1),
};

// Ladder
static PropDef _Ladder_Props__[] = {
	PropDef("\"__NOPROP__!!\"", 0, NOCOLOR, 0.0f, "", 0x0),
	PropDef("ShowSurface", 5, NOCOLOR, (float)0, (char*)0, 0x41),
	PropDef("SpriteSurfaceName", 0, NOCOLOR, 0.0f, "", 0x41),
	PropDef("SurfaceHeight", 3, NOCOLOR, 0.0f, "", 0x41),
	PropDef("SurfaceColor1", 2, NOCOLOR, 0.0f, (char*)0, 0x41),
	PropDef("SurfaceColor2", 2, NOCOLOR, 0.0f, (char*)0, 0x41),
	PropDef("XScaleMin", 3, NOCOLOR, 15.0f, "", 0x41),
	PropDef("XScaleMax", 3, NOCOLOR, 25.0f, "", 0x41),
	PropDef("YScaleMin", 3, NOCOLOR, 15.0f, "", 0x41),
	PropDef("YScaleMax", 3, NOCOLOR, 25.0f, "", 0x41),
	PropDef("XScaleDuration", 3, NOCOLOR, 10.0f, "", 0x41),
	PropDef("YScaleDuration", 3, NOCOLOR, 10.0f, "", 0x41),
	PropDef("SurfaceHeight", 3, NOCOLOR, 5.0f, "", 0x41),
	PropDef("SurfaceAlpha", 3, NOCOLOR, 0.7f, "", 0x41),
	PropDef("NumSurfacePolies", 6, NOCOLOR, (float)160, (char*)0, 0x41),
	PropDef("Current", 1, NOCOLOR, 0.0f, (char*)0, 0x1),
	PropDef("Viscosity", 3, NOCOLOR, 0.2f, "", 0x0),
	PropDef("Damage", 3, NOCOLOR, 0.0f, "", 0x1),
	PropDef("DamageType", 0, NOCOLOR, 0.0f, "UNSPECIFIED", 0x20001),
	PropDef("Chromakey", 5, NOCOLOR, (float)0, (char*)0, 0x0),
};

// Weather
static PropDef _Weather_Props__[] = {
	PropDef("\"__NOPROP__!!\"", 0, NOCOLOR, 0.0f, "", 0x0),
	PropDef("ShowSurface", 5, NOCOLOR, (float)0, (char*)0, 0x41),
	PropDef("ShowSurface", 5, NOCOLOR, (float)0, (char*)0, 0x41),
	PropDef("SpriteSurfaceName", 0, NOCOLOR, 0.0f, "", 0x41),
	PropDef("SurfaceHeight", 3, NOCOLOR, 0.0f, "", 0x41),
	PropDef("SurfaceColor1", 2, NOCOLOR, 0.0f, (char*)0, 0x41),
	PropDef("SurfaceColor2", 2, NOCOLOR, 0.0f, (char*)0, 0x41),
	PropDef("XScaleMin", 3, NOCOLOR, 15.0f, "", 0x41),
	PropDef("XScaleMax", 3, NOCOLOR, 25.0f, "", 0x41),
	PropDef("YScaleMin", 3, NOCOLOR, 15.0f, "", 0x41),
	PropDef("YScaleMax", 3, NOCOLOR, 25.0f, "", 0x41),
	PropDef("XScaleDuration", 3, NOCOLOR, 10.0f, "", 0x41),
	PropDef("YScaleDuration", 3, NOCOLOR, 10.0f, "", 0x41),
	PropDef("SurfaceHeight", 3, NOCOLOR, 5.0f, "", 0x41),
	PropDef("SurfaceAlpha", 3, NOCOLOR, 0.7f, "", 0x41),
	PropDef("NumSurfacePolies", 6, NOCOLOR, (float)160, (char*)0, 0x41),
	PropDef("Current", 1, NOCOLOR, 0.0f, (char*)0, 0x1),
	PropDef("Viscosity", 3, NOCOLOR, 0.0f, "", 0x1),
	PropDef("Friction", 3, NOCOLOR, 1.0f, "", 0x1),
	PropDef("Damage", 3, NOCOLOR, 0.0f, "", 0x1),
	PropDef("DamageType", 0, NOCOLOR, 0.0f, "UNSPECIFIED", 0x20001),
	PropDef("FogFarZ", 3, NOCOLOR, 1500.0f, "", 0x80),
	PropDef("FogNearZ", 3, NOCOLOR, -500.0f, "", 0x80),
	PropDef("FogColor", 2, LTVector(192.0f, 192.0f, 192.0f), 0.0f, (char*)0, 0x80),
	PropDef("MaxViewDistance", 3, NOCOLOR, 1000.0f, "", 0x0),
	PropDef("RainProperties", 6, NOCOLOR, (float)0, (char*)0, 0x120),
	PropDef("LightRain", 5, NOCOLOR, (float)0, (char*)0, 0x100),
	PropDef("NormalRain", 5, NOCOLOR, (float)1, (char*)0, 0x100),
	PropDef("HeavyRain", 5, NOCOLOR, (float)0, (char*)0, 0x100),
	PropDef("SnowProperties", 6, NOCOLOR, (float)0, (char*)0, 0x220),
	PropDef("LightSnow", 5, NOCOLOR, (float)0, (char*)0, 0x200),
	PropDef("NormalSnow", 5, NOCOLOR, (float)1, (char*)0, 0x200),
	PropDef("HeavySnow", 5, NOCOLOR, (float)0, (char*)0, 0x200),
};

// CharacterAI
static PropDef _CharacterAI_Props__[] = {
	PropDef("\"__NOPROP__!!\"", 0, NOCOLOR, 0.0f, "", 0x0),
	PropDef("Weapon", 0, NOCOLOR, 0.0f, "mp5", 0x0),
};

// CopterAI
static PropDef _CopterAI_Props__[] = {
	PropDef("\"__NOPROP__!!\"", 0, NOCOLOR, 0.0f, "", 0x0),
};

// CFire
static PropDef _CFire_Props__[] = {
	PropDef("\"__NOPROP__!!\"", 0, NOCOLOR, 0.0f, "", 0x0),
};

// HostageAI
static PropDef _HostageAI_Props__[] = {
	PropDef("\"__NOPROP__!!\"", 0, NOCOLOR, 0.0f, "", 0x0),
};

// TerroristAI
static PropDef _TerroristAI_Props__[] = {
	PropDef("\"__NOPROP__!!\"", 0, NOCOLOR, 0.0f, "", 0x0),
};

// CScript
static PropDef _CScript_Props__[] = {
	PropDef("\"__NOPROP__!!\"", 0, NOCOLOR, 0.0f, "", 0x0),
	PropDef("ScriptFile", 0, NOCOLOR, 0.0f, "invalid.txt", 0x4014),
	PropDef("AutoRun", 5, NOCOLOR, (float)0, (char*)0, 0x0),
};

// CSimpleModel
static PropDef _CSimpleModel_Props__[] = {
	PropDef("\"__NOPROP__!!\"", 0, NOCOLOR, 0.0f, "", 0x0),
	PropDef("ModelFile", 0, NOCOLOR, 0.0f, "", 0x4014),
	PropDef("SkinFile", 0, NOCOLOR, 0.0f, "", 0x4000),
	PropDef("MoveToFloor", 5, NOCOLOR, (float)1, (char*)0, 0x0),
	PropDef("Solid", 5, NOCOLOR, (float)0, (char*)0, 0x0),
};
