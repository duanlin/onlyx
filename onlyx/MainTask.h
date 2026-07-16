#ifndef MAINTASK_H
#define MAINTASK_H


#include <stdbool.h>

#include "chip.h"
#include "timer.h"


#define MAINTASK_TIMER Timer5
#define MAINTASK_IRQ IrqTimer5

#define MAINTASK_INTERRUPT_PRIORITY 0x00 // Highest

#define MAINTASK_SYNC_MODE MainSyncSYN

#define MAINTASK_FREQUENCY_HZ 10000


#ifdef __cplusplus
extern "C"
{
#endif


typedef enum
{
	MainSyncNone = 0,
	
	MainSyncSYN,
	MainSyncUTC
	
} MainSyncMode;

typedef int (*UserMain)(unsigned mainCounter, bool synchronized, void* arg);


int initMainTask(void);

int registerUserMain(UserMain routine, void* arg);

int syncMainRoutine(MainSyncMode mode, uint32_t syncEdge);


#ifdef __cplusplus
}
#endif


#endif
