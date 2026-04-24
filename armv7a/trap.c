#include "trap.h"


InterruptInfo gInterruptInfo[TRAP_MAX_INTID_COUNT];

SysCallHandler gSysCallHandler;


int registerInterrupt(unsigned INTID, InterruptHandler handler, void* arg, uint8_t priority, InterruptTrig trig)
{
	return 0;
}

int disableInterrupt(unsigned INTID)
{
	return 0;
}

int setInterruptPending(unsigned INTID)
{
	return 0;
}

int registerSysCallHandler(SysCallHandler handler)
{
	return 0;
}

int synExceptionHandler(TrapContext* context, uint64_t ESR, uintptr_t FAR)
{
	return 0;
}

int intExceptionHandler(const TrapContext* context, unsigned INTID)
{
	return 0;
}

int errExceptionHandler(const TrapContext* context, uint64_t ESR, uintptr_t FAR)
{
	return 0;
}
