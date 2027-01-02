
// This module defines all the engine's console variables.
// NOTE: the reason some of the variables are extern'd is because certain modules don't
// compile with engine_vars.cpp so they 'own' the variable.

#include "bdefs.h"
#include "ltbasetypes.h"
#include "concommand.h"
#include "packetdefs.h"
#include "era_vars.h"




extern float g_CV_DefaultDrawIndexedDist;

int32	g_CV_RenderEnable = LTTRUE;

int32	g_CV_PlayDemoReps = 0;	// How many times to repeat the PlayDemo.

// Set each frame by demo playback, and reset when playback stops
int32	g_nDemoClockMS = 0; // The recorded clock in ms in place of the system timer (0 = the system timer)
float	g_fDemoFrameTime = 0.0f; // The recorded server frame time in place of the measured one (0 = the measured one)
float	g_fDemoClientFrameTime = 0.0f; // The client's frame time, the same difference
int32	g_nDemoAnimMS = -1; // The client models' step, truncated to whole ms as LT1's was (-1 = the frame's own)
const char *g_DemoStopCommand = LTNULL; // A console line run when a playback stops, for the game to undo what it changed
int32	g_DemoKey = 13; // The key playback presses on the frame a <demo>.key names, for a key the recording doesn't hold (13 = Return)
int32	g_DemoTrace = 0; // Diagnostic: print each played frame's number, clock, held commands, mouse axes, and player position (0 = off)
int32	g_DemoExecFrame = 0; // Diagnostic: the recorded frame at which DemoExec runs (0 = off)
const char *g_DemoExec = LTNULL; // Diagnostic: a console line run once at DemoExecFrame, to switch something on from a state every run shares
int32	g_DemoTraceRadius = 0; // Diagnostic: DemoTrace also prints every model and world model within this distance of the player (0 = off)
const char *g_DemoShotFrames = LTNULL; // Diagnostic: a comma list of recorded frames to take a screenshot at
int32	g_bLT1ServerStepFloor = 0; // During playback the server's step is floored at 0.01 s as LT1's is
int32	g_bLT1FloorResponse = 0; // Read by Blood 2's client shell: a standing player's fall speed is left to the engine's floor response, not cleared each frame
int32	g_bDemoZeroFrame = 0; // Set by playback for a frame whose recorded clock repeats the last one
int32	g_bDemoRestoreStep = 0; // During playback the first server step after a saved game loads is the shortest one, because the recorded frame also counts the load
int32	g_nDemoRestoreClockMS = -1; // The demo clock at that load, for DemoRestoreStep (-1 = no load is waiting for its step)
int32	g_nDemoShellSRand = 1; // Playback seeds the client shell's random stream, as LT1 did (0 = leave it unseeded, for a game with no demo system of its own)
int32	g_bLT1DemoNoPrime = 0; // Playback doesn't hold recorded frame 0 for an extra frame after the world loads
int32	g_bLT1DemoClientTime = 0; // During playback the client's clock is the recording's own, as LT1's is
float	g_fDemoClientTime = 0.0f; // The recorded clock, for LT1DemoClientTime
int32	g_bLT1DemoEndConsole = 0; // At the end of a demo print LT1's two summary lines and raise the console over the running level
int32	g_LT1DeactivateTrace = 0; // Diagnostic: a line for each auto deactivation and wake
int32	g_StairTrace = 0; // Diagnostic: the next N hits of the LT1 stair step, with the plane, deepest corner, endpoints, and box

int32	g_CV_ForceNoSound = LTFALSE;
int32	g_CV_BorderlessWindow = LTFALSE; // Create the game window without a frame (fullscreen at desktop resolution)
int32	g_CV_WindowMode = -1; // 0 windowed, 1 borderless, 2 borderless over the whole screen, 3 exclusive fullscreen. -1 follows BorderlessWindow
int32	g_CV_NoSaveConfig = LTFALSE; // Skip rewriting autoexec.cfg on exit

int32	g_CV_CursorCenter = LTTRUE;	// Automatically resets the cursor to the center 
									// of the window/screen each frame

int32	g_CV_VideoDebug = LTFALSE;

int32	g_CV_DebugLoaders = LTFALSE; // Debug output for loader threads?


int32	g_CV_STracePackets = LTFALSE;
int32	g_CV_DelimitPackets = LTTRUE;

int32	g_CV_MeasurePackets = LTFALSE; // Used to have the server build compression tables.


const char	*g_CV_BindIP = LTNULL;
const char	*g_CV_IP = LTNULL;

const char*	g_CV_Console_FontTexFile = NULL;
const char*	g_CV_Console_FontFace = NULL; // System font face the console falls back to without a console font texture
const char*	g_CV_GameDataDir = NULL; // A standard install the launcher reads archives from, searched for loose data too
int32	g_CV_ConsoleFontSize = 0; // Console text size in pixels. 0 follows the screen (height / 54, at least the original 9)
int32	g_CV_NoDefaultEngineRez = 0;

int32	g_CV_ForceConsole = 0;
int32	g_CV_IPDevice = 0;
int32	g_CV_IPDebug = LTFALSE;
int32	g_CV_UDPDebug = LTFALSE;

float	g_CV_IPQueryTimeout = 30.0f;
float	g_CV_MaxFPS = 0.0f;

int32	g_CV_InputDebug = LTFALSE;
int32	g_CV_JoystickDisable = LTFALSE;

int32	g_CV_UpdateRate = DEFAULT_CLIENT_UPDATE_RATE;

int32	g_CV_ConnTroubleCount = 50;
int32	g_CV_ConnTroubleCount2 = 70;
int32	g_CV_ConnTroubleCount3 = 50;

int32	g_CV_TraceConsole = LTFALSE;

int32	g_CV_ShowFileAccess = LTFALSE;

int32	g_CV_ShowConnStats = LTFALSE;

int32	g_CV_FullLightScale = LTFALSE;

int32	g_CV_ForceClear = LTFALSE;	// Force the engine to clear the screen.

int32	g_CV_Show2DScale = LTFALSE;

// The interface upscale
float	g_CV_UI2DScaleX = 0.0f;
float	g_CV_UI2DScaleY = 0.0f;
float	g_CV_UI2DOffsetX = 0.0f;
float	g_CV_UI2DOffsetY = 0.0f;
int32	g_CV_UI2DMarginColor = -1;

// LT1 texture decoding. Doesn't touch any Jupiter textures as it's only read by dtxmgr_lt1.cpp
int32	g_bLT1Fullbrite      = 2;
int32	g_nLT1FullbriteIndex = 246;
int32	g_bLT1PaletteAlpha   = 1;

