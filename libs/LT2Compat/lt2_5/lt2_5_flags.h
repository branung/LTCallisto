// lt2_5_flags.h: LT 2.5's flags for walking on walls and for collision shapes, zero here because Jupiter has no such
// movement and reused their bits; at zero AVP2 never starts walking on walls.

#ifndef __LT2_5_FLAGS_H__
#define __LT2_5_FLAGS_H__

#define FLAG2_CYLINDERPHYSICS   0
#define FLAG2_SPHEREPHYSICS     0
#define FLAG2_ORIENTMOVEMENT    0
#define FLAG2_SEMISOLID         0
#define SURF_NOWALLWALK         0

// LT 2.5's sprite screen rotation. Jupiter reused its bit and has no such rotation, so AVP2's two
// rotated overlays draw unrotated.
#define FLAG2_SPRITE_TROTATE    0

// Surface flags the client tests on a polygon it hit. Jupiter has them at the same bits, in its world header.
#ifndef SURF_SOLID
#define SURF_SOLID              (1<<0)
#endif
#ifndef SURF_INVISIBLE
#define SURF_INVISIBLE          (1<<2)
#endif

#endif // __LT2_5_FLAGS_H__
