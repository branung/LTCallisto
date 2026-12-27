/*  sys/timeb.h: MSVC's _ftime and struct _timeb, for AVP2's client shell off Windows, because glibc dropped them.
 *  AVP2's check for a speed cheat compares _ftime with GetTickCount, so both must run at the rate of the wall clock.
 *  This is CLOCK_REALTIME, as ftime was.
 */

#ifndef __AVP2_LINUXCOMPAT_SYS_TIMEB_H__
#define __AVP2_LINUXCOMPAT_SYS_TIMEB_H__

#include <time.h>

struct _timeb
{
	time_t         time;      // seconds since the epoch
	unsigned short millitm;   // milliseconds
	short          timezone;  // minutes west of UTC; ftime's callers ignore it
	short          dstflag;
};

inline void _ftime(struct _timeb *tb)
{
	struct timespec ts;
	clock_gettime(CLOCK_REALTIME, &ts);
	tb->time = ts.tv_sec;
	tb->millitm = (unsigned short)(ts.tv_nsec / 1000000);
	tb->timezone = 0;
	tb->dstflag = 0;
}

#endif