int32	g_bLocalPreLoadWorld = 1; // PreLoadWorld for a local client too, not just a remote one
int32	g_bLT1CreateInPlace = 0; // Placement move before InitialUpdate, so a new object isn't sent MID_TOUCHNOTIFY
int32	g_bLT1ModelAnimNoRestart = 0; // Ignore a request for the animation already playing.
int32	g_bLT1CalcMotion = 0; // LT1's motion for a standing object in place of Jupiter's. Set on both client and server
int32	g_bLT1StandVelStore = 0; // Retired, reads nothing: LT1MotionStep clips in place itself. Kept registered so configs naming it still resolve.
int32	g_bLT1StandGravity = 0; // A standing object keeps gravity's push into the floor, as LT1's does, so its move reaches the floor. Set on both client and server
int32	g_bLT1BoxSlide = 0; // A box physics object stopped by a world model slides, leaving LT1's 0.1 gap, unless it has FLAG_NOSLIDING. Set on both client and server
int32	g_bLT1DimsDetach = 0; // An object whose box changes size is detached from what it stood on, as in LT1. Set on both client and server
int32	g_bLT1StairSwept = 0; // The stair step's box covers the whole move and moves with each push. Needs LT1StairStep and goes with LT1WorldOnce. Set on both client and server
int32	g_bLT1WorldOnce = 0; // MoveObject collides with the main world once, after the other objects. Set on both client and server
int32	g_bLT1SoundStep = 0; // The server's tracked sounds count down by game time rather than system time. Server only
int32	g_bLT1Reverb = 0; // The room's reverb through the 3D provider's EAX names, as LT1 had it. Only the OpenAL driver answers it. Client only
int32	g_bLT1SoundOverflow = 0; // A 3D sound that finds every 3D channel taken plays on an ordinary one, instead of waiting and starting late. Client only
int32	g_bLT1AutoDeactivate = 0; // An object nothing has pinged for its deactivation time stops updating. Needs LT1 vis data. Server only
int32	g_LT1Net = 0; // A console connect speaks LithTech 1.0's protocol through CLT1Driver, to join a retail Shogo or Blood 2 server. Client only
int32	g_bLT1ServerCommands = 0; // The client sends its command states at the start of each frame, and the server keeps them for IsCommandOn and OnCommandOn, as LT1's did. Both sides
int32	g_bLT1ClientPVS = 0; // A client is only sent what LT1's visibility walk reaches from its view, filtered as LT1's, plus its forced objects unfiltered. A world without vis data sends every filed object. Server only
int32	g_bLT1FileOrder = 0; // The visibility walk meets a node's newest filed objects first, as LT1's does. Server only
int32	g_bLT1AnimTransition = 0; // A model with FLAG_ANIMTRANSITION holds a newly set animation for ModelTransitionMS, firing no string keys. Set on both client and server
int32	g_bLT1InvalidAnimNotDone = 0; // A tracker with no model or animation bound answers not stopped, as LT1, AVP2 and Die Hard do. Set on both client and server
int32	g_bLT1NetInterp = 0; // The client eases a networked object to each update over 1.1 server periods, with no velocity. Prediction 0 still turns the easing off. Set on both client and server
int32	g_bLT1WorldTouchPos = 0; // A mover's main world touch handler sees the position it was stopped at. Set on both client and server
int32	g_bLT1SolidResize = 0; // In LT1 a resize only collides for a FLAG_SOLID object, while Jupiter also collides touch notify and container objects. Set on both client and server
int32	g_bLT1BoxHitNormal = 0; // A ray hitting an object's box reports the x face's plane for every face, as LT1's box test did. Shogo sets it on the server
int32	g_bLT1IntersectLeaf = 0; // A world ray without INTERSECT_HPOLY walks the BSP's leaves with LT1's 0.1 plane tolerance, not the polygons with 0.01. Set on both client and server
int32	g_bLT1IntersectPoly = 0; // A world ray with INTERSECT_HPOLY walks the polygons with the same 0.1 plane tolerance, not Jupiter's 0.01. Set on both client and server
int32	g_bLT1PointCollide = 0; // A FLAG_POINTCOLLIDE mover meets the world as LT1's does, stopping 0.1 in front of the plane. Set on both client and server
int32	g_bLT1MoverBoxGate = 0; // A collision candidate is tested against the mover's box at its destination, not the box swept along the move. Set on both client and server
int32	g_bLT1TunnelNonsolid = 0; // A move bigger than the mover's dims takes the swept test even when the pair isn't solid, and its touch comes at the blocker's face. Set on both client and server
int32	g_bLT1GrowDim = 0; // A resize grows Y, then X, then Z, measuring the room with up to three test moves. Set on both client and server
int32	g_bLT1CarryNoNudge = 0; // A platform carries its riders without pushing them 0.1 down into it, as LT1 does. Set on both client and server
int32	g_bLT1MinMove = 0; // A move shorter than 0.01 units does nothing. Set on both client and server
int32	g_bLT1MinMoveNaN = 0; // A move to a NaN position does nothing, as LT1's x87 compare refuses it. Set on both client and server
int32	g_bLT2MinMoveFirst = 0; // A move LT1MinMove would drop returns before the object leaves its containers, so a player pressed against a ladder keeps it. Set on both client and server
int32	g_bLT1RotateNoMovingFlag = 0; // A rotating world model doesn't set IFLAG_MOVING, so its riders' own moves don't refuse it. Set on both client and server
int32	g_bLT1CompPos = 0; // Positions in game messages use LT1's 16 bit encoding over the v56 world's own box. Set on both client and server
int32	g_bLT1RemoveUnlinks = 0; // A removed object leaves the world tree at once, so later queries in the same frame don't find it. Server only
int32	g_bLT1ClientMoveMin = 0; // The client's SetObjectPos drops a move under 0.001 squared, except for camera space objects. Client only
int32	g_bLT1SpriteFlags = 0; // A sprite's FLAG_GLOWSPRITE and FLAG_SPRITEBIAS are sent to clients, as LT1's flag mask sent them. Set on both client and server
int32	g_bLT1ModelFullbrite = 0; // A model with a fullbright skin gets LT1's second pass, drawing the masked texels unlit. Client only
int32	g_bLT1ModelDynLight = 0; // A dynamic light lights a model as one object, measured at its position and added to its base color, not per vertex. Client only
int32	g_bLT1MoveAxisMin = 0; // MoveObject drops any axis of a move shorter than 0.001. Set on both client and server
int32	g_bLT1PointBoxTouch = 0; // Two objects touch when their boxes overlap, even when one is FLAG_POINTCOLLIDE. Set on both client and server
int32	g_bLT1ContainerBSP = 0; // Whether a box is in a container uses LT1's box against BSP test, not Jupiter's solid test. Goes with LT1BoxBSPProbes. Set on both client and server
int32	g_bLT1BoxBSPProbes = 0; // The box against BSP test first probes the box's center and corners for solid, as LT1's did. Set on both client and server
int32	g_bLT1EngineRand = 0; // The engine's Random, IntRandom, RandomScale, and particles use LT1's stream, seeded 123 at demo start and 543 at world start
int32	g_bLT1SetupBoxCheck = 0; // Stop a sweep SetupBox says is too short, and rebuild the box during pushback like LT1
int32	g_bLT1RaySolidOnly = 0; // Only solid polys stop a ray, so LT1 doorway polys pass shots and sight
int32	g_bLT1VirtualKeys = 0; // The client shell gets Win32 virtual key codes, as LT1 sent, not SDL keycodes
int32	g_bLT1ClientIDFromOne = 0; // Hand out client ids from 1 (LT1 reserved 0 for 'no player')
int32	g_bLT1StairStep = 0; // LT1's stair step: floor choice, push along the normal, no SURF_NOTASTEP gate
int32	g_bLT1StairDamp = 1; // Keep the stair step's velocity damping as LT1 did
int32	g_bLT1IntersectPushback = 0; // Push an embedded box along the plane normal as well as back, leaving P0 in place.
int32	g_bLT1PlaneRecheck = 0; // Push the box back out to 0.1 from every plane touched in one collide
int32	g_bLT1SweepRebuild = 0; // Rebuild the swept box after each resolution
int32	g_bLT1PolyTest = 0; // LT1's polygon against box clip test: a polygon exactly on a face is a miss
int32	g_bLT1ContainerType = 0; // An object's type (OT_CONTAINER) makes it a container (LT1 had no FLAG_CONTAINER)
int32	g_bLT1TunnelPath = 0; // Anti-tunnelling path for any move bigger than the mover's dims
int32	g_bLT1NonsolidNoDivert = 0; // Only the main world pushes a nonsolid mover
int32	g_bLT1StrikeKeep = 0; // Stop at the first repeat hit and keep the resolved position
int32	g_bLT1WorldAfterObjects = 0; // Test the main world after the object loop if the loop skipped it
int32	g_bLT1ObjectDims = 0; // Keep a partial resize and place it with a swept move
int32	g_bLT1ObjectColor = 0; // A model's object color brightens it from a (0,0,0) default rather than scaling its light
int32	g_bLT1SkyObjectTransform = 0; // Draw a sky WorldModel through its own transform so that its rotation applies
int32	g_bLT1LightTableY = 0; // Read the object light grid's y rows the right way round
int32	g_bLT1FullbriteAdd = 0; // Add the fullbright texel to the lit world rather than blend it over
int32	g_bLT1WorldSort = 0; // A WorldModel whose polygon 0 is SURF_TRANSPARENT sorts as translucent
int32	g_bLT1WorldCull = 0; // Those translucent WorldModels draw without backface culling
int32	g_bLT1PolyGridCull = 0; // Draw polygrids without backface culling
int32	g_bLT1PolyGridTexCoords = 0; // Polygrid scale is world units per texel and its pan is in texels
int32	g_bLT1PolyGridAlpha = 0; // A polygrid vertex's alpha is its color table alpha times the object's, not 255
int32	g_bLT1ModelShading = 0; // Shade models with LT1's fixed direction ramp rather than flat ambient
int32	g_bWidescreenFOV = 0; // Horizontal widescreen - widens the horizontal FOV by aspect/4:3 at render time
int32	g_CV_ConsoleEcho = 0; // The Linux console also writes every line to stdout
int32	g_CV_HeadlessWorld = 0; // Load worlds and models a renderer declines, so a build with no renderer can enter a level (for testing)
int32	g_nEngineEra = 0; // The engine line a game was built for, selecting its era set (era/era.h). 0 Jupiter, 1 LT1, 2 LT1.5, 3 LT2, 4 LT2.5
int32	g_bLT1CollideWithWorld = 0; // Under EngineEra 1, retail Shogo's world walk in place of Jupiter's and the walk vars in it. Both sides
int32	g_bLT1MotionStep = 0; // Under EngineEra 1, LT1's whole physics step in place of Jupiter's and the stand vars in it. Both sides
int32	g_bLT1WorldModelLast = 0; // A world model object binds to the LAST model of its name, compared with case, as LT1's list and strcmp do. Read at world load. Both sides
int32	g_bLT1ObjectPass = 0; // Under EngineEra 1, 25.1's MoveObject, resize and rotation in place of Jupiter's. Both sides
int32	g_bLT1ZeroMoveSkip = 0; // A world walk for a move under 0.0001 on every axis does nothing, as LT1's does. Both sides
int32	g_bLT1StandClip = 0; // A standing object's velocity into the plane it stands on is held to 10, which turns a walk up a ramp along the slope. Set on both client and server
int32	g_bLT1FilePlanes = 0; // A converted v56 or v127 world's polygon planes are the file's own, not ones made from the vertices. Read at world load. Set on both client and server
int32	g_bLT1WorldTouchAny = 0; // A mover that hits a world or world model is told when the force reaches its ignore limit, whatever its FLAG_TOUCH_NOTIFY says, and what it hit isn't told. Set on both client and server
int32	g_bLT1NonPhysicalWorldOnly = 0; // A mover that starts with neither FLAG_SOLID nor FLAG_TOUCH_NOTIFY meets the main world and no object. Server only
int32	g_bLT1SphereNoWorld = 0; // FindObjectsTouchingSphere leaves out the main world, whose object has no size in LT1. Server only
int32	g_bLT1ContainerQuery = 0; // An OT_CONTAINER with no flags is still found by container queries and by the objects that move into it. Server only
int32	g_bLT1ClientRotate = 0; // A rotated world model only has its transform set, and its box and planes wait for its next move. Client only
int32	g_bLT1ModelRamp = 0; // LT1ModelShading's ramp in full: the side facing away is almost unlit, and a FLAG_NOLIGHT model takes it too. Client only
int32	g_bLT1DynamicLightMainWorld = 0; // A dynamic light lights the main world and no world model. Client only
int32	g_bLT1FullbriteNoFog = 0; // The fullbright pass of a world surface or model is drawn without fog. Client only
// LT1Rotation is defined in geomroutines.cpp

// LithTech 1.5, KISS's engine
int32	g_bLT1_5CollideWithWorld = 0; // Under EngineEra 2, KISS's world walk in place of Jupiter's and the walk vars in it, for a box that isn't FLAG2_PLAYERCOLLIDE. Set on both client and server
int32	g_bLT1_5StairBand = 0; // A box too short for its stair band takes no stair pass. Set on both client and server
int32	g_bLT1_5SurfaceGroups = 0; // A v127 surface whose group word shares no bit with the mover's clip to word doesn't stop it. Set on both client and server
int32	g_bLT1_5ObjectGroups = 0; // An object whose clip word shares no bit with the mover's clip to word doesn't meet it, and both words are sent to clients. Set on both client and server
int32	g_bLT1_5CarryWorldModelsOnly = 0; // Only a world model carries what stands on it, and any other mover leaves it behind. Set on both client and server
int32	g_bLT1_5MoveOrder = 0; // A move meets the objects in its way in KISS's order, last found first. Set on both client and server
int32	g_bLT1_5AttachMove = 0; // An attached object goes to its parent's position plus the offset as written, and keeps its own rotation. Server only
int32	g_bLT1_5SphereOrder = 0; // The objects in a sphere come in KISS's order, which decides who a blast hurts first. Server only
int32	g_bLT1_5IntersectInside = 0; // A ray that asks for objects it starts inside only hits one it starts 1/32 or more inside, with the ray's direction as the normal. Set on both client and server
int32	g_bLT1_5RayCandidates = 0; // A ray takes FLAG_SOLID objects that share a group with it, and its filter isn't asked about the main world. Set on both client and server
int32	g_bLT1_5RayVisit = 0; // A ray only meets the objects filed at the BSP nodes it touched before it met a polygon. Set on both client and server
int32	g_bLT1_5ClientUnitBox = 0; // Rays and moves take a model the client made as one unit each way until the game sets its box. Client only
int32	g_bLT1_5NodeEval = 0; // A model node's position and rotation are worked out in KISS's order of arithmetic. Set on both client and server
int32	g_bLT1_5AxisRotation = 0; // SetupEuler, AlignRotation and RotateAroundAxis round as KISS's do. Set on both client and server
int32	g_bLT1_5AnimBindByPosition = 0; // Two of a model's animations with one name each keep their own dims and translation. Set on both client and server
int32	g_bLT1_5NetDims = 0; // A model or plain object's box is sent to clients in six bytes, and a client's networked model takes no box from its animation. Set on both client and server
int32	g_bLT1_5ModelGouraud = 0; // A model with bit 3 of its flags is lit by up to four lights, without LT1's ramp or its object color. Client only
int32	g_bLT1_5FogLast = 0; // A lightmapped surface is fogged by one pass after its texture and lightmap. Client only
int32	g_bLT1_5InputOffAxes = 0; // Turning the client's input off leaves the axis offsets as they were. Client only
int32	g_bLT1_5DemoFirstAnim = 0; // A demo's first frame animates by its own length. Client only
// The model key "animdone" is sent once when an animation that doesn't loop ends. Set on both client and server
int32	g_bThirdLawAnimDone = 0;

