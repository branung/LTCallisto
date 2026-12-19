// LT2's physics and model calls, for both halves of Die Hard. Needs LT2Compat first.

#ifndef __DH_LTIFACE_H__
#define __DH_LTIFACE_H__

// LT2's physics calls that Jupiter spells differently, reached through each half's Physics()
class CDHLTPhysics : public ILTPhysics
{
public:
	using ILTPhysics::GetFrictionCoefficient;
	// ENGINE. LT2 took the coefficient by reference, and Jupiter takes a pointer.
	LTRESULT GetFrictionCoefficient(HOBJECT hObj, float &fCoeff) { return GetFrictionCoefficient(hObj, &fCoeff); }
	// ENGINE. LT2.5's name for Jupiter's SetMass.
	LTRESULT SetObjectMass(HOBJECT hObj, float fMass) { return SetMass(hObj, fMass); }
};

// LT2's model interface: its animation calls take a tracker pointer, which LT2Compat's CLTModel maps onto
// Jupiter's (object, tracker id) forms. Both forms stay callable.
class CDHLTModel : public CLTModel
{
public:
#define DH_BOTH_FORMS(f) using CLTModel::f; using ILTModel::f;
	DH_BOTH_FORMS(GetMainTracker) DH_BOTH_FORMS(GetPlaybackState) DH_BOTH_FORMS(AddTracker) DH_BOTH_FORMS(RemoveTracker)
	DH_BOTH_FORMS(GetCurAnim) DH_BOTH_FORMS(SetCurAnim) DH_BOTH_FORMS(ResetAnim) DH_BOTH_FORMS(GetLooping)
	DH_BOTH_FORMS(SetLooping) DH_BOTH_FORMS(GetPlaying) DH_BOTH_FORMS(SetPlaying) DH_BOTH_FORMS(GetWeightSet)
	DH_BOTH_FORMS(SetWeightSet) DH_BOTH_FORMS(GetCurAnimLength) DH_BOTH_FORMS(GetCurAnimTime) DH_BOTH_FORMS(SetCurAnimTime)
#undef DH_BOTH_FORMS
	using ILTModel::SetAnimRate;
	// ENGINE. LT2.5's tracker form of Jupiter's SetAnimRate.
	LTRESULT SetAnimRate(LTAnimTracker *pTracker, float fRate)
	{
		HOBJECT hObj = TrackerObject(pTracker);
		if (!hObj)
			return LT_ERROR;
		return static_cast<ILTModel *>(this)->SetAnimRate(hObj, TrackerID(pTracker), fRate);
	}
};

#endif // __DH_LTIFACE_H__
