#ifndef TRAP_H
#define TRAP_H


#include <stdint.h>


#define TRAP_MAX_INTID_COUNT 1020

#define TRAP_INTID_OF_IRQ(IRQ) (32 + (unsigned)(IRQ))


#ifdef __cplusplus
extern "C"
{
#endif


typedef struct
{
	uint32_t r0;
	uint32_t r1;
	uint32_t r2;
	uint32_t r3;
	
} TrapContext;

typedef int (*InterruptHandler)(void* arg);

typedef struct
{
	InterruptHandler handler;
	void* arg;
	
} InterruptInfo;

typedef enum
{
	InterruptTrigNone = 0,
	
	InterruptTrigEdge,
	InterruptTrigLevel
	
} InterruptTrig;

typedef int (*SysCallHandler)(TrapContext* context);


extern InterruptInfo gInterruptInfo[TRAP_MAX_INTID_COUNT];

extern SysCallHandler gSysCallHandler;


int registerInterrupt(unsigned INTID, InterruptHandler handler, void* arg, uint8_t priority, InterruptTrig trig);
int disableInterrupt(unsigned INTID);

int setInterruptPending(unsigned INTID);

int registerSysCallHandler(SysCallHandler handler);

int synExceptionHandler(TrapContext* context, uint64_t ESR, uintptr_t FAR);
int intExceptionHandler(const TrapContext* context, unsigned INTID);
int errExceptionHandler(const TrapContext* context, uint64_t ESR, uintptr_t FAR);


#ifdef __cplusplus
}
#endif


#endif