// LT 2.5's object light rules for a converted v66 world: a light's BrightScale multiplies its color, and a light a LightGroup names lights no object.
// Read when the world is converted so it is set before the world loads. Both sides.
int32	g_bLT2_5ObjectLights = 0;

// Die Hard bakes no world light into the object light grid: the grid keeps the world's ambient, and every light that
// lights objects is a StaticLight. Read when the world is converted and loaded, so it is set before the world loads. Both sides.
int32	g_bLT2_5NoLightGrid = 0;

// LT 2.5 loads a model with any number of pieces, where Jupiter refuses more than MAX_PIECES_PER_MODEL.
// AVP2's power loader has 68. Both sides.
int32	g_bLT2_5ModelPieces = 0;

// LT 2.5's command tokenizer: an empty "()" or "" is a one-space token rather than the end of the command, a bracket
// mid-word starts a new token, and '%' inside brackets is kept. AVP2's AI goal commands carry an empty "()". Both sides
int32	g_bLT2_5ConParse = 0;

// LT 2.5 sends each non-container object MID_AFFECTPHYSICS with its own pending move, after CalcMotion and before the move.
// Jupiter sends it to containers only. AVP2's AIs need it to arrive anywhere. Server only
int32	g_bLT2_5SelfAffectPhysics = 0;

// LT 2.5 keeps an object's acceleration from one update to the next: it clears it just before the update and restores it
// after each physics step. Jupiter clears it after every step, so AVP2's AIs walked slower the faster the frame rate. Server only
int32	g_bLT2_5KeepAcceleration = 0;

// Under LT2AutoDeactivate the countdown marks an object, and nothing puts a marked object to sleep, as in Die Hard's build.
// An object then sleeps only on OBJSTATE_AUTODEACTIVATE_NOW, so a door stays awake past its deactivation time. Server only
int32	g_bLT2_5DeactivateMarkOnly = 0;

// Die Hard's CalcMotion works through the velocity it is given, which on the client is the object's own.
// Its friction branch stores the new velocity first and computes the move from it. Both sides.
int32	g_bLT2_5CalcMotionInPlace = 0;

// Under EngineEra 4, the physics step is Die Hard's: LT2_5MotionStep on the server, LT2_5CalcMotionX87 on the client.
// Each side's is its own module's function, so each knob is read on one side only
int32	g_bLT2_5MotionStep = 0;
int32	g_bLT2_5CalcMotionX87 = 0;

// LT2_5IntersectLine: world rays walk as AVP2's engine walks them, so a ray that starts on a surface does not hit it
int32	g_bLT2_5IntersectLine = 0;
// LT2_5OptimizeMask (server): CanOptimizeObject as Die Hard has it, so an object that goes through the world stays in the tree
int32	g_bLT2_5OptimizeMask = 0;
// LT2_5AttachRotate (server): an attached world model that is solid, a container or touch notified turns with its parent through RotateWorldModel
int32	g_bLT2_5AttachRotate = 0;
// LT2_5MoveResetsNodes (server): moving or rotating a model clears its cached node transforms, as the client's moves do
int32	g_bLT2_5MoveResetsNodes = 0;
// ZeroNewObjects (server): a game object's memory is zeroed before its constructor runs, because Die Hard's objects leave members unset
int32	g_bZeroNewObjects = 0;
// UpdateElapsedTime (server): inside the update of an object on the 0.01 s cadence, GetFrameTime answers the time since its last
// update when that is longer than the frame, so an object that moves by the frame time keeps its speed above 100 fps
int32	g_bUpdateElapsedTime = 0;
// LT2_5CommandSend (client, with LT1ServerCommands): the commands go to the server only when the list of commands on changes,
// or 0.2 s after the last send, as Die Hard's client sends them
int32	g_bLT2_5CommandSend = 0;
// LT2_5MoverX87: CalculateCollisionResponse sums V.N in Die Hard's order, z, y, x
int32	g_bLT2_5MoverX87 = 0;
// LT2_5SetPosRadius (SetPos gives an object its radius) is defined beside LTObject.
// Die Hard's arithmetic to the last bit, LT2_5RotationX87, LT2_5NodeEval, LT2_5SlerpExe, LT2_5SocketMatrix
// and LT2_5LoadPrecision, is defined beside the code each switches.

// Three rules of Die Hard's mover, each set on both sides. LT2_5StairBand: the stair pass's band is a fixed
// (16 + 0.5) * 0.5. LT2_5CylinderOnce: a FLAG2_PLAYERCOLLIDE mover gets one cylinder pass, whatever it hits.
// LT2_5NoWorldBlockers: no world blocker calls, before the walk or after a cylinder hit.
int32	g_bLT2_5StairBand = 0;
int32	g_bLT2_5CylinderOnce = 0;
int32	g_bLT2_5NoWorldBlockers = 0;

// LT2_5PBlockCollide: a box, cylinder or stair walk takes the tree of the world PBlock that holds the move's start.
// The PBlocks leave out nodes whose polygons aren't solid, which the whole BSP can hide a solid polygon behind.
// Read at world load and at each move, on both sides
int32	g_bLT2_5PBlockCollide = 0;

// LT2MoveInPlace: the client's ILTPhysics::MoveObject runs a move to the object's own position, as LT2's does.
// It pushes the object out of what it overlaps. The server's still returns early
int32	g_bLT2MoveInPlace = 0;

// Four more rules of Die Hard's mover, each set on both sides.
// LT2_5CollideAll: every candidate the movement box finds is collided, with no overlap test before the move.
// LT2_5PolyTest: a polygon is tested as a fan of triangles. LT2_5StairPass: a stair pass can climb two steps,
// keeps both ends raised and counts its lift only on a move's first try. LT2_5PushbackStale: a box that starts
// inside a polygon ends its walk 50 steps back along its move, because the loop never rebuilds the box
int32	g_bLT2_5CollideAll = 0;
int32	g_bLT2_5PolyTest = 0;
int32	g_bLT2_5StairPass = 0;
int32	g_bLT2_5PushbackStale = 0;

// A model piece with its own D3D material, from a compiled LT 2.5 .ltb, is lit with it when it draws with the backup render style,
// rather than with the style's ambient 1, diffuse 0.8 and no emissive.
int32	g_bLT2_5PieceMaterial = 0;

// LT 2.5's model blend. An additive or multiply model blends at full alpha, and below full alpha or with
// FLAG2_LT2_5BLEND or FLAG2_LT2_5FADE it is drawn SRCALPHA/INVSRCALPHA by the object's alpha, a fading corpse writing z.
int32	g_bLT2_5ModelBlend = 0;

// FLAG_SPRITEBIAS pulls a sprite 2 units toward the camera, as LT 2.5's does, not 20. Client only.
int32	g_bLT2_5SpriteBiasNear = 0;

// An object with FLAG2_LT2_5VISOFF skips every visibility test, as LT 2.5's "visoff" does
int32	g_bLT2_5VisOff = 0;

// An LT2 model is culled by its file's own radius times its largest scale, as LT 2.5 culls it, not by the
// converter's bind pose radius
int32	g_bLT2ModelGlobalRadius = 0;

// LT 2.5's model light law. Every light that reaches a model is a D3D point light with attenuation
// 0.7 + (2 / r^2) d^2 and range r^2.
int32	g_bLT2_5ModelLightLaw = 0;

// A model keeps the first min(MaxModelLights, 16) lights to reach it and drops the rest, with four device lights,
// or five with a dynamic one, as LT 2.5 does. Jupiter ranks them and folds the rest into the ambient.
int32	g_bLT2_5ModelLightSlots = 0;

// LT2_5LiveMusic: DirectMusic segments are synthesized as they are heard, by one performance for the level, on the
// beat or measure the control file or the segment asks for, with the control file's reverb and the game's volume in
// hundredths of a dB. Read when a level's music loads.
int32	g_bLT2_5LiveMusic = 0;

// The render mode list reports an X8R8G8B8 mode as 24 bits, as LT 2.5's renderer does
int32	g_bLT2_5ModeDepth24 = 0;

// A model with no render style of its own is alpha-tested by its skin's AlphaRef, as a world surface is.
// Without it NOLF's masked foliage draws as solid quads.
int32	g_bLT2ModelAlphaRef = 0;

// An opaque model carrying FLAG2_LT2CHROMAKEY is drawn after the other solid models, alpha-tested GREATER
// against its skin's AlphaRef or 0, as LT2 draws AVP2's aliens.
// 2 is NOLF's: a skin whose DTX flags name no alpha format is not cut, as LT2 loads it without its alpha,
// and a skin with no AlphaRef is cut at 96 instead of 0.
int32	g_bLT2ModelChromaKey = 0;

// The chroma-key model pass also blends SRCALPHA / INVSRCALPHA, as Die Hard's engine does, so a keyed skin's
// soft edges blend instead of drawing solid. Needs LT2ModelChromaKey.
int32	g_bLT2_5ModelChromaKeyBlend = 0;

// An opaque WorldModel carrying FLAG2_LT2CHROMAKEY is drawn after the chroma-key models, alpha-tested and
// blended, a lightmapped face as texture times lightmap. 2 is LT 2.2's pass, which only alpha tests and doubles
// the lightmap under Saturate, as on any other wall.
int32	g_bLT2WorldModelChromaKey = 0;

// A model with an object alpha below 1 blends, FLAG2_ADDITIVE or FLAG2_MULTIPLY choosing the factors and the
// fog color. LT1ObjectColor's blend without LT1's object color.
int32	g_bLT2ModelBlend = 0;

// A translucent WorldModel whose polygon 0 is SURF_ADDITIVE is drawn ONE/ONE with the fog color 0, as LT2 draws it.
// 2 keeps the fog color, as Legends of Might and Magic does
int32	g_bLT2WorldModelAdditive = 0;

// A translucent WorldModel whose polygon 0 is SURF_TRANSPARENT takes its object's color and alpha, as LT2's does,
// and isn't drawn at alpha 0
int32	g_bLT2WorldModelColor = 0;

// A sky WorldModel blends by its polygon 0's surface flags, as LT2's does, and a transparent dome at alpha 0 isn't drawn
int32	g_bLT2SkyObjectAlpha = 0;

// Saturate doesn't brighten a sky WorldModel, as in LT2. Doubled, a pale sky clips to white
int32	g_bLT2SkyNoSaturate = 0;

// A dynamic light adds 2c - 255 to the world, scaled by LightSaturate, as in LT2. Jupiter adds the whole colour
int32	g_bLT2WorldDynLight = 0;

// A rotatable sprite is drawn in the world even when it is FLAG_REALLYCLOSE, as in LT2. NOLF's lighter glow is one
int32	g_bLT2RotSpriteWorld = 0;

// LT2's circular shadow under a FLAG_SHADOW model that says ShadowEnable, while MaxModelShadows is above 0
int32	g_bLT2BlobShadows = 0;

