#ifndef __LT2_LT2DEFAULTS_H__
#define __LT2_LT2DEFAULTS_H__

/*!
    lt2_lt2defaults.h: engine variables an LT2 game needs at LT2's behavior, not Jupiter's default.
    The counterpart of DECompat's de_lt1defaults.h. Jupiter's defaults are tuned for Jupiter content.

    LT1LightTableY is misnamed: LT1 and LT2 agree and Jupiter differs. It keeps its name for existing configs.

    Left out on purpose: the display preferences NOLF's own menus write, DrawWorldTree, whose -1 is inverted
    between the engines, and Prediction, which NOLF sets at every level start.
    LT1ObjectColor stays off, because LT2 scales a model by its color as Jupiter does; on, it zeroes every model.
    The light grid's cell size and margin belong to the world converter.
*/

class ILTClient;
class ILTServer;

//! One row of an LT2 table: a console setting and the sides it applies on, with the name bare.
//! Each walker supplies its side's prefix.
enum LT2Side { LT2_CLIENT = 1, LT2_SERVER = 2, LT2_BOTH = LT2_CLIENT | LT2_SERVER };

struct LT2Knob
{
    const char *pszName;
    const char *pszValue;
    unsigned    nSides;
};

//! Walks a table for one side in order and prints the line naming what was applied.
//! A game walks its own table with these as well.
void LT2Compat_ApplyLT2ClientKnobs(ILTClient *pClientDE, const char *pszSet, const LT2Knob *pa, unsigned n);
void LT2Compat_ApplyLT2ServerKnobs(ILTServer *pServerDE, const char *pszSet, const LT2Knob *pa, unsigned n);

//! Applies the LT2 client defaults. Safe to call more than once.
//! Call it after SetRenderMode, because some variables are registered only once the renderer exists.
void LT2Compat_ApplyLT2ClientDefaults(ILTClient *pClientDE);

//! The server twin, issuing the rows that carry LT2_SERVER.
//! Call it from OnServerInitialized before the game's own lines, so the game overrides it.
void LT2Compat_ApplyLT2ServerDefaults(ILTServer *pServerDE);

#endif  // __LT2_LT2DEFAULTS_H__
