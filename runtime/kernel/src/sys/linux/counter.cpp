#include "counter.h"
#include <string.h>
#include <time.h>

// Counts microseconds of CLOCK_MONOTONIC, and cnt_NumTicksPerSecond says so.
// A start time is a uint64 kept in the counter's words, which hold eight bytes on 32 and 64 bit.

static uint64 cnt_NowMicro()
{
	struct timespec ts;
	clock_gettime(CLOCK_MONOTONIC, &ts);
	return (uint64)ts.tv_sec * 1000000u + (uint64)ts.tv_nsec / 1000u;
}

static void cnt_Store(unsigned long *pWords, uint64 nValue)
{
	memcpy(pWords, &nValue, sizeof(nValue));
}

static uint64 cnt_Load(const unsigned long *pWords)
{
	uint64 nValue;
	memcpy(&nValue, pWords, sizeof(nValue));
	return nValue;
}


unsigned long cnt_NumTicksPerSecond()
{
	return 1000000;
}



CounterFinal::CounterFinal(unsigned long startMode)
{
	m_Data[0] = m_Data[1] = 0;
	if(startMode == CSTART_MICRO)
		StartMicro();
	else if(startMode == CSTART_MILLI)
		StartMS();
}


void CounterFinal::StartMS()
{
	cnt_Store(m_Data, cnt_NowMicro());
}

unsigned long CounterFinal::EndMS()
{
	return (unsigned long)((cnt_NowMicro() - cnt_Load(m_Data)) / 1000u);
}

unsigned long CounterFinal::CountMS()
{
	return EndMS();
}



void CounterFinal::StartMicro()
{
	cnt_Store(m_Data, cnt_NowMicro());
}

unsigned long CounterFinal::EndMicro()
{
	return (unsigned long)(cnt_NowMicro() - cnt_Load(m_Data));
}

unsigned long CounterFinal::CountMicro()
{
	return EndMicro();
}



void cnt_StartCounter(Counter &pCounter)
{
	pCounter.StartMicro();
}


unsigned long cnt_EndCounter(Counter &pCounter)
{
	return pCounter.EndMicro();
}

void cnt_StartCounterFinal(CounterFinal &pCounter)
{
	pCounter.StartMicro();
}


unsigned long cnt_EndCounterFinal(CounterFinal &pCounter)
{
	return pCounter.EndMicro();
}


// The same bookkeeping as the Windows CountPercent, in microseconds

float CountPercent::CalcPercent()
{
	const uint64 nOut = cnt_Load(m_TotalOut);
	if (nOut == 0)
		return 0.0f;

	const uint64 nIn = cnt_Load(m_TotalIn);
	return (float)((nIn * 10000u) / (nIn + nOut)) / 10000.0f;
}

// Clears the totals
void CountPercent::Clear()
{
	m_Finger[0] = 0;
	m_Finger[1] = 0;
	m_TotalIn[0] = 0;
	m_TotalIn[1] = 0;
	m_TotalOut[0] = 0;
	m_TotalOut[1] = 0;

	m_iIn = 0;
}

// Call to enter the profiled section
uint CountPercent::In()
{
	if (m_iIn++)
		return 0;

	const uint64 nNow = cnt_NowMicro();
	const uint64 nThen = cnt_Load(m_Finger);
	uint64 nResult = 0;

	// Keep track of the out time
	if (nThen != 0)
	{
		nResult = nNow - nThen;
		cnt_Store(m_TotalOut, cnt_Load(m_TotalOut) + nResult);
	}

	cnt_Store(m_Finger, nNow);
	return (uint)nResult;
}

// Call to exit the profiled section
uint CountPercent::Out()
{
	if (--m_iIn)
		return 0;

	const uint64 nNow = cnt_NowMicro();
	const uint64 nResult = nNow - cnt_Load(m_Finger);

	// Keep track of the in time
	cnt_Store(m_TotalIn, cnt_Load(m_TotalIn) + nResult);

	cnt_Store(m_Finger, nNow);
	return (uint)nResult;
}