// FLAG_SPRITEBIAS biases a FLAG_REALLYCLOSE sprite too, as LT2's does, and is sent to clients. Set on both client and server.
int32	g_bLT2SpriteBias = 0;

// A model whose first flags word carries bit 5, LT2's FLAG_ENVIRONMENTMAP, gets the chrome pass in LT2's frame,
// and the bit is sent to clients. Set on both client and server.
int32	g_bLT2ModelEnvMap = 0;

// A world surface whose texture is a sprite (.spr) takes the sprite's frame 0 at load - as LT2's loader does - instead of trying the file as a DTX
int32	g_bLT2SurfaceSprite = 0;

// LT2's model light law: the sun lerps from the ambient by N.L, and a light is accepted when |model - light| - VisRadius
// < radius, blends a cone from inner to outer color, and adds color * (1 - d^2/r^2) * (L.N) with L fixed per model.
// Drawn exactly by a vertex shader where the mesh allows, otherwise as one directional light per light. Client side.
int32	g_bLT2ModelLights = 0;

// An object moves in a frame only when the step's squared length is over 0.001, not 0.0001. Server only
int32	g_bLT2FrameMoveMin = 0;

// LT2's resize: LT1GrowDim's probes and axis order, and a partial resize is kept. The embed checks stay LT1ObjectDims's
int32	g_bLT2ObjectDims = 0;

// LT 2.x's stair pass keeps the velocity impulse of each plane it steps onto, so a walking player's gravity is cancelled along
// the slope. Jupiter discards it
int32	g_bLT2StairImpulse = 0;
// A player cylinder backing out of a wall reflects along it at twice the depth, as LT 2.x's does. Jupiter uses once
int32	g_bLT2CylinderSide2 = 0;
// The clearance a stair lift adds above the floor. LT 2.x adds none
float	g_fLT2StairGap = 0.01f;
// A compressed world position uses LT2's encoding: 16 bits an axis, truncated, over the v66 world's header extents.
// Only for a converted v66 world. Set on both client and server.
int32	g_bLT2CompPos16 = 0;
// The server doesn't send its own copy of an LT2 terrain section, because the client makes one too and would walk the
// terrain twice. Server only
int32	g_bLT2TerrainNotSent = 0;
// Loading a save restores a model's main animation tracker and no other, as in LT 2.2, because NOLF's characters add theirs
// again when they load. With both, each load and save added a set until the model was full and the load crashed. Server only
int32	g_bLT2MainTrackerOnly = 0;
// The most links one object may have to one other. LT 2.2 makes one each time it's asked and breaks one at a time, so an
// object that remembers another in two places needs two. LT 2.2 has no limit, but NOLF's triggers link at every touch and
// a save counts links in 16 bits. 0 or 1 keeps a single link. Server only
int32	g_nLT2InterLinkRepeat = 0;
// A tracked sound is done when its timer is, at its duration plus half of it or 0.5 s, whichever is less. Jupiter adds more
// to a long sound and also waits for every client to finish it. Server only
int32	g_bLT2SoundTimer = 0;
// Needs LT1Reverb. A room plays at its own strength and decay, as in LT 2.2, which sent the sound card only its type.
// The game's volume multiplies that strength, from 0 to 2. Client only
int32	g_bLT2ReverbRoomType = 0;
// Under EngineEra 3, a box or cylinder moves through the world by LT 2.2's own stair pass and sweep in place of Jupiter's
// and the walk vars in it. Set on both client and server.
int32	g_bLT2CollideWithWorld = 0;
// A converted v66 world's polygon planes are the file's own, which LT 2.2 collides with. Ones made from the vertices
// are a few millionths off. Read at world load. Set on both client and server.
int32	g_bLT2FilePlanes = 0;

// LT 2.x's server SetCurAnim answers LT_OK, and setting the playing animation again sends CF_FORCEMODELINFO,
// so the client restarts it too
int32	g_bLT2CurAnim = 0;
// LT 2.x's server SetCurAnimTime stores the time and resets the tracker at it, so no blend is left running
int32	g_bLT2CurAnimTime = 0;

// LT2's object auto deactivation, under the server's AutoDeactivate console variable. A countdown marks an object, and at the
// end of the frame the client's PVS walk wakes what it reaches and the rest sleep. The converter reads it too, so the VisBSP
// keeps its PVS, which means it must be set before the world loads, on both sides
int32	g_bLT2AutoDeactivate = 0;

// Draw only the polygons and objects the VisBSP lists for the camera's leaf, as LT2's renderer does, even where more is in plain view.
// A camera outside every leaf draws everything. It needs the PVS LT2AutoDeactivate makes the conversion keep, so both are set
// before the world loads. 2 also prints each change of leaf. Client only
int32	g_bLT2WorldPVS = 0;

// A model with FLAG_ANIMTRANSITION holds a newly set animation for that animation's own interpolation time, which the v12
// converter then writes into the model. LT1AnimTransition's gate without its ModelTransitionMS fallback. Both sides
int32	g_bLT2AnimTransition = 0;
// With LT2AnimTransition, the hold is asked for by bit 7 of the object's flags, LT2's FLAG_ANIMTRANSITION, not Jupiter's bit 22
int32	g_bLT2AnimTransitionBit7 = 0;
// The server's animation records go to the client object's own trackers in list order, and none is added or removed.
// Jupiter matches by id and removes every tracker the server didn't name, the client shell's included
int32	g_bLT2AnimInfoByOrder = 0;
// A model whose file changes keeps the trackers the game added, restarted on the new model, as in LT2
// Jupiter frees them, and NOLF's client then can't size the player
int32	g_bLT2KeepTrackers = 0;
// With LT2AnimInfoByOrder, a new model's records are applied again after SpecialEffectNotify, so a tracker the client shell
// added there gets its weight set. Otherwise a model whose animation never changes is never drawn
int32	g_bLT2AnimInfoTwice = 0;

// A local client's PreLoadWorld gets the world as the server was asked for it, in the game's own spelling, 
// as LT2's model_SetWorldName gave it.
int32	g_bLT2LocalPreLoadServerName = 0;
char	g_szLT2ServerWorldName[_MAX_PATH] = "";

// AutoDeactivate as an engine variable, one value either console sets, as Die Hard binds it. With LT2_5AutoDeactivateGlobal
// LT2AutoDeactivate reads it in place of the server console's variable, because Die Hard's client sets it and its server never does
int32	g_nAutoDeactivate = 0;
int32	g_bLT2_5AutoDeactivateGlobal = 0;

// A tracker's time goes to the client as Die Hard sends it, a word share of the animation's length, to within a millisecond
// rounded down. Jupiter rounds up to 8 ms and runs the client ahead. The wire changes, so set it on both sides or neither
int32	g_bLT2_5AnimShare = 0;
// An animation update leaves out a tracker the game has marked sent: the game writes 4 into its send word when it
// changes the tracker, the writer sends it once and stores 2, and a tracker holding 2 is no longer sent
int32	g_bLT2_5TrackerSend = 0;
// Giving a model the model it already has keeps its animation, as LT2 restarts only a tracker that is invalid or on
// another model. Jupiter restarts every tracker on animation 0
int32	g_bLT2SameModelKeepsAnim = 0;
// A model restored from a save has only the child models its own file names, as LT2 saves no list of them. Jupiter adds
// the saved list to whatever model the game creates the object with
int32	g_bLT2OwnChildModels = 0;

// The rest of this group is the engine Might and Magic IX and Legends of Might and Magic share, LithTech's Talon branch.

// Movement and collision, each set on both client and server unless it says otherwise.
// A move under LT1MoverBoxGate is tested against the main world with the box it ends in too, not the box it sweeps
int32	g_bLT2WorldBoxGate = 0;
// The push test asks a box against a BSP by three point probes and a sphere before any polygon, and a container gets the same test
int32	g_bLT2BoxStatus = 0;
// With LT2BoxStatus, a standing stair stepper's low corner is probed twice LT2StairGap lower, so its feet count as on the floor
int32	g_bLT2BoxFloorTie = 0;
// Every pair of a cylinder mover, or of a move longer than the mover's box, is pushed as a world model is, solid or not
int32	g_bLT2PushNonsolid = 0;
// Under LT1MoverBoxGate, a world model or container is tested with the box its move sweeps, so a turning door doesn't pull back what its edge has passed
int32	g_bLT2ModelSweep = 0;
// A long move pushed out of a solid box restarts its scan with the box it had before the push, so it can be pushed out twice
int32	g_bLT2StalePushBox = 0;
// A world walk runs the stair pass for a move of no length, and only skips the sweep for one under 0.0001 on every axis
int32	g_bLT2ShortMove = 0;
// Two colliding boxes lose the velocity that runs away from the other object. Jupiter takes the velocity that runs into it
int32	g_bLT2CollideAway = 0;
// The player's cylinder is tested where each step ends and pushed straight out of the nearest edge. Jupiter sweeps it from the start
int32	g_bLT2Cylinder = 0;
// The physics step is LT1's whole CalcMotion, without an era set to select it
int32	g_bLT2MotionStep = 0;
// A polygon both ends of a box's move straddle counts only when the box is inside the polygon's edges
int32	g_bLT2EdgeGate = 0;
// The stair pass measures its lift from the swept box's deepest bottom corner and moves both ends along the plane's normal
int32	g_bLT2StairCorner = 0;
// With LT2StairCorner, the stair pass finds a player's polygons with the swept box too, not the player's cylinder
int32	g_bLT2StairBoxTest = 0;
// The stair band is a quarter of the box, and no stepper is asked
int32	g_bLT2StairQuarterBand = 0;
// A stair lift counts as a hit only on a move's first try
int32	g_bLT2StairHitFirstWalk = 0;
// The stair pass also takes a plane steeper than 45 degrees, down to a normal.y of 0.1, and pushes the box out of it horizontally
int32	g_bLT2StairSteep = 0;
// With LT2_5StairPass, a plane steeper than 45 degrees turns the velocity by the flattened plane it pushes along, not the polygon's own
int32	g_bLT2StairFlat = 0;
// A stair pass lifts the box straight up onto the part of a walkable polygon that is under it. Off, it lifts to the polygon's
// plane wherever the box is, so a ramp already walked off throws the player back. For LT2CollideWithWorld and LT2_5StairPass, both sides
int32	g_bLT2StairOverPoly = 0;
// A ray tests a world model or container with FLAG_BOXPHYSICS as its box, not polygon by polygon
int32	g_bLT2RayBoxPhysics = 0;
// A terrain section goes on the world tree node it was cut for, so a ray in one cell doesn't meet its neighbors too
int32	g_bLT2TerrainNode = 0;

