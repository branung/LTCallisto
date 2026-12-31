// LithTech 1.5's group words: a mover or a ray doesn't meet an object when their words share none of their low 15 bits
#ifndef __LT1_5_OBJECT_CLIP_H__
#define __LT1_5_OBJECT_CLIP_H__

// The groups an object is in: the word ILTPhysics::SetObjectClip stored, or KISS's default
inline int32 ObjectClipOf(const LTObject *pObj)
{
	if (pObj->m_InternalFlags & IFLAG_OBJECTCLIP)
		return pObj->m_nObjectClip;
	return pObj->m_ObjectType == OT_WORLDMODEL ? 1 : (pObj->m_ObjectType == OT_CONTAINER ? 0 : 2);
}

// The groups an object's moves meet: the word ILTPhysics::SetSurfaceClipTo stored, or KISS's default
inline int32 ObjectClipToOf(const LTObject *pObj)
{
	if (pObj->m_InternalFlags & IFLAG_SURFACECLIPTO)
		return pObj->m_nSurfaceClipTo;
	return (pObj->m_ObjectType == OT_WORLDMODEL || pObj->m_ObjectType == OT_CONTAINER) ? 2 : 0x4003;
}

#endif  // __LT1_5_OBJECT_CLIP_H__
