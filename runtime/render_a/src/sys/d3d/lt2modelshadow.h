// LithTech 2.x circular model shadows
#ifndef __LT2MODELSHADOW_H__
#define __LT2MODELSHADOW_H__

class ViewParams;
class BaseObjectSet;

// Draws the circular shadow of every FLAG_SHADOW model in the set, right after the set itself
void d3d_DrawLT2ModelShadows(const ViewParams& Params, BaseObjectSet* pSet);

// Frees the blob texture
void d3d_ReleaseLT2ShadowBlob();

#endif