// What the server updates and sends. Server only.
// Only a visible or forced object is sent to a client
int32	g_bLT2SendNeedsVisible = 0;
// An object with unguaranteed net flags is sent only after a change or when its own refresh comes due, not on every update
int32	g_bLT2UnguaranteedChanged = 0;
// A client is sent what it can see from its view and what is within 10000 units, with the player's own list on top. Needs LT2AutoDeactivate
int32	g_bLT2ClientPVS = 0;
// With LT2AutoDeactivate, an object whose countdown ran out is asked with MID_DEACTIVATING, and sleeps at once unless it refuses
int32	g_bLT2DeactivateAsk = 0;
// An object whose deactivation time is 0.111 or 0.112 is never updated, which is how the game marks one that needs no updates
int32	g_bLT2NoUpdateMark = 0;
// A ping doesn't wake an object with that mark. Needs LT2AutoDeactivate
int32	g_bLT2PingSkipMark = 0;
// A change to the second flags word is sent only when it isn't FLAG2_PLAYERCOLLIDE alone and that flag is set
int32	g_bLT2Flags2Send = 0;
// An object made by CreateObjectProps can still read its property string in MID_INITIALUPDATE
int32	g_bLT2SpawnPropsInUpdate = 0;

// Animation. Server only.
// MID_MODELSTRINGKEY's float says whether the key came from a tracker other than the main one. Jupiter always passes 0
int32	g_bLT2KeyTracker = 0;
// Setting an animation rate to the rate it has sends nothing
int32	g_bLT2AnimRate = 0;

// Sound.
// A client is told of a sound only within twice its outer radius. Server only
int32	g_bLT2SoundSendRange = 0;
// A sound StopAllSounds ended is still updated once, so the client reports it finished to the server. Client only
int32	g_bLT2SoundDoneReport = 0;
// A loaded sound buffer is used again only for a file first looked up as a sound. Set on both client and server
int32	g_bLT2SoundTypeOnly = 0;

// Rendering. Client only.
// The frame is cleared to the BackgroundR, G and B console variables, not to the color the game passes
int32	g_bLT2ClearColor = 0;
// A sprite farther than DrawSpriteDist or a dynamic light farther than DynamicLightDist isn't drawn
int32	g_bLT2DrawDist = 0;
// A model whose command string names a FadeSpriteTex is drawn translucent by its skin's own alpha, which is how MM9's trees are cut out
int32	g_bLT2FadeSprite = 0;
// Bit 4 of a particle system's flags is additive, not Jupiter's PS_USEROTATION. 1 also draws it with the fog color 0, and 2 keeps the fog color
int32	g_bLT2ParticleAdditive = 0;
// A FLAG2_ADDITIVE model is translucent at full alpha too, and with LT2ModelBlend it draws ONE/ONE with the fog color 0
int32	g_bLT2ModelAdditiveFull = 0;
// An uncompressed texture without a 4444, 5551 or fullbright flag has no alpha, as LT2 loads it as 565. Read when a texture is created
int32	g_bLT2TextureAlpha = 0;

// Client only.
// GetPixel and SetPixel work on the screen, which MM9 reads for its saved game pictures
int32	g_bLT2ScreenPixel = 0;
// Not a console variable. GetPixel sets it around its screen lock, so the renderer can answer from a copy of the screen
int32	g_bD3DLockScreenReadOnly = 0;
// A local game's StartGame request says whether the world's own objects are loaded and run. MM9 loads a saved game without them
int32	g_bLT2StartGameFlags = 0;
// ClearInput does nothing while a demo plays, so a key the recording holds isn't read as a new press
int32	g_bLT2DemoNoClearInput = 0;

int32	g_CV_MasterPaletteMode = 2;

int32	g_CV_ModelTransitionMS = 200;

int32	g_CV_ModelOnlyUpdateDirtyTrackers = 1;

float	g_CV_LatencySim = 0.0f;	// Simulate latency.
float	g_CV_DropRate = 0.0f;   // Simulate packet drops - affects both client and server at the same time

int32	g_CV_InputRate=0;		// The amount of time an input sample is spread over in milliseconds


int32	g_bForceRemote = LTFALSE;	// Force remote connection even if it's local.. less efficient.
int32	g_bShowRunningTime = LTFALSE;	// Shows how long the engine has been running.
LTBOOL	g_bNullRender = LTFALSE;	// Set this when using NullRender.. the engine
									// will do things to make it work better. 

LTBOOL	g_CV_CollideParticles = LTTRUE;	// Should marked particle systems handle collisions with other objects?

LTBOOL	g_CV_HighPriority = LTFALSE;	// Should the process be set into high priority?

int32	g_bLocalDebug = LTFALSE;
int32	g_bPrediction = LTTRUE;
int32	g_nPredictionLines = 0; // Draw lines showing the results of client-side prediction
  								// 0 = no lines   1 = track prediction   >1 = stop 
int32	g_TransportDebug = 0;
int32	g_CV_ParseNet_Incoming = 0; // Parse incoming network packets
int32	g_CV_ParseNet_Outgoing = 0; // Parse outgoing network packets
int32   g_CV_ParseNet = 0; // Parse network packets going either direction
int32	g_ClientSleepMS = 0;
int32	g_ShowTickCounts = 0;
int32	g_bShowMemStats = LTFALSE;
int32	g_bDebugStrings = LTFALSE;
int32	g_bDebugPackets = LTFALSE;
int32	g_CV_NetMaxQueue = 32;

float	g_CV_MaxExtrapolateTime = 0.5f;  // Maximum amount of time to extrapolate a position

float	g_CV_NearRoundoff = 0.001f; // Max distance to consider two points in the same place

LTVector	g_ConsoleModelAdd(0.0f, 0.0f, 0.0f);
LTVector	g_ConsoleModelDirAdd(0.0f, 0.0f, 0.0f);
LTCommandVar	*g_pNameVar = LTNULL;
LTBOOL		g_bUpdateServer = LTTRUE;

int32	g_nSoundDebugLevel = 0;
// A sound with a filter can be a 3D sound too, and its echo fades out after it. NOLF's menu sets it. Client only.
int32	g_bSoundFilterMix = 0;
const char*	g_CV_SoundDriver = NULL; // "DirectSound" makes a Windows build with OpenAL use the DirectSound driver. Read when the sound starts
// Whether the OpenAL driver is heard while another window is in front. DirectSound isn't, so Windows starts at 0
#ifdef _WIN32
int32	g_nSoundInBackground = 0;
#else
int32	g_nSoundInBackground = 1;
#endif
LTBOOL	g_bSoundShowCounts = LTFALSE;
int32	g_nMusicTrace = 0; // One line per LT1 music section sequenced, rendered and started. Off by default

int32	g_bErrorLog = LTFALSE;
int32	g_bAlwaysFlushLog = LTFALSE;

int32	g_CV_BitDepth = 32;
LTBOOL  g_bHWTnLDisabled = LTFALSE;
int32	g_bSoftware = LTFALSE;
int32	g_ScreenWidth = 640, g_ScreenHeight = 480;
int32	g_CV_ShowFrameRate = LTFALSE;
int32	g_nConsoleLines = 6;
LTBOOL  g_bConsoleEnable = LTTRUE;
char	g_SSFile[_MAX_PATH + 1] = "Screenshot";
const char *g_CV_ScreenshotFormat = LTNULL; // The format F12 saves screenshots in: "bmp", or PNG by default

int32	g_bDoExtraObjectStuff = LTFALSE;

LTBOOL	g_bMusicEnable = LTTRUE;
LTBOOL	g_bSoundEnable = LTTRUE;
int32	g_CV_ForceSoundDisable = LTFALSE; // Force it to not initialize music or sound (behind the game's back).

float	g_fLodScale = 1.0f;

// Framerate for server logic.
float	g_ServerFPS = 30.0f;
#ifdef DE_SERVER_COMPILE
int32	g_LockServerFPS = 0;
#endif // DE_SERVER_COMPILE

// Scale the time to make things go slower or faster.
float	g_ServerTimeScale = 1.0f;

// If an object moves to a position with coord larger than this, it'll complain in the console.
float	g_DebugMaxPos = 0.0f;

// If they do a SetObjectDims larger than this, it'll complain in the console.
float	g_DebugMaxDims = 3000.0f;

int32	g_CV_ShowGameTime = LTFALSE;

int32	g_CV_ShowClassTicks = LTFALSE;
const char	*g_CV_ShowClassTicksSpecific = LTNULL;

int32	g_CV_ShowSphereFindTicks = LTFALSE;

// Console attributes
int32	g_CV_ConsoleHistoryLen = 20;
int32	g_CV_ConsoleBufferLen = 500;
float	g_CV_ConsoleAlpha = 1.0f;		// Note : OptimizeSurfaces must be 1 for this to have any effect
float	g_CV_ConsoleFillAlpha = 0.8f;	// The console background's opacity. ConsoleAlpha is too thin at the 0.25 Jupiter games save
int32	g_CV_ConsoleLeft = -1;	// Note : Negative values move the edge away from the screen edge by
int32	g_CV_ConsoleTop = -1;	//	that positive fraction of the screen dimension.  (-1 = no offset)
int32	g_CV_ConsoleRight = -1;
int32	g_CV_ConsoleBottom = -2;

// The LithTech DirectMusic console output level
int32	g_CV_LTDMConsoleOutput = 2;

int32	g_CV_CompressLightGrid		 = 2;

int32	g_CV_DrawDebugGeometry		 = 0;
int32	g_CV_DebugModelRez           = 0;


//Texture groups, used to control offsetting of Mip Maps when they are loaded, thus allowing
//us to not waste any memory loading mips higher than those that we are going to use. Note that
//this define needs to match the one in the texture loading code. This is ugly, but there is no
//shared header.
#define MAX_TEXTURE_GROUPS 4
int32	g_CV_TextureMipMapOffset	= 0;
int32	g_CV_TextureGroupOffset[MAX_TEXTURE_GROUPS];

#ifdef LITHTECH_ESD
int32 g_CV_LTRConsoleOutput = 1;
#endif // LITHTECH_ESD

//int32 g_CV_ShowFrameRate = 0;
int32 g_CV_OrientFrameRate = 0;

// default client port number, range: 0 or (recommended) 1024 - 65535.
// [default] value of zero means "let system choose the port number".
int32 g_CV_IPClientPort = 0;			// base of IPClientPort range.  See additional description info in udpdriver.cpp
int32 g_CV_IPClientPortRange = 1;		// client port range
int32 g_CV_IPClientPortMRU = 0;			// most-recently-used client port

int32 g_CV_BandwidthTargetClient = 256000; // client send bandwidth target in bits-per-second (n/a for local unless "ForceRemote" is set)
int32 g_CV_BandwidthTargetServer = 256000; // server send bandwidth target in bits-per-second (n/a for local unless "ForceRemote" is set)

int32 g_CV_NewPlayerPhysics = 1;	// Use the new player physics

int32 g_CV_UDPSimulatePacketLoss = 0;
int32 g_CV_UDPSimulateCorruption = 0;

//------------------------------------------------------------------
//------------------------------------------------------------------
// The main table of command variables
//------------------------------------------------------------------
//------------------------------------------------------------------

