//------------------------------------------------------------------
//
//  FILE    : unfreed_strings.h
//
//  PURPOSE : One line about the strings the game never released.
//
//  The string manager keeps one list for the whole run, and the server reports it each time it shuts down
//  (ie at every level change).
//
//------------------------------------------------------------------

#ifndef __UNFREED_STRINGS_H__
#define __UNFREED_STRINGS_H__

#include "stringmgr.h"

#include <algorithm>
#include <map>
#include <string>
#include <utility>
#include <vector>

typedef std::map<std::string, uint32> UnfreedStringMap;

static void UnfreedStrings_Count(const char *pString, void *pUser)
{
	++(*(UnfreedStringMap*)pUser)[pString];
}

static bool UnfreedStrings_MoreOften(const std::pair<uint32, std::string> &a, const std::pair<uint32, std::string> &b)
{
	return a.first > b.first;
}

// The total, how many differ, and the three most frequent. pWho is "" or " (server)".
static void UnfreedStrings_Report(const char *pWho)
{
	UnfreedStringMap Counts;
	str_ShowAllStringsAllocated(UnfreedStrings_Count, &Counts);
	if (Counts.empty())
		return;

	uint32 nTotal = 0;
	std::vector<std::pair<uint32, std::string> > Sorted;
	for (UnfreedStringMap::const_iterator it = Counts.begin(); it != Counts.end(); ++it)
	{
		nTotal += it->second;
		Sorted.push_back(std::make_pair(it->second, it->first));
	}
	std::stable_sort(Sorted.begin(), Sorted.end(), UnfreedStrings_MoreOften);

	std::string sMost;
	for (size_t i = 0; i < Sorted.size() && i < 3; i++)
	{
		char szCount[32];
		LTSNPrintF(szCount, sizeof(szCount), "%s%u x '", i ? ", " : "", (unsigned)Sorted[i].first);
		sMost += szCount;
		sMost += Sorted[i].second.substr(0, 40);
		sMost += "'";
	}
	dsi_PrintToConsole("Unfreed%s strings: %u, %u different; most: %s",
		pWho, (unsigned)nTotal, (unsigned)Sorted.size(), sMost.c_str());
}

#endif
