#ifndef IDLETASK_H
#define IDLETASK_H


#ifdef __cplusplus
extern "C"
{
#endif


typedef int (*IdleRoutine)(void* arg);


int initIdleTask(void);

int registerIdleRoutine(IdleRoutine routine, void* arg);

int pendIdleWork(IdleRoutine work, void* arg);

int idle(void);


#ifdef __cplusplus
}
#endif


#endif
