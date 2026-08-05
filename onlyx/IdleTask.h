#ifndef IDLETASK_H
#define IDLETASK_H


#define IDLETASK_ROUTINE_MAX_COUNT 3

#define IDLETASK_WORK_MAX_PEND 128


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
