#ifndef __ERA_VARS_H__
#define __ERA_VARS_H__

// The engine variables that switch on the behavior of an older engine line.
// Each is defined and described in engine_vars.cpp unless its line names another file, and is off unless a game sets it.
// So Jupiter games keep their original behavior.
// Shared LT1 defaults are set in libs/DECompat/de_lt1defaults.cpp, and per game ones in the game's shells or knob table.
// The defining files include this header too, so the compiler checks each declaration against its definition.

#include "ltinteger.h"

// --------------------------------------------------------------------------
// LithTech 1.0 (Shogo, Blood 2)
// --------------------------------------------------------------------------

// Demo playback
extern int32 g_bLT1ServerStepFloor;
extern int32 g_bLT1DemoNoPrime;
extern int32 g_bLT1DemoClientTime;
extern int32 g_bLT1DemoEndConsole;

// Textures and world loading
extern int32 g_bLT1Fullbrite;
extern int32 g_nLT1FullbriteIndex;
extern int32 g_bLT1PaletteAlpha;
extern int32 g_bLT1WorldModelLast;
extern int32 g_bLT1FilePlanes;

// Objects, dims and animation
extern int32 g_bLT1CreateInPlace;
extern int32 g_bLT1ModelAnimNoRestart;
extern int32 g_bLT1AnimTransition;
extern int32 g_bLT1InvalidAnimNotDone;
extern int32 g_bLT1ObjectDims;
extern int32 g_bLT1DimsDetach;
extern int32 g_bLT1SolidResize;
extern int32 g_bLT1GrowDim;
extern int32 g_bLT1ContainerType;
extern int32 g_bLT1RemoveUnlinks;
extern int32 g_bLT1ClientIDFromOne;

// The era set's modules (era/lt1/)
extern int32 g_bLT1CollideWithWorld;
extern int32 g_bLT1MotionStep;
extern int32 g_bLT1ObjectPass;

// Motion and stairs
extern int32 g_bLT1ZeroMoveSkip;
extern int32 g_bLT1CalcMotion;
extern int32 g_bLT1StandGravity;
extern int32 g_bLT1StairStep;
extern int32 g_bLT1StairSwept;
extern int32 g_bLT1StairDamp;
extern int32 g_bLT1StandClip;

// Collision
extern int32 g_bLT1WorldOnce;
extern int32 g_bLT1WorldAfterObjects;
extern int32 g_bLT1StrikeKeep;
extern int32 g_bLT1TunnelPath;
extern int32 g_bLT1TunnelNonsolid;
extern int32 g_bLT1NonsolidNoDivert;
extern int32 g_bLT1MoverBoxGate;
extern int32 g_bLT1SetupBoxCheck;
extern int32 g_bLT1IntersectPushback;	// The pushback loop in ClipBoxIntoTree2
extern int32 g_bLT1PlaneRecheck;		// LT1RecheckAccumulatedPlanes
extern int32 g_bLT1SweepRebuild;		// The SetupBox call after MoveToFrontside
extern int32 g_bLT1PolyTest;			// WorldPolyIntersectsAABB
extern int32 g_bLT1PointCollide;
extern int32 g_bLT1WorldTouchPos;
extern int32 g_bLT1CarryNoNudge;
extern int32 g_bLT1MinMove;
extern int32 g_bLT1MinMoveNaN;
extern int32 g_bLT2MinMoveFirst;
extern int32 g_bLT1RotateNoMovingFlag;
extern int32 g_bLT1MoveAxisMin;
extern int32 g_bLT1PointBoxTouch;
extern int32 g_bLT1ContainerBSP;
extern int32 g_bLT1BoxBSPProbes;
extern int32 g_bLT1BoxSlide;
extern int32 g_bLT1WorldTouchAny;
extern int32 g_bLT1NonPhysicalWorldOnly;
extern int32 g_bLT1ContainerQuery;

// Rays
extern int32 g_bLT1IntersectLeaf;
extern int32 g_bLT1IntersectPoly;
extern int32 g_bLT1BoxHitNormal;
extern int32 g_bLT1RaySolidOnly;

// Arithmetic
extern int32 g_bLT1Rotation;               // geomroutines.cpp

// Sound
extern int32 g_bLT1Reverb;
extern int32 g_bLT1SoundOverflow;

// Server
extern int32 g_bLT1SoundStep;
extern int32 g_bLT1AutoDeactivate;
extern int32 g_bLT1ServerCommands;
extern int32 g_bLT1ClientPVS;
extern int32 g_bLT1FileOrder;
extern int32 g_bLT1SphereNoWorld;
extern int32 g_bLT1EngineRand;

// Network
extern int32 g_LT1Net;
extern int32 g_bLT1NetInterp;
extern int32 g_bLT1CompPos;
extern int32 g_bLT1SpriteFlags;

// Client
extern int32 g_bLT1ClientMoveMin;
extern int32 g_bLT1ClientRotate;
extern int32 g_bLT1VirtualKeys;

