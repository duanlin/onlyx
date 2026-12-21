#include <stddef.h>
#include <string.h>

#include "UserTask.h"

#include "onlyx.cfg"

#include "trap.h"


UserScheder sUserScheders[UserTaskCount];
UserRoutine sUserRoutines[UserTaskCount];
void* sUserTaskArgs[UserTaskCount];


static int userRoutine(void* arg)
{
	UserTask userTask;
	
	userTask = (UserTask)arg;
	
	if(sUserRoutines[userTask])
		sUserRoutines[userTask](sUserTaskArgs[userTask]);
	
	return 0;
}

int initUserTask(void)
{
	memset(&sUserScheders, 0, sizeof(sUserScheders));
	memset(&sUserRoutines, 0, sizeof(sUserRoutines));
	memset(&sUserTaskArgs, 0, sizeof(sUserTaskArgs));
	
	if(registerInterrupt(USERTASK_INTERRUPT_ID_TASK0, userRoutine, (void*)UserTask0, USERTASK_INTERRUPT_PRIORITY0, InterruptTrigEdge))
		return -1;
	if(registerInterrupt(USERTASK_INTERRUPT_ID_TASK1, userRoutine, (void*)UserTask1, USERTASK_INTERRUPT_PRIORITY1, InterruptTrigEdge))
		return -2;
	if(registerInterrupt(USERTASK_INTERRUPT_ID_TASK2, userRoutine, (void*)UserTask2, USERTASK_INTERRUPT_PRIORITY2, InterruptTrigEdge))
		return -3;
	
	return 0;
}

int registerUserTask(UserTask task, UserScheder scheder, UserRoutine routine, void* arg)
{
	sUserTaskArgs[task] = arg;
	sUserRoutines[task] = routine;
	sUserScheders[task] = scheder;
	
	return 0;
}

int userTaskSchedule(unsigned mainCounter, bool synchronized, UserTask task)
{
	if(sUserScheders[task])
		sUserScheders[task](mainCounter, synchronized, sUserTaskArgs[task]);
	
	return 0;
}

int postUserRoutine(UserTask task)
{
	switch(task)
	{
	case UserTask0: if(setInterruptPending(USERTASK_INTERRUPT_ID_TASK0)) return -1; break;
	case UserTask1: if(setInterruptPending(USERTASK_INTERRUPT_ID_TASK1)) return -2; break;
	case UserTask2: if(setInterruptPending(USERTASK_INTERRUPT_ID_TASK2)) return -3; break;
	
	default: return -4;
	}
	
	return 0;
}
