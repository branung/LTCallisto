#ifndef __NOLFLT2KNOBS_H__
#define __NOLFLT2KNOBS_H__

/*!
    NOLF's engine knobs, one table for both shells.

    Each row is a console setting and the side it applies to. Each shell walks
    the table for its own side after the shared LT2 set, so a row here
    overrides that set. A knob both halves must agree on is one LT2_BOTH row,
    because each half compiles its own engine variables and collision code.
    On the client the walk runs before LT2Compat_ApplyLT2ClientDefaults,
    because a renderer variable must be set before SetRenderMode.
*/

#include "lt2_lt2defaults.h"

static const LT2Knob g_aNOLFLT2Knobs[] =
{
    // A model piece with no render style takes its texture's alpha test reference, as the world does
    { "LT2ModelAlphaRef",          "1", LT2_CLIENT },

    // A model piece with no render style blends by its object alpha and Additive flag
    { "LT2ModelBlend",             "1", LT2_CLIENT },

    // A sprite keeps its depth bias when it is also FLAG_REALLYCLOSE, as NOLF's muzzle flash is.
    // The server half lets FLAG_SPRITEBIAS through the flags packet.
    { "LT2SpriteBias",             "1", LT2_BOTH },

    // NOLF's Chrome: FLAG_ENVIRONMENTMAP reaches the engine's environment map pass, still gated by EnvMapEnable.
    // The server half lets the flag through the flags packet.
    { "LT2ModelEnvMap",            "1", LT2_BOTH },

    // Every optimized 2D blend mode NOLF's text uses needs surface tiles, which the renderer builds only with this
    { "OptimizeSurfaces",          "1", LT2_CLIENT },

    // Optimized 2D draws over the whole target, so a letterboxed camera doesn't clip it
    { "Optimized2DFullViewport",   "1", LT2_CLIENT },

    // A vertex animated model's stream is dynamic, because rewriting a static one every frame stalls on the GPU
    { "VAMeshDynamicVB",           "1", LT2_CLIENT },

    // The menus and folders compare key presses against Windows virtual key codes
    { "LT1VirtualKeys",            "1", LT2_CLIENT },

    // A newly set animation holds for its interpolation time with its clock stopped and no key fired
    { "LT2AnimTransition",         "1", LT2_BOTH },

    // The server's animation info applies to the client object's trackers in list order, keeping CCharacterFX's own
    { "LT2AnimInfoByOrder",        "1", LT2_CLIENT },

    // Objects deactivate after their updates stop, and the client's view wakes them.
    // Both sides, because the knob also makes the world conversion carry the VisBSP's PVS.
    { "LT2AutoDeactivate",         "1", LT2_BOTH },

    // LT1 knobs whose LT1 behavior is also LT 2.2's. The physics rows are both sides, because each half compiles its own collision code.
    // LT1CarryNoNudge: a rider goes to the mover's position plus its offset
    { "LT1CarryNoNudge",           "1", LT2_BOTH },
    // LT1MinMove: a move under MagSqr 0.0001 returns at once
    { "LT1MinMove",                "1", LT2_BOTH },
    // LT1MoveAxisMin: an axis under 0.001 is dropped for a SOLID, TOUCH_NOTIFY or CONTAINER mover
    { "LT1MoveAxisMin",            "1", LT2_BOTH },
    // LT1RotateNoMovingFlag: wm_RotateWorldModel never sets the mover's moving bit
    { "LT1RotateNoMovingFlag",     "1", LT2_BOTH },
    // LT1PlaneRecheck, LT1SweepRebuild: box movers only
    { "LT1PlaneRecheck",           "1", LT2_BOTH },
    { "LT1SweepRebuild",           "1", LT2_BOTH },
    // LT1SetupBoxCheck: a move too short to sweep ends the sweep there
    { "LT1SetupBoxCheck",          "1", LT2_BOTH },
    // LT1ZeroMoveSkip: a move under 0.0001 on every axis skips the world walk
    { "LT1ZeroMoveSkip",           "1", LT2_BOTH },
    // LT1RaySolidOnly: only solid polys stop a ray.
    // Both sides, because the client casts its own weapon rays and the server casts the AIs' sight.
    { "LT1RaySolidOnly",           "1", LT2_BOTH },
    // LT1ModelAnimNoRestart: the server ignores a request for the animation already playing.
    // Server only, because LT 2.2's client restarts it.
    { "LT1ModelAnimNoRestart",     "1", LT2_SERVER },
    // LT1SoundStep: the server updates sounds by the game step
    { "LT1SoundStep",              "1", LT2_SERVER },
    // LT1ClientIDFromOne: client ids start at 1, and 0 is no player
    { "LT1ClientIDFromOne",        "1", LT2_SERVER },

    // The music plays live: cues change on the beat, and the motifs NOLF plays sound over the cue
    { "LT2_5LiveMusic",            "1", LT2_CLIENT },
};

// The walkers' last three arguments: the set's name, the table and its length
#define NOLF_LT2_KNOBS "NOLF", g_aNOLFLT2Knobs, (unsigned)(sizeof(g_aNOLFLT2Knobs) / sizeof(g_aNOLFLT2Knobs[0]))

#endif