// Rendering
extern int32 g_bLT1ObjectColor;
extern int32 g_bLT1ModelShading;
extern int32 g_bLT1ModelFullbrite;
extern int32 g_bLT1ModelDynLight;
extern int32 g_bLT1ModelRamp;
extern int32 g_bLT1DynamicLightMainWorld;
extern int32 g_bLT1FullbriteNoFog;
extern int32 g_bLT1SkyObjectTransform;
extern int32 g_bLT1LightTableY;
extern int32 g_bLT1FullbriteAdd;
extern int32 g_bLT1WorldSort;
extern int32 g_bLT1WorldCull;
extern int32 g_bLT1PolyGridCull;
extern int32 g_bLT1PolyGridTexCoords;
extern int32 g_bLT1PolyGridAlpha;

// Diagnostics
extern int32 g_LT1DeactivateTrace;

// --------------------------------------------------------------------------
// LithTech 1.5 (KISS: Psycho Circus)
// --------------------------------------------------------------------------

// Movement and collision
extern int32 g_bLT1_5CollideWithWorld;
extern int32 g_bLT1_5StairBand;
extern int32 g_bLT1_5SurfaceGroups;
extern int32 g_bLT1_5ObjectGroups;
extern int32 g_bLT1_5CarryWorldModelsOnly;
extern int32 g_bLT1_5MoveOrder;
extern int32 g_bLT1_5ClientUnitBox;

// Rays
extern int32 g_bLT1_5IntersectInside;
extern int32 g_bLT1_5RayCandidates;
extern int32 g_bLT1_5RayVisit;

// Arithmetic
extern int32 g_bLT1_5AxisRotation;
extern int32 g_bLT1_5NodeEval;

// Models and animation
extern int32 g_bLT1_5AnimBindByPosition;
extern int32 g_bThirdLawAnimDone;

// Server
extern int32 g_bLT1_5AttachMove;
extern int32 g_bLT1_5SphereOrder;

// Network
extern int32 g_bLT1_5NetDims;

// Client
extern int32 g_bLT1_5InputOffAxes;
extern int32 g_bLT1_5DemoFirstAnim;

// Rendering
extern int32 g_bLT1_5ModelGouraud;
extern int32 g_bLT1_5FogLast;

// --------------------------------------------------------------------------
// LithTech 2.x (NOLF, AVP2, Might and Magic IX)
// --------------------------------------------------------------------------

// Networking
extern int32 g_bLT2AnimInfoByOrder;
extern int32 g_bLT2KeepTrackers;
extern int32 g_bLT2AnimInfoTwice;
extern int32 g_bLT2CompPos16;
extern int32 g_bLT2TerrainNotSent;
extern int32 g_bLT2MainTrackerOnly;
extern int32 g_nLT2InterLinkRepeat;
extern int32 g_bLT2SoundTimer;
extern int32 g_bLT2ReverbRoomType;
extern int32 g_bLT2CollideWithWorld;
extern int32 g_bLT2FilePlanes;

// Movement and collision
extern int32 g_bLT2CylinderSide2;
extern int32 g_bLT2MoveInPlace;
extern int32 g_bLT2ObjectDims;
extern int32 g_bLT2FrameMoveMin;
extern int32 g_bLT2StairImpulse;
extern float g_fLT2StairGap;
extern int32 g_bLT2WorldBoxGate;
extern int32 g_bLT2BoxStatus;
extern int32 g_bLT2BoxFloorTie;
extern int32 g_bLT2PushNonsolid;
extern int32 g_bLT2ModelSweep;
extern int32 g_bLT2StalePushBox;
extern int32 g_bLT2ShortMove;
extern int32 g_bLT2CollideAway;
extern int32 g_bLT2Cylinder;
extern int32 g_bLT2MotionStep;
extern int32 g_bLT2EdgeGate;
extern int32 g_bLT2StairCorner;
extern int32 g_bLT2StairBoxTest;
extern int32 g_bLT2StairQuarterBand;
extern int32 g_bLT2StairHitFirstWalk;
extern int32 g_bLT2StairSteep;
extern int32 g_bLT2StairFlat;
extern int32 g_bLT2StairOverPoly;
extern int32 g_bLT2RayBoxPhysics;
extern int32 g_bLT2TerrainNode;

// Rendering
extern bool g_bLT2ChromaKeyWorldPass;      // drawworldmodel.cpp, set while the chroma-key WorldModels draw
extern uint32 g_nLT2ChromaKeyFogColor;     // drawworldmodel.cpp
extern int32 g_bLT2ModelAlphaRef;
extern int32 g_bLT2ModelBlend;
extern int32 g_bLT2ModelChromaKey;
extern int32 g_bLT2ModelEnvMap;
extern int32 g_bLT2ModelGlobalRadius;
extern int32 g_bLT2ModelLights;
extern int32 g_bLT2SkyObjectAlpha;
extern int32 g_bLT2SkyNoSaturate;
extern int32 g_bLT2WorldDynLight;
extern int32 g_bLT2RotSpriteWorld;
extern int32 g_bLT2BlobShadows;
extern int32 g_bLT2SpriteBias;
extern int32 g_bLT2WorldModelAdditive;
extern int32 g_bLT2WorldModelChromaKey;
extern int32 g_bLT2WorldModelColor;
extern int32 g_bLT2ClearColor;
extern int32 g_bLT2DrawDist;
extern int32 g_bLT2FadeSprite;
extern int32 g_bLT2ParticleAdditive;
extern int32 g_bLT2ModelAdditiveFull;
extern int32 g_bLT2TextureAlpha;

