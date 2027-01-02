#ifndef __DIEHARDLT2VARS_H__
#define __DIEHARDLT2VARS_H__

// Die Hard's engine vars for both shells. Each shell walks the table for its own side right after the shared
// LT2 set, so a row here overrides that set.

// The walkers take the engine's ILTClient and ILTServer, which Die Hard's units see as CDHLTClient and
// CDHLTServer, so the declarations are read with the two macros set aside
#pragma push_macro("ILTServer")
#pragma push_macro("ILTClient")
#undef ILTServer
#undef ILTClient
#include "lt2_lt2defaults.h"
#pragma pop_macro("ILTClient")
#pragma pop_macro("ILTServer")

static const LT2Var g_aDieHardLT2Vars[] =
{
    // Off: the shared set's model light law is LT2's lerp, which Die Hard uses only on its ABC models
    { "LT2ModelLights",            "0", LT2_CLIENT },

    // Die Hard leaves prediction off, so every object is drawn where the server last put it
    { "Prediction",                "0", LT2_CLIENT },

    // The shell compares key presses against Windows virtual key codes
    { "LT1VirtualKeys",            "1", LT2_CLIENT },

    // An object that updates every 0.01 s moves by the time since its last update above 100 fps
    { "UpdateElapsedTime",         "1", LT2_SERVER },

    // Auto deactivation, which Die Hard's game code uses. Both sides, because the world conversion carries the PVS.
    { "LT2AutoDeactivate",         "1", LT2_BOTH },

    // ...and the flag it reads is the one engine variable both consoles share, set by the client's autoexec.cfg
    { "LT2_5AutoDeactivateGlobal", "1", LT2_SERVER },

    // Game objects start zeroed, because CPlayerObj's constructor leaves some members unset
    { "ZeroNewObjects",            "1", LT2_SERVER },

    // No world light is baked into the object light grid, whose cells all hold the world's ambient light
    { "LT2_5NoLightGrid",          "1", LT2_BOTH },
    // ...but nothing in Die Hard reads the mark, so a marked object is never put to sleep
    { "LT2_5DeactivateMarkOnly",   "1", LT2_SERVER },

    // FLAG_ANIMTRANSITION's hold, which Die Hard's AI sets
    { "LT2AnimTransition",         "1", LT2_BOTH },
    // ...and the flag is bit 7, as Die Hard's SDK defines it
    { "LT2AnimTransitionBit7",     "1", LT2_BOTH },

    // The client applies the server's animation records to the trackers in list order
    { "LT2AnimInfoByOrder",        "1", LT2_CLIENT },
    // ...and again after SpecialEffectNotify, which is how a CCharacterFX tracker gets its weight set
    { "LT2AnimInfoTwice",          "1", LT2_CLIENT },
    // The local PreLoadWorld gets the server's world name, which the shell splits at '/' on a quick load
    { "LT2LocalPreLoadServerName", "1", LT2_CLIENT },

    // No piece cap at load, and a hide mask of one word
    { "LT2_5ModelPieces",          "1", LT2_BOTH },

    // A model whose alpha is below full, or that is additive, blends
    { "LT2ModelBlend",             "1", LT2_CLIENT },
    // ...with the mesh draw's own blend factors and Die Hard's blend and fade Flags2 bits
    { "LT2_5ModelBlend",           "1", LT2_CLIENT },

    // A model is culled by its file's own radius times its largest scale
    { "LT2ModelGlobalRadius",      "1", LT2_CLIENT },

    // An object a script marks "visoff" skips every visibility test
    { "LT2_5VisOff",               "1", LT2_BOTH },

    // Setting a model's filenames to the model it already has keeps its animation
    { "LT2SameModelKeepsAnim",     "1", LT2_BOTH },
    // A loaded save leaves a model with the child models its own file names
    { "LT2OwnChildModels",         "1", LT2_SERVER },

    // Every light that reaches a model is a D3D point light, attenuation 0.7 + (2 / r^2) d^2, range r^2
    { "LT2_5ModelLightLaw",        "1", LT2_CLIENT },
    // ...and the first lights to arrive are kept: 4 slots, 5 with a dynamic light, the sun included
    { "LT2_5ModelLightSlots",      "1", LT2_CLIENT },

    // The render mode list reports X8R8G8B8 as 24 bits, which the Resolution menu asks for
    { "LT2_5ModeDepth24",          "1", LT2_CLIENT },

    // The music is played live: cues change on the beat, and the control file's reverb applies
    { "LT2_5LiveMusic",            "1", LT2_CLIENT },

    // FLAG_SPRITEBIAS is tested before FLAG_REALLYCLOSE
    { "LT2SpriteBias",             "1", LT2_BOTH },

    // ...and Die Hard's bias is -2.0, clamped at z 7.0, in both sprite drawers
    { "LT2_5SpriteBiasNear",       "1", LT2_CLIENT },

    // LT 2.2's environment map gate, which draws nothing new unless a config sets EnvMapEnable
    { "LT2ModelEnvMap",            "1", LT2_BOTH },

    // A FLAG2_CHROMAKEY model at full alpha is alpha tested against its texture's AlphaRef
    { "LT2ModelChromaKey",         "1", LT2_CLIENT },

    // ...and blended, so the soft edges of a keyed skin keep their alpha
    { "LT2_5ModelChromaKeyBlend",  "1", LT2_CLIENT },

    // A FLAG2_CHROMAKEY WorldModel too, drawn after the solid models and blended
    { "LT2WorldModelChromaKey",    "1", LT2_CLIENT },

    // A SURF_SPRITEANIMATE world surface loads its sprite and animates it
    { "LT2SurfaceSprite",          "1", LT2_CLIENT },

    // The LT2.5 era set: Die Hard's own movement routines, which the client's physics step goes through
    { "EngineEra",                 "4", LT2_BOTH },

    // The era set's server physics step. With it, the LT1CalcMotion and LT2_5CalcMotionInPlace rows reach neither side.
    { "LT2_5MotionStep",           "1", LT2_SERVER },

    // A model's node and socket transforms as Die Hard's server builds them
    { "LT2_5NodeEval",             "1", LT2_SERVER },
    { "LT2_5SocketMatrix",         "1", LT2_SERVER },
    // The slerp's weights as the single player engine computes them
    { "LT2_5SlerpExe",             "1", LT2_SERVER },

    // SetPos sets the object's radius from its dims, so a ray can hit a sprite
    { "LT2_5SetPosRadius",         "1", LT2_BOTH },

    // The physics step's standing branch is LT1's, which keeps gravity's part into the plane
    { "LT1CalcMotion",             "1", LT2_BOTH },

    // CalcMotion builds the move from the velocity it has just updated
    { "LT2_5CalcMotionInPlace",    "1", LT2_BOTH },

    // The same step in Die Hard's order of operations, at float precision. Client only.
    { "LT2_5CalcMotionX87",        "1", LT2_CLIENT },

    // Die Hard's rotation arithmetic
    { "LT2_5RotationX87",          "1", LT2_BOTH },
    // 53 bit precision from a world's load until its first rendered frame, as Die Hard's x87 had
    { "LT2_5LoadPrecision",        "1", LT2_BOTH },

    // The mover's collision response sums V.N in Die Hard's order, z, y, x
    { "LT2_5MoverX87",             "1", LT2_BOTH },


    // The server reads a client's commands from the frame start packet, before its tick
    { "LT1ServerCommands",         "1", LT2_BOTH },

    // While a demo plays, the client's GetTime is the recorded clock. Inert outside playback.
    { "LT1DemoClientTime",         "1", LT2_CLIENT },
    // A demo starts with the shell's random stream unseeded, because the original game had no demo system to seed it
    { "DemoShellSRand",            "0", LT2_CLIENT },
    // In a demo, the server step after a quick load is the shortest one
    { "DemoRestoreStep",           "1", LT2_SERVER },

    // While a demo plays, the server's step is at least 0.01 s. Inert outside playback.
    { "LT1ServerStepFloor",        "1", LT2_SERVER },

    // Die Hard's mover: a fixed 8.25 stair band
    { "LT2_5StairBand",            "1", LT2_BOTH },
    // ...no gap under the feet after a stair lift, one cylinder pass for a FLAG2_PLAYERCOLLIDE mover, and no world blockers
    { "LT2StairGap",               "0", LT2_BOTH },
    { "LT2_5CylinderOnce",         "1", LT2_BOTH },
    { "LT2_5NoWorldBlockers",      "1", LT2_BOTH },
    // ...and the walk takes the physics block holding the move's start, not the world's whole BSP
    { "LT2_5PBlockCollide",        "1", LT2_BOTH },
    // A MoveObject to the object's own position is a real move
    { "LT2MoveInPlace",            "1", LT2_CLIENT },

    // The mover collides every candidate, and its stair pass walks on after a lift
    { "LT2_5CollideAll",           "1", LT2_BOTH },
    { "LT2_5StairPass",            "1", LT2_BOTH },
    // A ramp already walked off doesn't throw the player back
    { "LT2StairOverPoly",          "1", LT2_BOTH },
    // A player who brushes an angled wall is moved out along it, not thrown 50 units back
    { "LT1IntersectPushback",      "1", LT2_BOTH },
    { "LT1SetupBoxCheck",          "1", LT2_BOTH },
    // Die Hard's polygon test: a fan of triangles against the first one's normal
    { "LT2_5PolyTest",             "1", LT2_BOTH },


    // A server model that moves or rotates drops its node transform cache
    { "LT2_5MoveResetsNodes",      "1", LT2_SERVER },

    // Die Hard's CanOptimizeObject keeps objects that go through the world in the world tree
    { "LT2_5OptimizeMask",         "1", LT2_SERVER },

    // AVP2's MoveAttachments: a solid world model attachment turns as a world model
    { "LT2_5AttachRotate",         "1", LT2_SERVER },

    // Die Hard's tracker time on the wire, a word share of the animation rounded down. Both sides.
    { "LT2_5AnimShare",            "1", LT2_BOTH },

    // Die Hard's writer leaves out a tracker the game has marked sent
    { "LT2_5TrackerSend",          "1", LT2_SERVER },

    // Die Hard's client sends its commands only when its change test sees a change
    { "LT2_5CommandSend",          "1", LT2_CLIENT },

    // AVP2's BSP ray walker: a shot that restarts on the glass it went through does not hit it again
    { "LT2_5IntersectLine",        "1", LT2_SERVER },

    // The stair pass keeps its hit's velocity impulse, which each floor contact adds to the velocity
    { "LT2StairImpulse",           "1", LT2_BOTH },

    // A player cylinder backing out of a wall reflects at twice the depth. Server side movers only.
    { "LT2CylinderSide2",          "1", LT2_BOTH },

    // Compressed positions are 16 bits an axis, truncated, over the world header's box
    { "LT2CompPos16",              "1", LT2_BOTH },

    // SetCurAnimTime resets the tracker and clamps to the last key, and SetCurAnim answers LT_OK
    { "LT2CurAnimTime",            "1", LT2_SERVER },
    { "LT2CurAnim",                "1", LT2_SERVER },

    // A sky WorldModel blends by its polygon 0's SURF_TRANSPARENT or SURF_ADDITIVE, with the object's alpha
    { "LT2SkyObjectAlpha",         "1", LT2_CLIENT },

    // LT1 rules Die Hard's engine kept. SetModelAnimation does not restart an animation already playing.
    { "LT1ModelAnimNoRestart",     "1", LT2_SERVER },
    // The server's tracked sounds count down by the game step
    { "LT1SoundStep",              "1", LT2_SERVER },
    // ChangeObjectDimensions detaches the object from what it stood on
    { "LT1DimsDetach",             "1", LT2_BOTH },
    // DoesBoxIntersectBSP probes three points, the sphere, then the polygons, for containers too
    { "LT1BoxBSPProbes",           "1", LT2_BOTH },
    { "LT1ContainerBSP",           "1", LT2_BOTH },
    // A tracker with no model is not done
    { "LT1InvalidAnimNotDone",     "1", LT2_BOTH },

    // The really close projection, from the scene's own FOV with planes 0.5 and 5000
    { "PVModelSceneFOV",           "1", LT2_CLIENT },
    { "reallyclose_near",          "0.5", LT2_CLIENT },
    { "reallyclose_far",           "5000.0", LT2_CLIENT },

    // Hor+ widescreen: the engine widens the scene's xFov and leaves the game's own 4:3 pair alone
    { "WidescreenFOV",             "1", LT2_CLIENT },

    // Each LTB piece's own D3D material
    { "LT2_5PieceMaterial",        "1", LT2_CLIENT },
};

#define DIEHARD_LT2_VARS	"DieHard", g_aDieHardLT2Vars, (unsigned)(sizeof(g_aDieHardLT2Vars) / sizeof(g_aDieHardLT2Vars[0]))

#endif // __DIEHARDLT2VARS_H__
