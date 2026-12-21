#ifndef USERTASK_H
#define USERTASK_H


#include <stdbool.h>


#ifdef __cplusplus
extern "C"
{
#endif


typedef enum
{
	UserTask0 = 0,
	UserTask1,
	UserTask2,
	
	UserTaskCount
	
} UserTask;

typedef int (*UserScheder)(unsigned mainCounter, bool synchronized, void* arg);
typedef int (*UserRoutine)(void* arg);


int initUserTask(void);

int registerUserTask(UserTask task, UserScheder scheder, UserRoutine routine, void* arg);

int userTaskSchedule(unsigned mainCounter, bool synchronized, UserTask task);

int postUserRoutine(UserTask task);


#ifdef __cplusplus
}
#endif


#endif