static LTEngineVar g_LTEngineVars[] =
{
	EV_STRING("BindIP", &g_CV_BindIP),
	EV_STRING("IP", &g_CV_IP),

	EV_STRING("Console_FontTexFile", &g_CV_Console_FontTexFile),
	EV_STRING("Console_FontFace", &g_CV_Console_FontFace),
	EV_STRING("GameDataDir", &g_CV_GameDataDir),
	EV_LONG("ConsoleFontSize", &g_CV_ConsoleFontSize),
	EV_LONG("NoDefaultEngineRez", &g_CV_NoDefaultEngineRez),

	EV_LONG("RenderEnable", &g_CV_RenderEnable),
	EV_LONG("PlayDemoReps", &g_CV_PlayDemoReps),
	EV_LONG("DemoClockMS", &g_nDemoClockMS),
	EV_FLOAT("DemoFrameTime", &g_fDemoFrameTime),
	EV_FLOAT("DemoClientFrameTime", &g_fDemoClientFrameTime),
	EV_LONG("DemoAnimMS", &g_nDemoAnimMS),
	EV_STRING("DemoStopCommand", &g_DemoStopCommand),
	EV_LONG("DemoTrace", &g_DemoTrace),
	EV_LONG("DemoKey", &g_DemoKey),
	EV_LONG("DemoExecFrame", &g_DemoExecFrame),
	EV_STRING("DemoExec", &g_DemoExec),
	EV_STRING("ScreenshotFormat", &g_CV_ScreenshotFormat),
	EV_LONG("DemoTraceRadius", &g_DemoTraceRadius),
	EV_STRING("DemoShotFrames", &g_DemoShotFrames),
	EV_LONG("LT1ServerStepFloor", &g_bLT1ServerStepFloor),
	EV_LONG("LT1FloorResponse", &g_bLT1FloorResponse),
	EV_LONG("DemoRestoreStep", &g_bDemoRestoreStep),
	EV_LONG("DemoShellSRand", &g_nDemoShellSRand),
	EV_LONG("LT1DemoNoPrime", &g_bLT1DemoNoPrime),
	EV_LONG("LT1DemoClientTime", &g_bLT1DemoClientTime),
	EV_LONG("LT1DemoEndConsole", &g_bLT1DemoEndConsole),
	EV_LONG("LT1DeactivateTrace", &g_LT1DeactivateTrace),
	EV_LONG("StairTrace", &g_StairTrace),
	EV_LONG("ForceNoSound", &g_CV_ForceNoSound),
	
	EV_LONG("CursorCenter", &g_CV_CursorCenter),
	EV_LONG("BorderlessWindow", &g_CV_BorderlessWindow),
	EV_LONG("WindowMode", &g_CV_WindowMode),
	EV_LONG("NoSaveConfig", &g_CV_NoSaveConfig),
	

	EV_LONG("VideoDebug", &g_CV_VideoDebug),
	EV_LONG("DebugLoaders", &g_CV_DebugLoaders),
	EV_LONG("MeasurePackets", &g_CV_MeasurePackets),
	
	EV_LONG("STracePackets", &g_CV_STracePackets),
	EV_LONG("DelimitPackets", &g_CV_DelimitPackets),
	EV_LONG("ForceConsole", &g_CV_ForceConsole),
	EV_LONG("IPDevice", &g_CV_IPDevice),
	EV_LONG("IPDebug", &g_CV_IPDebug),
	EV_LONG("UDPDebug", &g_CV_UDPDebug),
	EV_LONG("InputDebug", &g_CV_InputDebug),
	EV_LONG("UpdateRate", &g_CV_UpdateRate),
	EV_LONG("InputRate", &g_CV_InputRate),
	EV_LONG("ForceRemote", &g_bForceRemote),
	EV_LONG("DebugLevel", &g_DebugLevel),
	EV_LONG("ShowRunningTime", &g_bShowRunningTime),
	EV_LONG("NullRender", &g_bNullRender),
	EV_LONG("LocalDebug", &g_bLocalDebug),
	EV_LONG("TransportDebug", &g_TransportDebug),
	EV_LONG("ParseNet_Incoming", &g_CV_ParseNet_Incoming),
	EV_LONG("ParseNet_Outgoing", &g_CV_ParseNet_Outgoing),
	EV_LONG("ParseNet", &g_CV_ParseNet),
	EV_LONG("NetMaxQueue", &g_CV_NetMaxQueue),
	EV_LONG("ClientSleepMS", &g_ClientSleepMS),
	EV_LONG("ShowTickCounts", &g_ShowTickCounts),
	EV_LONG("ShowMemStats", &g_bShowMemStats),
	EV_LONG("Prediction", &g_bPrediction),
	EV_LONG("PredictionLines", &g_nPredictionLines),
	EV_LONG("DebugStrings", &g_bDebugStrings),
	EV_LONG("DebugPackets", &g_bDebugPackets),
	EV_LONG("DoExtraObjectStuff", &g_bDoExtraObjectStuff),
	EV_LONG("CollideParticles", &g_CV_CollideParticles),
	EV_LONG("SoundShowCounts", &g_bSoundShowCounts),
	EV_LONG("SoundDebugLevel", &g_nSoundDebugLevel),
	EV_LONG("SoundFilterMix", &g_bSoundFilterMix),
	EV_STRING("SoundDriver", &g_CV_SoundDriver),
	EV_LONG("SoundInBackground", &g_nSoundInBackground),
	EV_LONG("MusicTrace", &g_nMusicTrace),
	EV_LONG("ErrorLog", &g_bErrorLog),
	EV_LONG("AlwaysFlushLog", &g_bAlwaysFlushLog),
	EV_LONG("ShowFrameRate", &g_CV_ShowFrameRate),
	EV_LONG("NumConsoleLines", &g_nConsoleLines),
	EV_LONG("ConsoleEnable", &g_bConsoleEnable),
	EV_LONG("ScreenWidth", &g_ScreenWidth),
	EV_LONG("ScreenHeight", &g_ScreenHeight),
	EV_LONG("Software", &g_bSoftware),
	EV_LONG("BitDepth", &g_CV_BitDepth),
	EV_LONG("HWTnLDisabled", &g_bHWTnLDisabled),
	EV_LONG("MusicEnable", &g_bMusicEnable),
	EV_LONG("SoundEnable", &g_bSoundEnable),
	EV_LONG("ForceSoundDisable", &g_CV_ForceSoundDisable),
	EV_LONG("ShowSphereFindTicks", &g_CV_ShowSphereFindTicks),
	EV_LONG("ShowClassTicks", &g_CV_ShowClassTicks),
	EV_STRING("ShowClassTicksSpecific", &g_CV_ShowClassTicksSpecific),
	EV_LONG("ShowGameTime", &g_CV_ShowGameTime),
	EV_LONG("JoystickDisable", &g_CV_JoystickDisable),
	EV_LONG("TraceConsole", &g_CV_TraceConsole),
	EV_LONG("ShowFileAccess", &g_CV_ShowFileAccess),
	EV_LONG("Show2DScale", &g_CV_Show2DScale),
	EV_FLOAT("UI2DScaleX", &g_CV_UI2DScaleX),
	EV_FLOAT("UI2DScaleY", &g_CV_UI2DScaleY),
	EV_FLOAT("UI2DOffsetX", &g_CV_UI2DOffsetX),
	EV_FLOAT("UI2DOffsetY", &g_CV_UI2DOffsetY),
	EV_LONG("UI2DMarginColor", &g_CV_UI2DMarginColor),
	EV_LONG("LT1Fullbrite", &g_bLT1Fullbrite),
	EV_LONG("LT1FullbriteIndex", &g_nLT1FullbriteIndex),
	EV_LONG("LT1PaletteAlpha", &g_bLT1PaletteAlpha),
	EV_LONG("LocalPreLoadWorld", &g_bLocalPreLoadWorld),
	EV_LONG("LT1CreateInPlace", &g_bLT1CreateInPlace),
	EV_LONG("LT1ModelAnimNoRestart", &g_bLT1ModelAnimNoRestart),
	EV_LONG("LT1CalcMotion", &g_bLT1CalcMotion),
	EV_LONG("LT1StandVelStore", &g_bLT1StandVelStore),
	EV_LONG("LT1DimsDetach", &g_bLT1DimsDetach),
	EV_LONG("LT1StairSwept", &g_bLT1StairSwept),
	EV_LONG("LT1WorldOnce", &g_bLT1WorldOnce),
	EV_LONG("LT1SoundStep", &g_bLT1SoundStep),
	EV_LONG("LT1Reverb", &g_bLT1Reverb),
	EV_LONG("LT1SoundOverflow", &g_bLT1SoundOverflow),
	EV_LONG("LT1AutoDeactivate", &g_bLT1AutoDeactivate),
	EV_LONG("LT1Net", &g_LT1Net),
	EV_LONG("LT1ServerCommands", &g_bLT1ServerCommands),
	EV_LONG("LT1ClientPVS", &g_bLT1ClientPVS),
	EV_LONG("LT1FileOrder", &g_bLT1FileOrder),
	EV_LONG("LT1AnimTransition", &g_bLT1AnimTransition),
	EV_LONG("LT1InvalidAnimNotDone", &g_bLT1InvalidAnimNotDone),
	EV_LONG("LT1NetInterp", &g_bLT1NetInterp),
	EV_LONG("LT1WorldTouchPos", &g_bLT1WorldTouchPos),
	EV_LONG("LT1SolidResize", &g_bLT1SolidResize),
	EV_LONG("LT1BoxHitNormal", &g_bLT1BoxHitNormal),
	EV_LONG("LT1IntersectLeaf", &g_bLT1IntersectLeaf),
	EV_LONG("LT1IntersectPoly", &g_bLT1IntersectPoly),
	EV_LONG("LT1PointCollide", &g_bLT1PointCollide),
	EV_LONG("LT1MoverBoxGate", &g_bLT1MoverBoxGate),
	EV_LONG("LT1TunnelNonsolid", &g_bLT1TunnelNonsolid),
	EV_LONG("LT1GrowDim", &g_bLT1GrowDim),
	EV_LONG("LT1CarryNoNudge", &g_bLT1CarryNoNudge),
	EV_LONG("LT1MinMove", &g_bLT1MinMove),
	EV_LONG("LT1MinMoveNaN", &g_bLT1MinMoveNaN),
	EV_LONG("LT2MinMoveFirst", &g_bLT2MinMoveFirst),
	EV_LONG("LT1RotateNoMovingFlag", &g_bLT1RotateNoMovingFlag),
	EV_LONG("LT1CompPos", &g_bLT1CompPos),
	EV_LONG("LT1RemoveUnlinks", &g_bLT1RemoveUnlinks),
	EV_LONG("LT1ClientMoveMin", &g_bLT1ClientMoveMin),
	EV_LONG("LT1SpriteFlags", &g_bLT1SpriteFlags),
	EV_LONG("LT1ModelFullbrite", &g_bLT1ModelFullbrite),
	EV_LONG("LT1ModelDynLight", &g_bLT1ModelDynLight),
	EV_LONG("LT1MoveAxisMin", &g_bLT1MoveAxisMin),
	EV_LONG("LT1PointBoxTouch", &g_bLT1PointBoxTouch),
	EV_LONG("LT1ContainerBSP", &g_bLT1ContainerBSP),
	EV_LONG("LT1BoxBSPProbes", &g_bLT1BoxBSPProbes),
	EV_LONG("LT1EngineRand", &g_bLT1EngineRand),
	EV_LONG("LT1SetupBoxCheck", &g_bLT1SetupBoxCheck),
	EV_LONG("LT1RaySolidOnly", &g_bLT1RaySolidOnly),
	EV_LONG("LT1VirtualKeys", &g_bLT1VirtualKeys),
	EV_LONG("LT1ClientIDFromOne", &g_bLT1ClientIDFromOne),
	EV_LONG("LT1StairStep", &g_bLT1StairStep),
	EV_LONG("LT1StandGravity", &g_bLT1StandGravity),
	EV_LONG("LT1BoxSlide", &g_bLT1BoxSlide),
	EV_LONG("LT1StairDamp", &g_bLT1StairDamp),
	EV_LONG("LT1IntersectPushback", &g_bLT1IntersectPushback),
	EV_LONG("LT1PlaneRecheck", &g_bLT1PlaneRecheck),
	EV_LONG("LT1SweepRebuild", &g_bLT1SweepRebuild),
	EV_LONG("LT1PolyTest", &g_bLT1PolyTest),
	EV_LONG("LT1ContainerType", &g_bLT1ContainerType),
	EV_LONG("LT1TunnelPath", &g_bLT1TunnelPath),
	EV_LONG("LT1NonsolidNoDivert", &g_bLT1NonsolidNoDivert),
	EV_LONG("LT1StrikeKeep", &g_bLT1StrikeKeep),
	EV_LONG("LT1WorldAfterObjects", &g_bLT1WorldAfterObjects),
	EV_LONG("LT1ObjectDims", &g_bLT1ObjectDims),
	EV_LONG("LT1ObjectColor", &g_bLT1ObjectColor),
	EV_LONG("LT1SkyObjectTransform", &g_bLT1SkyObjectTransform),
	EV_LONG("LT1LightTableY", &g_bLT1LightTableY),
	EV_LONG("LT1FullbriteAdd", &g_bLT1FullbriteAdd),
	EV_LONG("LT1WorldSort", &g_bLT1WorldSort),
	EV_LONG("LT1WorldCull", &g_bLT1WorldCull),
	EV_LONG("LT1PolyGridCull", &g_bLT1PolyGridCull),
	EV_LONG("LT1PolyGridTexCoords", &g_bLT1PolyGridTexCoords),
	EV_LONG("LT1PolyGridAlpha", &g_bLT1PolyGridAlpha),
	EV_LONG("LT1ModelShading", &g_bLT1ModelShading),
	EV_LONG("WidescreenFOV", &g_bWidescreenFOV),
	EV_LONG("ConsoleEcho", &g_CV_ConsoleEcho),
	EV_LONG("HeadlessWorld", &g_CV_HeadlessWorld),
	EV_LONG("EngineEra", &g_nEngineEra),
	EV_LONG("LT1CollideWithWorld", &g_bLT1CollideWithWorld),
	EV_LONG("LT1MotionStep", &g_bLT1MotionStep),
	EV_LONG("LT1WorldModelLast", &g_bLT1WorldModelLast),
	EV_LONG("LT1ObjectPass", &g_bLT1ObjectPass),
	EV_LONG("LT1ZeroMoveSkip", &g_bLT1ZeroMoveSkip),
	EV_LONG("LT1StandClip", &g_bLT1StandClip),
	EV_LONG("LT1FilePlanes", &g_bLT1FilePlanes),
	EV_LONG("LT1WorldTouchAny", &g_bLT1WorldTouchAny),
	EV_LONG("LT1NonPhysicalWorldOnly", &g_bLT1NonPhysicalWorldOnly),
	EV_LONG("LT1SphereNoWorld", &g_bLT1SphereNoWorld),
	EV_LONG("LT1ContainerQuery", &g_bLT1ContainerQuery),
	EV_LONG("LT1ClientRotate", &g_bLT1ClientRotate),
	EV_LONG("LT1Rotation", &g_bLT1Rotation),
	EV_LONG("LT1ModelRamp", &g_bLT1ModelRamp),
	EV_LONG("LT1DynamicLightMainWorld", &g_bLT1DynamicLightMainWorld),
	EV_LONG("LT1FullbriteNoFog", &g_bLT1FullbriteNoFog),
	EV_LONG("LT1_5CollideWithWorld", &g_bLT1_5CollideWithWorld),
	EV_LONG("LT1_5StairBand", &g_bLT1_5StairBand),
	EV_LONG("LT1_5SurfaceGroups", &g_bLT1_5SurfaceGroups),
	EV_LONG("LT1_5ObjectGroups", &g_bLT1_5ObjectGroups),
	EV_LONG("LT1_5CarryWorldModelsOnly", &g_bLT1_5CarryWorldModelsOnly),
	EV_LONG("LT1_5MoveOrder", &g_bLT1_5MoveOrder),
	EV_LONG("LT1_5AttachMove", &g_bLT1_5AttachMove),
	EV_LONG("LT1_5SphereOrder", &g_bLT1_5SphereOrder),
	EV_LONG("LT1_5IntersectInside", &g_bLT1_5IntersectInside),
	EV_LONG("LT1_5RayCandidates", &g_bLT1_5RayCandidates),
	EV_LONG("LT1_5RayVisit", &g_bLT1_5RayVisit),
	EV_LONG("LT1_5ClientUnitBox", &g_bLT1_5ClientUnitBox),
	EV_LONG("LT1_5NodeEval", &g_bLT1_5NodeEval),
	EV_LONG("LT1_5AxisRotation", &g_bLT1_5AxisRotation),
	EV_LONG("LT1_5AnimBindByPosition", &g_bLT1_5AnimBindByPosition),
	EV_LONG("LT1_5NetDims", &g_bLT1_5NetDims),
	EV_LONG("LT1_5ModelGouraud", &g_bLT1_5ModelGouraud),
	EV_LONG("LT1_5FogLast", &g_bLT1_5FogLast),
	EV_LONG("LT1_5InputOffAxes", &g_bLT1_5InputOffAxes),
	EV_LONG("LT1_5DemoFirstAnim", &g_bLT1_5DemoFirstAnim),
	EV_LONG("ThirdLawAnimDone", &g_bThirdLawAnimDone),
	EV_LONG("LT2_5ObjectLights", &g_bLT2_5ObjectLights),
	EV_LONG("LT2_5NoLightGrid", &g_bLT2_5NoLightGrid),
	EV_LONG("LT2_5ModelPieces", &g_bLT2_5ModelPieces),
	EV_LONG("LT2_5ConParse", &g_bLT2_5ConParse),
	EV_LONG("LT2_5SelfAffectPhysics", &g_bLT2_5SelfAffectPhysics),
	EV_LONG("LT2_5KeepAcceleration", &g_bLT2_5KeepAcceleration),
	EV_LONG("LT2_5DeactivateMarkOnly", &g_bLT2_5DeactivateMarkOnly),
	EV_LONG("LT2_5CalcMotionInPlace", &g_bLT2_5CalcMotionInPlace),
	EV_LONG("LT2_5MotionStep", &g_bLT2_5MotionStep),
	EV_LONG("LT2_5CalcMotionX87", &g_bLT2_5CalcMotionX87),
	EV_LONG("LT2_5IntersectLine", &g_bLT2_5IntersectLine),
	EV_LONG("LT2_5OptimizeMask", &g_bLT2_5OptimizeMask),
	EV_LONG("LT2_5AttachRotate", &g_bLT2_5AttachRotate),
	EV_LONG("LT2_5MoveResetsNodes", &g_bLT2_5MoveResetsNodes),
	EV_LONG("ZeroNewObjects", &g_bZeroNewObjects),
	EV_LONG("UpdateElapsedTime", &g_bUpdateElapsedTime),
	EV_LONG("LT2_5CommandSend", &g_bLT2_5CommandSend),
	EV_LONG("LT2_5SetPosRadius", &g_bLT2_5SetPosRadius),
	EV_LONG("LT2_5MoverX87", &g_bLT2_5MoverX87),
	EV_LONG("LT2_5RotationX87", &g_bLT2_5RotationX87),
	EV_LONG("LT2_5NodeEval", &g_bLT2_5NodeEval),
	EV_LONG("LT2_5SlerpExe", &g_bLT2_5SlerpExe),
	EV_LONG("LT2_5SocketMatrix", &g_bLT2_5SocketMatrix),
	EV_LONG("LT2_5LoadPrecision", &g_bLT2_5LoadPrecision),
	EV_LONG("LT2_5StairBand", &g_bLT2_5StairBand),
	EV_LONG("LT2_5CylinderOnce", &g_bLT2_5CylinderOnce),
	EV_LONG("LT2_5NoWorldBlockers", &g_bLT2_5NoWorldBlockers),
	EV_LONG("LT2_5PBlockCollide", &g_bLT2_5PBlockCollide),
	EV_LONG("LT2MoveInPlace", &g_bLT2MoveInPlace),
	EV_LONG("LT2_5CollideAll", &g_bLT2_5CollideAll),
	EV_LONG("LT2_5PolyTest", &g_bLT2_5PolyTest),
	EV_LONG("LT2_5StairPass", &g_bLT2_5StairPass),
	EV_LONG("LT2_5PushbackStale", &g_bLT2_5PushbackStale),
	EV_LONG("LT2_5PieceMaterial", &g_bLT2_5PieceMaterial),
	EV_LONG("LT2_5ModelBlend", &g_bLT2_5ModelBlend),
	EV_LONG("LT2_5SpriteBiasNear", &g_bLT2_5SpriteBiasNear),
	EV_LONG("LT2_5VisOff", &g_bLT2_5VisOff),
	EV_LONG("LT2ModelGlobalRadius", &g_bLT2ModelGlobalRadius),
	EV_LONG("LT2_5ModelLightLaw", &g_bLT2_5ModelLightLaw),
	EV_LONG("LT2_5ModelLightSlots", &g_bLT2_5ModelLightSlots),
	EV_LONG("LT2_5ModeDepth24", &g_bLT2_5ModeDepth24),
	EV_LONG("LT2_5LiveMusic", &g_bLT2_5LiveMusic),
	EV_LONG("LT2SurfaceSprite", &g_bLT2SurfaceSprite),
	EV_LONG("LT2ModelAlphaRef", &g_bLT2ModelAlphaRef),
	EV_LONG("LT2ModelChromaKey", &g_bLT2ModelChromaKey),
	EV_LONG("LT2_5ModelChromaKeyBlend", &g_bLT2_5ModelChromaKeyBlend),
	EV_LONG("LT2WorldModelChromaKey", &g_bLT2WorldModelChromaKey),
	EV_LONG("LT2ModelBlend", &g_bLT2ModelBlend),
	EV_LONG("LT2WorldModelAdditive", &g_bLT2WorldModelAdditive),
	EV_LONG("LT2SpriteBias", &g_bLT2SpriteBias),
	EV_LONG("LT2SkyObjectAlpha", &g_bLT2SkyObjectAlpha),
	EV_LONG("LT2SkyNoSaturate", &g_bLT2SkyNoSaturate),
	EV_LONG("LT2WorldDynLight", &g_bLT2WorldDynLight),
	EV_LONG("LT2RotSpriteWorld", &g_bLT2RotSpriteWorld),
	EV_LONG("LT2BlobShadows", &g_bLT2BlobShadows),
	EV_LONG("LT2WorldModelColor", &g_bLT2WorldModelColor),
	EV_LONG("LT2ModelEnvMap", &g_bLT2ModelEnvMap),
	EV_LONG("LT2ModelLights", &g_bLT2ModelLights),
	EV_LONG("LT2ObjectDims", &g_bLT2ObjectDims),
	EV_LONG("LT2FrameMoveMin", &g_bLT2FrameMoveMin),
	EV_LONG("LT2StairImpulse", &g_bLT2StairImpulse),
	EV_LONG("LT2CylinderSide2", &g_bLT2CylinderSide2),
	EV_FLOAT("LT2StairGap", &g_fLT2StairGap),
	EV_LONG("LT2CompPos16", &g_bLT2CompPos16),
	EV_LONG("LT2TerrainNotSent", &g_bLT2TerrainNotSent),
	EV_LONG("LT2MainTrackerOnly", &g_bLT2MainTrackerOnly),
	EV_LONG("LT2InterLinkRepeat", &g_nLT2InterLinkRepeat),
	EV_LONG("LT2SoundTimer", &g_bLT2SoundTimer),
	EV_LONG("LT2ReverbRoomType", &g_bLT2ReverbRoomType),
	EV_LONG("LT2CollideWithWorld", &g_bLT2CollideWithWorld),
	EV_LONG("LT2FilePlanes", &g_bLT2FilePlanes),
	EV_LONG("LT2CurAnim", &g_bLT2CurAnim),
	EV_LONG("LT2CurAnimTime", &g_bLT2CurAnimTime),
	EV_LONG("LT2AutoDeactivate", &g_bLT2AutoDeactivate),
	EV_LONG("LT2WorldPVS", &g_bLT2WorldPVS),
	EV_LONG("LT2AnimTransition", &g_bLT2AnimTransition),
	EV_LONG("LT2AnimTransitionBit7", &g_bLT2AnimTransitionBit7),
	EV_LONG("LT2AnimInfoByOrder", &g_bLT2AnimInfoByOrder),
	EV_LONG("LT2KeepTrackers", &g_bLT2KeepTrackers),
	EV_LONG("LT2AnimInfoTwice", &g_bLT2AnimInfoTwice),
	EV_LONG("LT2LocalPreLoadServerName", &g_bLT2LocalPreLoadServerName),
	EV_LONG("AutoDeactivate", &g_nAutoDeactivate),
	EV_LONG("LT2_5AutoDeactivateGlobal", &g_bLT2_5AutoDeactivateGlobal),
	EV_LONG("LT2_5AnimShare", &g_bLT2_5AnimShare),
	EV_LONG("LT2_5TrackerSend", &g_bLT2_5TrackerSend),
	EV_LONG("LT2SameModelKeepsAnim", &g_bLT2SameModelKeepsAnim),
	EV_LONG("LT2OwnChildModels", &g_bLT2OwnChildModels),
	EV_LONG("LT2WorldBoxGate", &g_bLT2WorldBoxGate),
	EV_LONG("LT2BoxStatus", &g_bLT2BoxStatus),
	EV_LONG("LT2BoxFloorTie", &g_bLT2BoxFloorTie),
	EV_LONG("LT2PushNonsolid", &g_bLT2PushNonsolid),
	EV_LONG("LT2ModelSweep", &g_bLT2ModelSweep),
	EV_LONG("LT2StalePushBox", &g_bLT2StalePushBox),
	EV_LONG("LT2ShortMove", &g_bLT2ShortMove),
	EV_LONG("LT2CollideAway", &g_bLT2CollideAway),
	EV_LONG("LT2Cylinder", &g_bLT2Cylinder),
	EV_LONG("LT2MotionStep", &g_bLT2MotionStep),
	EV_LONG("LT2EdgeGate", &g_bLT2EdgeGate),
	EV_LONG("LT2StairCorner", &g_bLT2StairCorner),
	EV_LONG("LT2StairBoxTest", &g_bLT2StairBoxTest),
	EV_LONG("LT2StairQuarterBand", &g_bLT2StairQuarterBand),
	EV_LONG("LT2StairHitFirstWalk", &g_bLT2StairHitFirstWalk),
	EV_LONG("LT2StairSteep", &g_bLT2StairSteep),
	EV_LONG("LT2StairFlat", &g_bLT2StairFlat),
	EV_LONG("LT2StairOverPoly", &g_bLT2StairOverPoly),
	EV_LONG("LT2RayBoxPhysics", &g_bLT2RayBoxPhysics),
	EV_LONG("LT2TerrainNode", &g_bLT2TerrainNode),
	EV_LONG("LT2SendNeedsVisible", &g_bLT2SendNeedsVisible),
	EV_LONG("LT2UnguaranteedChanged", &g_bLT2UnguaranteedChanged),
	EV_LONG("LT2ClientPVS", &g_bLT2ClientPVS),
	EV_LONG("LT2DeactivateAsk", &g_bLT2DeactivateAsk),
	EV_LONG("LT2NoUpdateMark", &g_bLT2NoUpdateMark),
	EV_LONG("LT2PingSkipMark", &g_bLT2PingSkipMark),
	EV_LONG("LT2Flags2Send", &g_bLT2Flags2Send),
	EV_LONG("LT2SpawnPropsInUpdate", &g_bLT2SpawnPropsInUpdate),
	EV_LONG("LT2KeyTracker", &g_bLT2KeyTracker),
	EV_LONG("LT2AnimRate", &g_bLT2AnimRate),
	EV_LONG("LT2SoundSendRange", &g_bLT2SoundSendRange),
	EV_LONG("LT2SoundDoneReport", &g_bLT2SoundDoneReport),
	EV_LONG("LT2SoundTypeOnly", &g_bLT2SoundTypeOnly),
	EV_LONG("LT2ClearColor", &g_bLT2ClearColor),
	EV_LONG("LT2DrawDist", &g_bLT2DrawDist),
	EV_LONG("LT2FadeSprite", &g_bLT2FadeSprite),
	EV_LONG("LT2ParticleAdditive", &g_bLT2ParticleAdditive),
	EV_LONG("LT2ModelAdditiveFull", &g_bLT2ModelAdditiveFull),
	EV_LONG("LT2TextureAlpha", &g_bLT2TextureAlpha),
	EV_LONG("LT2ScreenPixel", &g_bLT2ScreenPixel),
	EV_LONG("LT2StartGameFlags", &g_bLT2StartGameFlags),
	EV_LONG("LT2DemoNoClearInput", &g_bLT2DemoNoClearInput),
	EV_LONG("FullLightScale", &g_CV_FullLightScale),
	EV_LONG("ForceClear", &g_CV_ForceClear),
	EV_LONG("ModelTransitionMS", &g_CV_ModelTransitionMS),
	EV_LONG("HighPriority", &g_CV_HighPriority),
	EV_LONG("ShowConnStats", &g_CV_ShowConnStats),
	EV_LONG("MasterPaletteMode", &g_CV_MasterPaletteMode),

	EV_LONG("LTDMConsoleOutput", &g_CV_LTDMConsoleOutput),

	EV_LONG("MipMapOffset", &g_CV_TextureMipMapOffset),
	EV_LONG("GroupOffset0", &g_CV_TextureGroupOffset[0]),
	EV_LONG("GroupOffset1", &g_CV_TextureGroupOffset[1]),
	EV_LONG("GroupOffset2", &g_CV_TextureGroupOffset[2]),
	EV_LONG("GroupOffset3", &g_CV_TextureGroupOffset[3]),
	
	EV_CVAR("Name", &g_pNameVar),

	#ifdef LITHTECH_ESD
	EV_LONG("LTRConsoleOutput", &g_CV_LTRConsoleOutput),
	#endif // LITHTECH_ESD

	EV_FLOAT("DefaultDrawIndexedDist", &g_CV_DefaultDrawIndexedDist),
	EV_FLOAT("MaxFPS", &g_CV_MaxFPS),
	EV_FLOAT("LatencySim", &g_CV_LatencySim),
	EV_FLOAT("DropRate", &g_CV_DropRate),
	EV_FLOAT("LODScale", &g_fLodScale),
	EV_FLOAT("DebugMaxDims", &g_DebugMaxDims),
	EV_FLOAT("DebugMaxPos", &g_DebugMaxPos),
	EV_FLOAT("TimeScale", &g_ServerTimeScale),
	EV_FLOAT("MaxExtrapolateTime", &g_CV_MaxExtrapolateTime),
	EV_FLOAT("NearRoundoff", &g_CV_NearRoundoff),

	EV_LONG("ConsoleHistoryLen", &g_CV_ConsoleHistoryLen),
	EV_LONG("ConsoleBufferLen", &g_CV_ConsoleBufferLen),
	EV_FLOAT("ConsoleAlpha", &g_CV_ConsoleAlpha),
	EV_FLOAT("ConsoleFillAlpha", &g_CV_ConsoleFillAlpha),
	EV_LONG("ConsoleLeft", &g_CV_ConsoleLeft),
	EV_LONG("ConsoleTop", &g_CV_ConsoleTop),
	EV_LONG("ConsoleRight", &g_CV_ConsoleRight),
	EV_LONG("ConsoleBottom", &g_CV_ConsoleBottom),

	EV_LONG("DrawDebugGeometry", &g_CV_DrawDebugGeometry),
	
	EV_LONG("CompressLightGrid", &g_CV_CompressLightGrid),

	//EV_LONG("ShowFrameRate", &g_CV_ShowFrameRate),
	EV_LONG("OrientFrameRate", &g_CV_OrientFrameRate),	

	// default client IP port number
	EV_LONG("IPClientPort", &g_CV_IPClientPort),				 // IP port number (numeric range: 0 - 65535)
	EV_LONG("IPClientPortRange", &g_CV_IPClientPortRange),		 // port number range (0 - N where N should be pretty small)
	EV_LONG("IPClientPortMRU", &g_CV_IPClientPortMRU),			 // MRU port number
		
	EV_LONG("BandwidthTargetClient", &g_CV_BandwidthTargetClient), // in bytes-per-sec
	EV_LONG("BandwidthTargetServer", &g_CV_BandwidthTargetServer), // in bytes-per-sec

	#ifdef DE_SERVER_COMPILE
	EV_FLOAT("ServerFPS", &g_ServerFPS),						 // server frames-per-second
	EV_LONG("LockServerFPS", &g_LockServerFPS),					 // force delay between frames to achieve lock rate if running too fast
	#endif // DE_SERVER_COMPILE

	EV_LONG("DebugModelRez", &g_CV_DebugModelRez),

	EV_LONG("NewPlayerPhysics", &g_CV_NewPlayerPhysics),

	EV_LONG("UDPSimulatePacketLoss", &g_CV_UDPSimulatePacketLoss),
	EV_LONG("UDPSimulateCorruption", &g_CV_UDPSimulateCorruption),

	EV_LONG("ModelOnlyUpdateDirtyTrackers", &g_CV_ModelOnlyUpdateDirtyTrackers),
};


// Functions that other modules call.
LTEngineVar* GetEngineVars() {return g_LTEngineVars;}
int GetNumEngineVars() {return sizeof(g_LTEngineVars) / sizeof(LTEngineVar);}

