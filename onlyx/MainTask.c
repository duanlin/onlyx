#include <stdbool.h>
#include <stddef.h>
#include <string.h>

#include "MainTask.h"

#include "onlyx.cfg"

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

static uint32_t sMainSyncEdge;
static bool sMainSynchronize;

static UserMain sUserMainRoutine;
static void* sUserMainRoutineArg;


static int mainRoutine(void* arg)
{
	static bool synchronized = false;
	static uint32_t syncEdge = 0;
	
	uint32_t now;
	
	uint32_t busEdge; bool busEdgeValid;
	uint32_t busWidth; bool busWidthValid;
	
	uint32_t expectedTime;
	signed differToExpect;
	
	UserTask task;
	
	now = getUniTimeX();
	
	//
	// Main task scheduling
	//
	
	// Synchronization
	if(sMainSynchronize)
	{
		if(!synchronized)
		{
			syncEdge = sMainSyncEdge;
			
			sMainCounter = 1;
		}
		
		sMainSynchronize = false;
	}
	
	// Sync mode
	switch(MAINTASK_SYNC_MODE)
	{
	case MainSyncSYN:
		busEdgeValid = gSynBus.edgeValid; busEdge = gSynBus.edge;
		busWidthValid = gSynBus.widthValid; busWidth = gSynBus.width;
		
		break;
		
	case MainSyncUTC:
		busEdgeValid = gUtcBus.busEdgeValid; busEdge = gUtcBus.busEdge;
		busWidthValid = gUtcBus.busWidthValid; busWidth = gUtcBus.busWidth;
		
		break;
		
	default:
		busEdgeValid = false; busWidthValid = false;
	}
	
	// Bus valid
	if(busEdgeValid && busWidthValid)
	{
		// Update sync edge
		if(sMainCounter == 0)
		{
			// New edge
			if(syncEdge != busEdge)
				syncEdge = busEdge;
			// Old edge
			else
				syncEdge += busWidth;
		}
		else
			syncEdge = busEdge;
		
		//
		// Locking the phase
		//
		expectedTime = syncEdge + (uint64_t)busWidth * sMainCounter / MAINTASK_FREQUENCY_HZ;
		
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
	// Bus invalid
	else
	{
		synchronized = false;
		
		// Return to normal
		setTimerInterval(MAINTASK_TIMER, TIMER_FREQUENCY_HZ / MAINTASK_FREQUENCY_HZ);
	}
	
	// User main routine
	if(sUserMainRoutine)
		sUserMainRoutine(sMainCounter, synchronized, sUserMainRoutineArg);
	
	// Update clocks
	if(sMainCounter % 2 == 0)
		synBusRoutine();
	updateSynClock();
	
	if(sMainCounter % 2 == 1)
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
	
	// Main counting
	sMainCounter = (sMainCounter + 1) % MAINTASK_FREQUENCY_HZ;
	
	return 0;
}

int initMainTask(void)
{
	sMainCounter = 0;
	
	sMainSyncEdge = 0;
	sMainSynchronize = false;
	
	sUserMainRoutine = NULL;
	sUserMainRoutineArg = NULL;
	
	if(registerTimerInterrupt(MAINTASK_TIMER, TIMER_FREQUENCY_HZ / MAINTASK_FREQUENCY_HZ, mainRoutine, NULL, MAINTASK_INTERRUPT_PRIORITY))
		return -1;
	
	// Ready
	sMainTaskReady = true;
	
	return 0;
}

int registerUserMain(UserMain routine, void* arg)
{
	sUserMainRoutine = NULL;
	sUserMainRoutineArg = arg;
	sUserMainRoutine = routine;
	
	return 0;
}

int syncMainRoutine(MainSyncMode mode, uint32_t syncEdge)
{
	if(!sMainTaskReady)
		return -1;
	
	if(mode == MAINTASK_SYNC_MODE)
	{
		sMainSyncEdge = syncEdge;
		sMainSynchronize = true;
	}
	
	return 0;
}
