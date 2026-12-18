#include "lt2_message.h"

#include <string.h>


/* ========================================================================== *
    CLT2PendingSends: where a message started by StartMessage* is bound until EndMessage sends it.
    A full table refuses rather than grows, because 64 open messages is a leak.
    Each module compiling this gets its own copy of the statics.
 * ========================================================================== */

namespace
{
    // A ceiling far above any legitimate depth
    const uint32 kMaxPending = 64;

    CLT2PendingSends::SEntry s_Entries[kMaxPending];
    uint32                   s_nCount = 0;
}


void CLT2PendingSends::Add(const SEntry& entry)
{
    if (s_nCount >= kMaxPending)
    {
        // Refuses, because overwriting a live entry would send another message to this destination.
        // EndMessage then drops this message; Count() finds the path that never ends its messages.
        return;
    }

    s_Entries[s_nCount] = entry;
    ++s_nCount;
}


bool CLT2PendingSends::Take(ILTMessage_Write* pMsg, SEntry& entryOut)
{
    for (uint32 i = 0; i < s_nCount; ++i)
    {
        if (s_Entries[i].m_pMsg != pMsg)
            continue;

        entryOut = s_Entries[i];

        // Compact by moving the last entry down, because the table is an unordered set
        --s_nCount;
        if (i != s_nCount)
            s_Entries[i] = s_Entries[s_nCount];
        return true;
    }
    return false;
}


void CLT2PendingSends::Clear()
{
    s_nCount = 0;
}


uint32 CLT2PendingSends::Count()
{
    return s_nCount;
}
