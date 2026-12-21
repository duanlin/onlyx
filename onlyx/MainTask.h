#ifndef MAINTASK_H
#define MAINTASK_H


#include <stdbool.h>
#include <stdint.h>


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
