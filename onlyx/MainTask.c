#include <stdbool.h>
#include <stddef.h>
#include <string.h>

#include "MainTask.h"

#include "wdog.h"
#include "trap.h"
#include "timer.h"

#include "SynBus.h"
#include "UtcBus.h"

#include "SynClock.h"
#include "UtcClock.h"
#include "UniTimeX.h"

#include "UserTask.h"
#include "SoftDog.h"


static bool sMainTaskReady = false;

static unsigned sMainCounter;

static uint32_t sSyncMainEdge;
static bool sSyncMainRoutine;

static UserMain sUserMain;
static void* sUserMainArg;


static int mainRoutine(void* arg)
{
	static bool synchronized = false;
	static uint32_t syncEdge = 0;
	
	uint32_t now;
	
	uint32_t expectedTime;
	signed differToExpect;
	
	UserTask task;
	
	now = getUniTimeX();
	
	//
	// Main task scheduling
	//
	
	// Synchronization
	if(sSyncMainRoutine)
	{
		if(!synchronized)
		{
			sMainCounter = 1;
			
			syncEdge = sSyncMainEdge;
		}
		
		sSyncMainRoutine = false;
	}
	
	// SYN bus valid
	if(gSynBus.edgeValid && gSynBus.widthValid)
	{
		// Update sync edge
		if(sMainCounter == 0)
		{
			// New edge
			if(syncEdge != gSynBus.edge)
				syncEdge = gSynBus.edge;
			// Old edge
			else
				syncEdge += gSynBus.width;
		}
		else
			syncEdge = gSynBus.edge;
		
		//
		// Locking the phase
		//
		expectedTime = syncEdge + ((uint64_t)gSynBus.width * sMainCounter + MAINTASK_FREQUENCY_HZ / 2) / MAINTASK_FREQUENCY_HZ;
		
		differToExpect = (signed)(now - expectedTime);
		
		// Need speed up
		if(differToExpect > 0)
		{
			setTimerInterval(MAINTASK_TIMER, TIMER_FREQUENCY_HZ / MAINTASK_FREQUENCY_HZ - 1);
			
			if(differToExpect > UNITIMEX_COUNTER_FREQUENCY_HZ / MAINTASK_FREQUENCY_HZ)
				synchronized = false;
		}
		// Need slow down
		else if(differToExpect < 0)
		{
			setTimerInterval(MAINTASK_TIMER, TIMER_FREQUENCY_HZ / MAINTASK_FREQUENCY_HZ + 1);
			
			if(differToExpect < -(UNITIMEX_COUNTER_FREQUENCY_HZ / MAINTASK_FREQUENCY_HZ))
				synchronized = false;
		}
		// Just catch up
		else
		{
			setTimerInterval(MAINTASK_TIMER, TIMER_FREQUENCY_HZ / MAINTASK_FREQUENCY_HZ);
			
			synchronized = true;
		}
	}
	// SYN bus invalid
	else
	{
		synchronized = false;
		
		// Return to normal
		setTimerInterval(MAINTASK_TIMER, TIMER_FREQUENCY_HZ / MAINTASK_FREQUENCY_HZ);
	}
	
	// User main routine
	if(sUserMain)
		sUserMain(sMainCounter, synchronized, sUserMainArg);
	
	// Update clocks
	if(sMainCounter % (MAINTASK_FREQUENCY_HZ / SYNBUS_ROUTINE_FREQUENCY_HZ) == SYNBUS_MAINTASK_MOD_OFFSET)
		synBusRoutine();
	updateSynClock();
	
	if(sMainCounter % (MAINTASK_FREQUENCY_HZ / UTCBUS_ROUTINE_FREQUENCY_HZ) == UTCBUS_MAINTASK_MOD_OFFSET)
		utcBusRoutine(sMainCounter, synchronized);
	updateUtcClock();
	
	// User task schedule
	for(task = UserTask0; task < UserTaskCount; task ++)
		userTaskSchedule(sMainCounter, synchronized, task);
	
	// Check SoftDog
	if(checkSoftDog())
		while(true);
	// Feed HardDog
	feedHardDog();
	
	sMainCounter = (sMainCounter + 1) % MAINTASK_FREQUENCY_HZ;
	
	return 0;
}

int initMainTask(void)
{
	sMainCounter = 0;
	
	sSyncMainEdge = 0;
	sSyncMainRoutine = false;
	
	sUserMain = NULL;
	sUserMainArg = NULL;
	
	if(registerTimerInterrupt(MAINTASK_TIMER, TIMER_FREQUENCY_HZ / MAINTASK_FREQUENCY_HZ, mainRoutine, NULL, MAINTASK_INTERRUPT_PRIORITY))
		return -1;
	
	// Ready
	sMainTaskReady = true;
	
	return 0;
}

int registerUserMain(UserMain routine, void* arg)
{
	sUserMainArg = arg;
	sUserMain = routine;
	
	return 0;
}

int syncMainRoutine(uint32_t syncEdge)
{
	if(!sMainTaskReady)
		return -1;
	
	sSyncMainEdge = syncEdge;
	sSyncMainRoutine = true;
	
	return 0;
}
