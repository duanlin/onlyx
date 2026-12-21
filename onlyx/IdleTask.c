#include <stdbool.h>
#include <stddef.h>
#include <string.h>
#include <stdio.h>

#include "IdleTask.h"

#include "onlyx.cfg"

#include "MailBox.h"
#include "SysShell.h"
#include "SoftDog.h"


MailBox sIdleMailBox;

static IdleRoutine sIdleRoutines[IDLETASK_ROUTINE_MAX_COUNT];
static void* sIdleRoutineArgs[IDLETASK_ROUTINE_MAX_COUNT];

static IdleRoutine sIdleWorks[IDLETASK_WORK_MAX_PEND];
static void* sIdleWorkArgs[IDLETASK_WORK_MAX_PEND];


int initIdleTask(void)
{
	memset(&sIdleRoutines, 0, sizeof(sIdleRoutines));
	memset(&sIdleRoutineArgs, 0, sizeof(sIdleRoutineArgs));
	
	memset(&sIdleWorks, 0, sizeof(sIdleWorks));
	memset(&sIdleWorkArgs, 0, sizeof(sIdleWorkArgs));
	
	memset(&sIdleMailBox, 0, sizeof(sIdleMailBox));
	sIdleMailBox.mails = (void**)sIdleWorks;
	sIdleMailBox.args = sIdleWorkArgs;
	sIdleMailBox.size = IDLETASK_WORK_MAX_PEND;
	
	return 0;
}

int registerIdleRoutine(IdleRoutine routine, void* arg)
{
	unsigned i;
	
	for(i = 0; i < IDLETASK_ROUTINE_MAX_COUNT; i ++)
	{
		if(sIdleRoutines[i])
			continue;
		
		sIdleRoutines[i] = NULL;
		sIdleRoutines[i] = arg;
		sIdleRoutines[i] = routine;
		
		break;
	}
	if(i >= IDLETASK_ROUTINE_MAX_COUNT)
		return -1;
	
	return 0;
}

int pendIdleWork(IdleRoutine work, void* arg)
{
	return sendMail(&sIdleMailBox, work, arg);
}

int idle(void)
{
	unsigned i;
	
	void* work; void* arg;
	
	if(sysShellLogin())
		return -1;
	
	while(true)
	{
		// Pending works
		if(!takeMail(&sIdleMailBox, &work, &arg))
		{
			feedSoftDog();
			((IdleRoutine)work)(arg);
		}
		
		// Shell interact
		feedSoftDog();
		sysShellRoutine();
		
		// Idle routines
		for(i = 0; i < IDLETASK_ROUTINE_MAX_COUNT; i ++)
		{
			if(sIdleRoutines[i])
			{
				feedSoftDog();
				sIdleRoutines[i](sIdleRoutineArgs[i]);
			}
		}
	}
	
	return 0;
}
