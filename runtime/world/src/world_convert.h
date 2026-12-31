#ifndef __WORLD_CONVERT_H__
#define __WORLD_CONVERT_H__

// Runtime conversion of older worlds: LithTech 1.0's DAT v56, KISS: Psycho Circus's v127, and LithTech 2.x's DAT v66

// CWorldSharedBSP::Load requires an exact version match, so an original level is rejected before the geometry is even read.
// This reads the old format and builds the v85 image the loader already consumes.
// Each engine line has its own reader (world_read_v56.cpp for LT1 and KISS, world_read_lt2.cpp for v66 and v70), and both share the v85 writer (world_write_v85.cpp).

#include "ltbasetypes.h"
#include "ltcodes.h"

#include <string>
#include <vector>

// Most vertices a render block may hold.
// The renderer stores each index as a uint16, so an index past this wraps and the block draws nonsense.
const uint32 kWorldV56MaxBlockVerts = 65536;

// True if the buffer starts with a v56 world header
bool world_v56_IsV56(const uint8 *pData, uint32 nSize);

// True if the buffer starts with a v127 world header (KISS: Psycho Circus), which world_v56_BuildV85Image also takes
bool world_v56_IsV127(const uint8 *pData, uint32 nSize);

// Supplies a texture's pixel dimensions, which the UV normalisation needs.
// Return false to accept the 128x128 default, which scales a texture of any other size.
typedef bool (*WorldV56TexDimsFn)(const char *pszName, uint32 *pWidth, uint32 *pHeight, void *pUser);

// Reports a condition the caller should see, such as a render block past the uint16 index limit
typedef void (*WorldV56WarnFn)(const char *pszMessage, void *pUser);

// Converts a whole v56 or v127 world into the v85 image the engine loads.
// The caller owns *ppImage and frees it with world_v56_FreeImage.
// pTexDims may be NULL, in which case every texture is treated as 128x128
// bFilePlanes is the LT1FilePlanes var: polygon planes are the file's own.
LTRESULT world_v56_BuildV85Image(const uint8 *pSrc, uint32 nSrcSize, uint8 **ppImage, uint32 *pImageSize, WorldV56TexDimsFn pTexDims, 
    void *pUser, WorldV56WarnFn pWarn, void *pWarnUser, uint32 nMaxBlockVerts = kWorldV56MaxBlockVerts,
    bool bFilePlanes = false);

// LithTech 2.x worlds (DAT v66)
// Only the reader differs, the v85 synthesis is the one v56 uses.

// True if the buffer starts with a v66 or v70 world header
bool world_v66_IsV66(const uint8 *pData, uint32 nSize);

// As world_v56_BuildV85Image, for a v66 or v70 source
// bLT25Lights is the LT2_5ObjectLights var, LT 2.5's BrightScale and LightGroup rules for the object light grid.
// bNoGridLights is the LT2_5NoLightGrid var: no light reaches the object light grid, which keeps the world's ambient.
// bFilePlanes is the LT2FilePlanes var: polygon planes are the file's own.
LTRESULT world_v66_BuildV85Image(const uint8 *pSrc, uint32 nSrcSize, uint8 **ppImage, uint32 *pImageSize, WorldV56TexDimsFn pTexDims,
    void *pUser, WorldV56WarnFn pWarn, void *pWarnUser, uint32 nMaxBlockVerts = kWorldV56MaxBlockVerts, bool bLT25Lights = false,
    bool bLT25Vis = false, bool bNoGridLights = false, bool bFilePlanes = false);

// One of a v66 world's light animations: its name, frame count and shadow map flag.
// They are kept in file order, so an index is LT2's HLIGHTANIM.
// Each frame of a non-shadow animation after the base becomes light groups named by world_v66_LightGroupName.
struct WorldV66LightAnim
{
	std::string m_sName;
	uint32 m_nFrames;
	bool m_bShadowMap;
};

// The last v66 conversion's light animations, moved out.
// Any other conversion leaves it empty.
void world_v66_TakeLightAnims(std::vector<WorldV66LightAnim> &out);

// The light group carrying channel nChannel (0 R, 1 G, 2 B) of frame nFrame of animation nAnim: "LT2LA_<anim>_<frame>_<R|G|B>".
// The engine hashes it as ILTClient::GetLightGroupID does.
std::string world_v66_LightGroupName(uint32 nAnim, uint32 nFrame, uint32 nChannel);

