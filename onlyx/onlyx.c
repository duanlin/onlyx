#include <stdint.h>

#include "onlyx.h"

#include "core.h"
#include "wdog.h"
#include "gpio.h"
#include "timer.h"

#include "SynBus.h"
#include "UtcBus.h"
#include "SoftDog.h"


int onlyx(void)
{
	printk("\n");
	printk("OnlyX Operating System %s V%u.%02u\n", CORE_ARCH, ONLYX_MAJOR_VERSION, ONLYX_MINOR_VERSION);
	
	if(initWdog())
		return -1;
	
	if(initSysHeap())
		return -2;
	if(initSysShell())
		return -3;
	if(initSysCall())
		return -4;
	
	if(initGpio())
		return -5;
	
	if(initSynClock())
		return -6;
	if(initSynBus())
		return -7;
	if(initUtcClock())
		return -8;
	if(initUtcBus())
		return -9;
	
	if(initTimer())
		return -10;
	
	if(initSoftDog())
		return -11;
	if(initIdleTask())
		return -12;
	if(initUserTask())
		return -13;
	if(initMainTask())
		return -14;
	
	// Global ctors
	uintptr_t* ctor;
	extern uintptr_t __ctors_vmpos[], __ctors_vmend[];
	for(ctor = __ctors_vmpos; ctor < __ctors_vmend; ctor ++)
		((void (*)(void))(*ctor))();
	
	// Application
	extern int main();
	return main();
}

void exit(int status)
{
	unsigned i;
	
	feedHardDog();
	
	// Unregister user main
	registerUserMain(NULL, NULL);
	
	// Unregister user tasks
	for(i = 0; i < UserTaskCount; i ++)
		registerUserTask(i, NULL, NULL, NULL);
	
	// Unregister user idle
	registerUserIdle(NULL, NULL);
	
	// Global dtors
	uintptr_t* dtor;
	extern uintptr_t __dtors_vmpos[], __dtors_vmend[];
	if(status >= 0) for(dtor = __dtors_vmpos; dtor < __dtors_vmend; dtor ++)
		((void (*)(void))(*dtor))();
	
	printk("\n");
	printk("OnlyX exited with status: %d\n", status);
	
	extern void _exit(int status);
	_exit(status);
	// No return
}
