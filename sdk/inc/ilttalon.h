/*!
    ilttalon.h: the engine calls Might and Magic IX and Legends of Might and Magic make that Jupiter's
    interfaces don't answer. Their engine is Talon, a LithTech 2 build. "Client" answers over the client's
    world and "Server" over the server's. No other game uses it.
*/

#ifndef __ILTTALON_H__
#define __ILTTALON_H__

#ifndef __LTMODULE_H__
#include "ltmodule.h"
#endif

#ifndef __LTBASEDEFS_H__
#include "ltbasedefs.h"
#endif

class LTAnimTracker;

class ILTTalon : public IBase
{
public:
    interface_version(ILTTalon, 0);

    /*!
        The containers whose world tree box touches the box, up to nMax of them, in the tree's order.
        Only the boxes are tested, not the containers' BSPs. Returns how many were written.
    */
    virtual uint32 GetBoxContainers(const LTVector *pMin, const LTVector *pMax,
                                    HOBJECT *pList, uint32 nMax) = 0;

    /*!
        The first user portal of that name over every world model, case sensitive. LT_OK with the world
        model's index and the portal's index in it, or LT_NOTFOUND. Either output may be NULL.
    */
    virtual LTRESULT GetPortalInfo(const char *pName, uint32 *pWorldModel,
                                   uint32 *pPortal) = 0;

    /*!
        Stores the flags of the portal GetPortalInfo's two indices name. Returns 0, or 1 when there is
        no world or an index is out of range.
    */
    virtual uint32 SetPortalFlagsByIndex(uint32 iWorldModel, uint32 iPortal,
                                         uint8 nFlags) = 0;

    //! Stops every sound. Client only; the server answers LT_UNSUPPORTED.
    virtual LTRESULT StopAllSounds() = 0;

    //! The name of a model's animation, or NULL for an object that is not a model or an index out of range.
    virtual const char *GetAnimName(HOBJECT hObj, uint32 nAnim) = 0;

    /*!
        The tracker whose string key the client shell's OnModelKey is being told of, which Talon passed as
        a third argument. NULL at any other time, and always on the server.
    */
    virtual LTAnimTracker *GetKeyTracker() = 0;

    /*!
        The flags of the portal GetPortalInfo finds, or LT_NOTFOUND. ILTLT2_5Server's call of the same name
        searches only the first BSP that has portals.
    */
    virtual LTRESULT GetPortalFlags(const char *pName, uint32 *pFlags) = 0;

    //! Sets that portal's flags to dwFlags & PORTAL_OPEN, or LT_NOTFOUND. The clients aren't told.
    virtual LTRESULT SetPortalFlags(const char *pName, uint32 dwFlags) = 0;

    /*!
        Talon's MP3 player, one song at a time. Volumes are 0 to 127 and positions are milliseconds.
        Neither side has a player yet, so these play nothing and MP3IsPlaying is always false.
    */
    virtual void MP3Init() = 0;
    virtual void MP3Play(const char *pFilename) = 0;
    virtual void MP3Pause() = 0;
    virtual void MP3Resume() = 0;
    virtual void MP3Stop() = 0;
    virtual bool MP3IsPlaying() = 0;
    virtual uint16 MP3GetVolume() = 0;
    virtual void MP3SetVolume(uint16 nVolume) = 0;
    virtual uint32 MP3GetPosition() = 0;
    virtual void MP3SetPosition(int32 nMS) = 0;
};

#endif // __ILTTALON_H__