// Models and animation
extern int32 g_bLT2AnimTransition;
extern int32 g_bLT2AnimTransitionBit7;
extern int32 g_bLT2SameModelKeepsAnim;
extern int32 g_bLT2OwnChildModels;
extern int32 g_bLT2CurAnim;
extern int32 g_bLT2CurAnimTime;
extern int32 g_bLT2KeyTracker;
extern int32 g_bLT2AnimRate;

// World loading
extern int32 g_bLT2SurfaceSprite;
extern int32 g_bLT2WorldPVS;

// Server
extern int32 g_bLT2AutoDeactivate;
extern char g_szLT2ServerWorldName[];
extern int32 g_bLT2SendNeedsVisible;
extern int32 g_bLT2UnguaranteedChanged;
extern int32 g_bLT2ClientPVS;
extern int32 g_bLT2DeactivateAsk;
extern int32 g_bLT2NoUpdateMark;
extern int32 g_bLT2PingSkipMark;
extern int32 g_bLT2Flags2Send;
extern int32 g_bLT2SpawnPropsInUpdate;

// Sound
extern int32 g_bLT2SoundSendRange;
extern int32 g_bLT2SoundDoneReport;
extern int32 g_bLT2SoundTypeOnly;

// Client
extern int32 g_bLT2LocalPreLoadServerName;
extern int32 g_bLT2ScreenPixel;
extern int32 g_bD3DLockScreenReadOnly;
extern int32 g_bLT2StartGameFlags;
extern int32 g_bLT2DemoNoClearInput;

// --------------------------------------------------------------------------
// LithTech 2.5 (Die Hard: Nakatomi Plaza)
// --------------------------------------------------------------------------

// Networking
extern int32 g_bLT2_5AnimShare;
extern int32 g_bLT2_5TrackerSend;

// Movement and collision
extern int32 g_bLT2_5AttachRotate;
extern int32 g_bLT2_5CalcMotionInPlace;
extern int32 g_bLT2_5CalcMotionX87;
extern int32 g_bLT2_5CollideAll;
extern int32 g_bLT2_5CylinderOnce;
extern int32 g_bLT2_5IntersectLine;
extern int32 g_bLT2_5MotionStep;
extern int32 g_bLT2_5MoveResetsNodes;
extern int32 g_bLT2_5MoverX87;
extern int32 g_bLT2_5NoWorldBlockers;
extern int32 g_bLT2_5PBlockCollide;
extern int32 g_bLT2_5PolyTest;
extern int32 g_bLT2_5PushbackStale;
extern int32 g_bLT2_5StairBand;
extern int32 g_bLT2_5StairPass;

// Arithmetic
extern int32 g_bLT2_5LoadPrecision;        // geomroutines.cpp
extern int32 g_bLT2_5NodeEval;             // geomroutines.cpp
extern int32 g_bLT2_5RotationX87;          // geomroutines.cpp
extern int32 g_bLT2_5SlerpExe;             // geomroutines.cpp
extern int32 g_nLT2_5Fpu53;                // geomroutines.cpp
extern int32 g_nLT2_5InServer;             // geomroutines.cpp

// Rendering
extern int32 g_bLT2_5ModeDepth24;
extern int32 g_bLT2_5ModelBlend;
extern int32 g_bLT2_5ModelChromaKeyBlend;
extern int32 g_bLT2_5ModelLightLaw;
extern int32 g_bLT2_5ModelLightSlots;
extern int32 g_bLT2_5PieceMaterial;
extern int32 g_bLT2_5SpriteBiasNear;
extern int32 g_bLT2_5VisOff;

// Models
extern int32 g_bLT2_5ModelPieces;

// World loading
extern int32 g_bLT2_5NoLightGrid;
extern int32 g_bLT2_5ObjectLights;

// Objects and the server
extern int32 g_bLT2_5AutoDeactivateGlobal;
extern int32 g_bLT2_5DeactivateMarkOnly;
extern int32 g_bLT2_5KeepAcceleration;
extern int32 g_bLT2_5OptimizeMask;
extern int32 g_bLT2_5SelfAffectPhysics;
extern int32 g_bLT2_5SetPosRadius;         // objectmgr.cpp
extern int32 g_bLT2_5SocketMatrix;         // objectmgr.cpp

// Music
extern int32 g_bLT2_5LiveMusic;

// Client
extern int32 g_bLT2_5CommandSend;
extern int32 g_bLT2_5ConParse;
extern int32 g_bLT2_5LoadScreenFrame;      // clientmgr.cpp

#endif
