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
	int result;
	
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
	
	if(initSynClock())
		return -5;
	if(initSynBus())
		return -6;
	if(initUtcClock())
		return -7;
	if(initUtcBus())
		return -8;
	
	if(initTimer())
		return -9;
	
	if(initSoftDog())
		return -10;
	if(initIdleTask())
		return -11;
	if(initUserTask())
		return -12;
	if(initMainTask())
		return -13;
	
	// Global ctors
	uintptr_t* ctor;
	extern uintptr_t __ctors_vmpos[], __ctors_vmend[];
	for(ctor = __ctors_vmpos; ctor < __ctors_vmend; ctor ++)
		((void (*)(void))(*ctor))();
	
	// Application
	extern int main();
	result = main();
	printk("main() returned with: %d\n", result);
	
	return 0;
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
	
	// Global dtors
	uintptr_t* dtor;
	extern uintptr_t __dtors_vmpos[], __dtors_vmend[];
	if(status >= 0) for(dtor = __dtors_vmpos; dtor < __dtors_vmend; dtor ++)
		((void (*)(void))(*dtor))();
	
	printk("\n");
	printk("System exited with: %d\n", status);
	
	extern void _exit(int status);
	_exit(status);
	// No return
}
