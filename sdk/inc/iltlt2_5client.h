// iltlt2_5client.h: LT 2.5 client behavior Jupiter dropped, for the ported LT 2.5 games.
// LT 2.5 counts the bytes of every file its file layer opens during a level load and hands the total to the
// client shell, which draws its load screen's bar from it. Jupiter's file layer reports nothing, so a game sets a
// function here and keeps the count itself. With no function set, the file layer does what it did before.

#ifndef __ILTLT2_5CLIENT_H__
#define __ILTLT2_5CLIENT_H__

#include "ltbasedefs.h"
#include "ltmodule.h"

class ILTLT2_5Client : public IBase
{
public:
    interface_version(ILTLT2_5Client, 0);

    // Called by the client engine's df_Open for every file it opens, with the name it was asked for and the
    // file's size, on whatever thread opened it
    typedef void (*FileOpenFn)(const char *pName, uint32 nSize);

    // Sets the function; LTNULL clears it
    virtual void SetFileOpenNotify(FileOpenFn pfn) = 0;

    // Marks the frames a game draws inside a level load, its load screen's. While set, a flip does not end
    // LT2_5LoadPrecision's 53-bit window
    virtual void SetLoadScreenFrame(bool bOn) = 0;
};

#endif // __ILTLT2_5CLIENT_H__
