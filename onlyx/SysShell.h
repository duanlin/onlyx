#ifndef SYSSHELL_H
#define SYSSHELL_H


#include "console.h"


#ifdef __cplusplus
extern "C"
{
#endif


typedef int (*SysCmdRoutine)(int argc, const char* argv[]);
typedef int (*SysLoginChecker)(const char* passwd);

typedef struct
{
	const char* name;
	const char* info;
	const char* help;
	
	SysCmdRoutine routine;
	
} SysCommand;


int initSysShell(void);

int sysShellRoutine(void);

int sysShellLogin(void);
int sysPushStdPrint(const char* string);

int registerSysCommand(const SysCommand* command);
int registerLoginChecker(SysLoginChecker checker);


#ifdef __cplusplus
}
#endif


#endif
