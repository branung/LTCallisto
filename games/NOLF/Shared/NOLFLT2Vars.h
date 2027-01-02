#ifndef __NOLFLT2VARS_H__
#define __NOLFLT2VARS_H__

/*!
    NOLF's engine vars, one table for both shells.

    Each row is a console setting and the side it applies to. Each shell walks
    the table for its own side after the shared LT2 set, so a row here
    overrides that set. A var both halves must agree on is one LT2_BOTH row,
    because each half compiles its own engine variables and collision code.
    On the client the walk runs before LT2Compat_ApplyLT2ClientDefaults,
    because a renderer variable must be set before SetRenderMode.
*/

#include "lt2_lt2defaults.h"

static const LT2Var g_aNOLFLT2Vars[] =
{
    // A model piece with no render style takes its texture's alpha test reference, as the world does
    { "LT2ModelAlphaRef",          "1", LT2_CLIENT },

    // A model whose Chromakey flag is set is cut out by its texture even if the skin misspells AlphaRef, as the cattails' does.
    // 2 cuts such a skin at 96, and leaves one with no alpha format whole.
    { "LT2ModelChromaKey",         "2", LT2_CLIENT },

    // A model piece with no render style blends by its object alpha and Additive flag
    { "LT2ModelBlend",             "1", LT2_CLIENT },

    // A sprite keeps its depth bias when it is also FLAG_REALLYCLOSE, as NOLF's muzzle flash is.
    // The server half lets FLAG_SPRITEBIAS through the flags packet.
    { "LT2SpriteBias",             "1", LT2_BOTH },

    // NOLF's Chrome: FLAG_ENVIRONMENTMAP reaches the engine's environment map pass, still gated by EnvMapEnable.
    // The server half lets the flag through the flags packet.
    { "LT2ModelEnvMap",            "1", LT2_BOTH },

    // A door or fence whose Chromakey property is set is cut out by its texture. 2 is NOLF's own pass, which doesn't blend.
    { "LT2WorldModelChromaKey",    "2", LT2_CLIENT },

    // Glass, light beams and slides take their object's alpha, so one at 0 is hidden
    { "LT2WorldModelColor",        "1", LT2_CLIENT },

    // Every optimized 2D blend mode NOLF's text uses needs surface tiles, which the renderer builds only with this
    { "OptimizeSurfaces",          "1", LT2_CLIENT },

    // Optimized 2D draws over the whole target, so a letterboxed camera doesn't clip it
    { "Optimized2DFullViewport",   "1", LT2_CLIENT },

    // A screen wider than 4:3 shows more at the sides instead of stretching the picture
    { "WidescreenFOV",             "1", LT2_CLIENT },

    // Really close objects draw through the scene's own FOV and planes, as in LT 2.2.
    // The scope and helmet masks stand 10 units out, past Jupiter's far plane of 7.
    { "PVModelSceneFOV",           "1", LT2_CLIENT },
    { "reallyclose_near",          "0.01", LT2_CLIENT },
    { "reallyclose_far",           "1000.0", LT2_CLIENT },

    // A really close model that names its own field of view draws through it, as every player-view weapon does.
    // Without it the guns are too small and too near the middle of the screen.
    { "LT2ModelFovOffset",         "1", LT2_CLIENT },

    // A vertex animated model's stream is dynamic, because rewriting a static one every frame stalls on the GPU
    { "VAMeshDynamicVB",           "1", LT2_CLIENT },

    // The menus and folders compare key presses against Windows virtual key codes
    { "LT1VirtualKeys",            "1", LT2_CLIENT },

    // A newly set animation holds for its interpolation time with its clock stopped and no key fired
    { "LT2AnimTransition",         "1", LT2_BOTH },

    // The server's animation info applies to the client object's trackers in list order, keeping CCharacterFX's own
    { "LT2AnimInfoByOrder",        "1", LT2_CLIENT },

    // A model change keeps the added trackers, so the client can still size the player from one
    { "LT2KeepTrackers",           "1", LT2_BOTH },

    // Applies a new model's animation info again once the game has added its own trackers. Without it
    // a dead character's body vanished until it faded.
    { "LT2AnimInfoTwice",          "1", LT2_CLIENT },

    // Objects deactivate after their updates stop, and the client's view wakes them.
    // Both sides, because the var also makes the world conversion carry the VisBSP's PVS.
    { "LT2AutoDeactivate",         "1", LT2_BOTH },

    // Draw only what the level's visibility data lists for the camera's leaf.
    // Without it the airliner's cabin shows beside the airliner in M03S01's opening.
    { "LT2WorldPVS",               "1", LT2_CLIENT },

    // LT1 vars whose LT1 behavior is also LT 2.2's. The physics rows are both sides, because each half compiles its own collision code.
    // LT1CarryNoNudge: a rider goes to the mover's position plus its offset
    { "LT1CarryNoNudge",           "1", LT2_BOTH },
    // LT1MinMove: a move under MagSqr 0.0001 returns at once
    { "LT1MinMove",                "1", LT2_BOTH },
    // LT2MinMoveFirst: that return comes before the object leaves its containers, so a player can climb a ladder
    { "LT2MinMoveFirst",           "1", LT2_BOTH },
    // LT1MinMoveNaN: a move to a NaN position does nothing. A Switch with no MoveDir asks for one when it is used.
    { "LT1MinMoveNaN",             "1", LT2_BOTH },
    // LT1DimsDetach: a resize takes the object off what it stands on, so the player stands up from a crouch as in LT 2.2
    { "LT1DimsDetach",             "1", LT2_BOTH },
    // NewPlayerPhysics: the player moves as every other object does, because LT 2.2 has no separate player mover.
    // Jupiter's pushes the player out from walls, which misses lifts.
    { "NewPlayerPhysics",          "0", LT2_BOTH },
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
    // LT2CollideWithWorld: LT 2.2's own collision with walls, stairs and slopes, in place of Jupiter's
    { "LT2CollideWithWorld",       "1", LT2_BOTH },
    // LT2StairOverPoly: a ramp already walked off doesn't throw the player back
    { "LT2StairOverPoly",          "1", LT2_BOTH },
    // LT2FilePlanes: polygon planes come from the world file, as LT 2.2 reads them. Read when the level loads.
    { "LT2FilePlanes",             "1", LT2_BOTH },
    // LT1RaySolidOnly: only solid polys stop a ray.
    // Both sides, because the client casts its own weapon rays and the server casts the AIs' sight.
    { "LT1RaySolidOnly",           "1", LT2_BOTH },
    // LT2_5IntersectLine: a ray that starts on a surface doesn't hit it
    { "LT2_5IntersectLine",        "1", LT2_BOTH },
    // LT2CompPos16: positions are sent in 16 bits an axis
    { "LT2CompPos16",              "1", LT2_BOTH },
    // LT2TerrainNotSent: the client walks its own terrain sections and not the server's as well
    { "LT2TerrainNotSent",         "1", LT2_SERVER },
    // LT2MainTrackerOnly: a save brings back only a character's main animation, and the character adds the rest itself
    { "LT2MainTrackerOnly",        "1", LT2_SERVER },
    // LT2InterLinkRepeat: an object may link to another more than once, so a cutscene still hears that its last speaker is gone
    { "LT2InterLinkRepeat",        "32", LT2_SERVER },
    // LT1ServerCommands: the server gets each frame's keys before its tick, and hears of the Run Lock key
    { "LT1ServerCommands",         "1", LT2_BOTH },
    // UpdateElapsedTime: above 100 fps an object that updates every 0.01 s moves by the time since its last update,
    // so characters keep their speed
    { "UpdateElapsedTime",         "1", LT2_SERVER },
    // LT1ServerStepFloor: during demo playback the server's step is at least 0.01 s
    { "LT1ServerStepFloor",        "1", LT2_SERVER },
    // LT1ModelAnimNoRestart: the server ignores a request for the animation already playing.
    // Server only, because LT 2.2's client restarts it.
    { "LT1ModelAnimNoRestart",     "1", LT2_SERVER },
    // LT1SoundStep: the server updates sounds by the game step
    { "LT1SoundStep",              "1", LT2_SERVER },
    // LT2OwnChildModels: a save carries no list of a model's child models. With one, the normal suit kept the scuba suit's
    // animations from the level before, and jittered in shallow water
    { "LT2OwnChildModels",         "1", LT2_SERVER },
    // LT2SoundTimer: a sound is over when its own timer is, so the lines of a conversation follow each other on time
    { "LT2SoundTimer",             "1", LT2_SERVER },
    // LT1ClientIDFromOne: client ids start at 1, and 0 is no player
    { "LT1ClientIDFromOne",        "1", LT2_SERVER },

    // The music plays live: cues change on the beat, and the motifs NOLF plays sound over the cue
    { "LT2_5LiveMusic",            "1", LT2_CLIENT },

    // The room's reverb, with 3D sound on. Each room plays at its own strength, and the Sound page's slider multiplies it.
    { "LT1Reverb",                 "1", LT2_CLIENT },
    { "LT2ReverbRoomType",         "1", LT2_CLIENT },

    // LT2LocalPreLoadServerName: the client is told the level's name without ".dat". NOLF saves it and finds the mission by it
    { "LT2LocalPreLoadServerName", "1", LT2_CLIENT },

    // LT2SkyNoSaturate: Saturate doubles the world but not the sky, whose pale blue would clip to white
    { "LT2SkyNoSaturate",          "1", LT2_CLIENT },

    // LT2BlobShadows: the Shadows setting's "Circular"
    { "LT2BlobShadows",            "1", LT2_CLIENT },

    // LT2WorldDynLight: a light adds 2c - 255 to the world, scaled by LightSaturate. Without it the lighter burns the room white
    { "LT2WorldDynLight",          "1", LT2_CLIENT },

    // LT2RotSpriteWorld: a rotatable sprite is never drawn in camera space. The lighter's glow filled half the screen
    { "LT2RotSpriteWorld",         "1", LT2_CLIENT },
};

// The walkers' last three arguments: the set's name, the table and its length
#define NOLF_LT2_VARS "NOLF", g_aNOLFLT2Vars, (unsigned)(sizeof(g_aNOLFLT2Vars) / sizeof(g_aNOLFLT2Vars[0]))

#endif