// A v66/v70 world model's PBlockTable: a grid over the model, each cell holding its own BSP without the non-solid nodes.
// LT2's box movement walks the cell a move starts in. v85 has no such block, so it is carried beside the image.
struct WorldV66PBlocks
{
	WorldV66PBlocks() { m_Dims[0] = m_Dims[1] = m_Dims[2] = 0; }

	uint32 m_Dims[3];
	float m_CellSize[3];
	float m_Origin[3];
	std::vector<uint32> m_First;   // Per cell, its first entry
	std::vector<uint16> m_Roots;   // Per cell, an index into its own entries
	std::vector<uint16> m_Entries; // {model node, back, front}, the last two index the cell, or 0xFFFF in, 0xFFFE out
};

// A model's PBlockTable, keyed by the image offset of the model's surface block
struct WorldV66ModelPBlocks
{
	uint32 m_nOffset;
	WorldV66PBlocks m_PBlocks;
};

// The last conversion's PBlockTables, moved out. A v56 or v85 world leaves it empty.
void world_v66_TakePBlocks(std::vector<WorldV66ModelPBlocks> &out);

// A v127 model's surface group words, one for each surface, keyed like WorldV66ModelPBlocks.
// A model whose words are all 0xFFFF has no entry
struct WorldV56ModelGroups
{
	uint32 m_nOffset;
	std::vector<uint16> m_Groups;
};

// The last conversion's group words, moved out. Any world but a v127 one leaves it empty
void world_v56_TakeSurfaceGroups(std::vector<WorldV56ModelGroups> &out);

// Which polygons each VisBSP leaf of a v66/v70 world draws, for LT2WorldPVS.
// Every polygon of the main render world has a number, and m_TriPoly and m_OccluderPoly give the one each triangle and occluder came from.
const uint32 kLeafPolyNone = 0xFFFFFFFF;

struct WorldV66LeafPolies
{
	WorldV66LeafPolies() : m_nPolies(0) {}

	uint32 m_nPolies;						// How many numbers there are
	std::vector<uint32> m_LeafFirst;		// Each leaf's first entry in m_LeafPolies, plus a terminator
	std::vector<uint32> m_LeafPolies;
	std::vector<uint32> m_TriPoly;			// Per triangle, in block then file order
	std::vector<uint32> m_OccluderPoly;		// Per occluder, likewise
};

// The last conversion's leaf polygons, moved out. Empty without a VisBSP.
void world_v66_TakeLeafPolies(WorldV66LeafPolies &out);

void world_v56_FreeImage(uint8 *pImage);

// LT1CompPos: LT1's compressed world position, over the box of the last v56 or v127 world converted.
// Both answer false when no box is known
bool world_v56_LT1EncodePosition(uint16 nOut[3], const LTVector &vPos);
bool world_v56_LT1DecodePosition(LTVector &vOut, const uint16 nIn[3]);

// LT2CompPos16: LT2's compressed world position, the same encoding over the header extents of the last v66 world converted.
// Both answer false when no box is known.
bool world_v56_LT2EncodePosition(uint16 nOut[3], const LTVector &vPos);
bool world_v56_LT2DecodePosition(LTVector &vOut, const uint16 nIn[3]);

class ILTStream;

// Opens a game file by name for the texture lookup.
// Passed in since the client and server reach their file managers through different globals.
typedef ILTStream *(*WorldV56OpenFn)(const char *pszName);

// If pSrc holds a v56, v127, v66 or v70 world, returns a new read-only stream over the v85 image, otherwise NULL.
// The caller still owns pSrc. pOpen may be NULL, in which case every texture is treated as 128x128.
ILTStream *world_WrapStream(ILTStream *pSrc, WorldV56OpenFn pOpen);

// True if pStream is a wrapped image converted from a v66/v70 (LT2) world
bool world_v66_StreamIsLT2(ILTStream *pStream);

// The PBlockTable of the model whose surface block starts at nOffset, owned by the stream, or NULL when it has none
const WorldV66PBlocks *world_v66_StreamPBlocks(ILTStream *pStream, uint32 nOffset);

// The group words of the model whose surface block starts at nOffset, owned by the stream,
// or NULL when it has none or doesn't have nCount surfaces
const uint16 *world_v56_StreamSurfaceGroups(ILTStream *pStream, uint32 nOffset, uint32 nCount);

// The leaf polygons of a world converted under LT2WorldPVS, owned by the stream, or NULL when it has none
const WorldV66LeafPolies *world_v66_StreamLeafPolies(ILTStream *pStream);

#endif // __WORLD_CONVERT_H__
