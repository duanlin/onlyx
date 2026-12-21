#include <stdbool.h>
#include <string.h>
#include <stdio.h>

#include "SysShell.h"

#include "onlyx.cfg"

#include "console.h"
#include "SynClock.h"

#include "BitCodec.h"


typedef struct
{
	unsigned pushline;
	unsigned takeline;
	
	uint8_t buff[SYSSHELL_INPUT_BUFF_SIZE];
	
	char line[SYSSHELL_LINE_MAX_SIZE];
	
} InputBuff;

typedef struct
{
	unsigned pushline;
	unsigned takeline;
	
	uint8_t buff[SYSSHELL_PRINT_BUFF_SIZE];
	
} PrintBuff;


static unsigned sSysCommandCount;
static SysCommand sSysCommand[SYSSHELL_COMMAND_MAX_COUNT];

static SysCommand sHelpCommand;
static SysCommand sMdCommand;
static SysCommand sMwCommand;

static InputBuff sInputBuff;
static PrintBuff sPrintBuff;

static SysLoginChecker sSysLoginChecker;
static bool sSysShellLoggedin;

static uint32_t sActiveTime;


static int helpCmdRoutine(int argc, const char* argv[])
{
	unsigned i;
	
	if(argc == 1)
	{
		printk("Command         Introduction\n");
		printk("----------------------------\n");
		
		for(i = 0; i < sSysCommandCount; i ++)
		{
			printk("%s", sSysCommand[i].name);
			if(strlen(sSysCommand[i].name) < 8)
				printk("\t\t");
			else
				printk("\t");
			
			printk("%s\n", sSysCommand[i].info);
		}
	}
	else if(argc == 2)
	{
		for(i = 0; i < sSysCommandCount; i ++)
		{
			if(strcmp(argv[1], sSysCommand[i].name) == 0)
			{
				printk("%s", sSysCommand[i].help);
				
				break;
			}
		}
		if(i >= sSysCommandCount)
			printk("Command [%s] not found\n", argv[1]);
	}
	else
		printk("%s", sHelpCommand.help);
	
	return 0;
}

static int mdCmdRoutine(int argc, const char* argv[])
{
	unsigned i;
	
	uintptr_t address;
	unsigned count;
	
	address = 0; count = 0; 
	
	if(argc == 2)
	{
		if(sscanf(argv[1], "0x%p", (void**)&address) == 1)
			count = 1;
		else if(sscanf(argv[1], "%p", (void**)&address) == 1)
			count = 1;
		else
			count = 0;
	}
	else if(argc == 3)
	{
		if(sscanf(argv[1], "0x%p", (void**)&address) == 1)
		{
			if(sscanf(argv[2], "%u", &count) != 1)
				count = 0;
		}
		else if(sscanf(argv[1], "%p", (void**)&address) == 1)
		{
			if(sscanf(argv[2], "%u", &count) != 1)
				count = 0;
		}
		else
			count = 0;
	}
	else
		printk("%s", sMdCommand.help);
	
	if(count)
	{
		address = address / 4 * 4;
		
		for(i = 0; (i < count) && (i < 1000); i ++)
		{
			if((i % 4) == 0)
				printk("0x%08X: ", address + i * 4);
			
			printk(" %08x", REG32_GET(address + i * 4));
			
			if((i % 4) == 3)
				printk("\n");
		}
		if(i % 4)
			printk("\n");
	}
	
	return 0;
}

static int mwCmdRoutine(int argc, const char* argv[])
{
	uintptr_t address;
	unsigned value;
	
	address = 0; value = 0; 
	
	if(argc == 3)
	{
		if(sscanf(argv[1], "0x%p", (void**)&address) == 1)
		{
			if(sscanf(argv[2], "0x%x", &value) == 1)
			{
				printk("Writing %s with %s", argv[1], argv[2]);
				*(uint32_t*)address = value;
				printk(" OK\n");
			}
			else if(sscanf(argv[2], "%d", &value) == 1)
			{
				printk("Writing %s with %s", argv[1], argv[2]);
				*(uint32_t*)address = value;
				printk(" OK\n");
			}
		}
		else if(sscanf(argv[1], "%p", (void**)&address) == 1)
		{
			if(sscanf(argv[2], "0x%x", &value) == 1)
			{
				printk("Writing %s with %s", argv[1], argv[2]);
				*(uint32_t*)address = value;
				printk(" OK\n");
			}
			else if(sscanf(argv[2], "%d", &value) == 1)
			{
				printk("Writing %s with %s", argv[1], argv[2]);
				*(uint32_t*)address = value;
				printk(" OK\n");
			}
		}
	}
	else
		printk("%s", sMwCommand.help);
	
	return 0;
}

static int consoleRxHandler(uint8_t byte)
{
	unsigned nextline;
	
	nextline = (sInputBuff.pushline + 1) % SYSSHELL_INPUT_BUFF_SIZE;
	
	if(nextline == sInputBuff.takeline)
		return -1;
	
	sInputBuff.buff[sInputBuff.pushline] = byte;
	
	sInputBuff.pushline = nextline;
	
	return 0;
}

static int showLogin(void)
{
	printk("User password: ");
	
	return 0;
}

static int showPrompt(void)
{
	printk("> %s", sInputBuff.line);
	
	return 0;
}

int initSysShell(void)
{
	sSysCommandCount = 0;
	
	memset(&sSysCommand, 0, sizeof(sSysCommand));
	memset(&sHelpCommand, 0, sizeof(sHelpCommand));
	memset(&sMdCommand, 0, sizeof(sMdCommand));
	memset(&sMwCommand, 0, sizeof(sMwCommand));
	memset(&sInputBuff, 0, sizeof(sInputBuff));
	memset(&sPrintBuff, 0, sizeof(sPrintBuff));
	
	// Help command
	sHelpCommand.name = "help";
	sHelpCommand.info = "Command help";
	sHelpCommand.help =
		"help - For listing all commands and introductions\n"
		"help [COMMAND] - For showing designated [COMMAND] help\n";
	sHelpCommand.routine = helpCmdRoutine;
	
	sSysCommand[sSysCommandCount] = sHelpCommand;
	sSysCommandCount += 1;
	
	// Md command
	sMdCommand.name = "md";
	sMdCommand.info = "System address read";
	sMdCommand.help =
		"md [0x]{ADDRESS} [COUNT] - For read system address at {ADDRESS} with max 1000 [COUNT]\n";
	sMdCommand.routine = mdCmdRoutine;
	
	sSysCommand[sSysCommandCount] = sMdCommand;
	sSysCommandCount += 1;
	
	// Mw command
	sMwCommand.name = "mw";
	sMwCommand.info = "System address write";
	sMwCommand.help =
		"mw [0x]{ADDRESS} [0x]{VALUE} - For write system address with {VALUE} at {ADDRESS}\n";
	sMwCommand.routine = mwCmdRoutine;
	
	sSysCommand[sSysCommandCount] = sMwCommand;
	sSysCommandCount += 1;
	
	sSysLoginChecker = NULL;
	sSysShellLoggedin = false;
	
	if(registerConsoleRxHandler(consoleRxHandler))
		return -1;
	
	sActiveTime = msClock();
	
	return 0;
}

static int execCommand(char line[SYSSHELL_LINE_MAX_SIZE])
{
	unsigned i;
	
	unsigned length;
	
	int argc;
	const char* argv[SYSSHELL_CMDARGS_MAX_COUNT];
	
	length = strlen(line);
	
	for(argc = 0, i = 0; i < length; i ++)
	{
		if((line[i] == ' ') || (line[i] == '\t'))
		{
			line[i] = '\0';
			
			if(i + 1 < length)
			{
				if((line[i + 1] != ' ') && (line[i + 1] != '\t'))
				{
					argv[argc] = &line[i + 1];
					argc += 1;
					
					if(argc >= SYSSHELL_CMDARGS_MAX_COUNT)
						break;
				}
			}
		}
		else if(!argc)
		{
			argv[argc] = &line[i];
			argc += 1;
		}
	}
	
	if(argc)
	{
		for(i = 0; i < sSysCommandCount; i ++)
		{
			if(strcmp(argv[0], sSysCommand[i].name) == 0)
			{
				sSysCommand[i].routine(argc, argv);
				
				break;
			}
		}
		if(i >= sSysCommandCount)
			printk("Command [%s] not found\n", argv[0]);
	}
	
	return 0;
}

int sysShellRoutine(void)
{
	char c;
	
	unsigned pushline;
	
	pushline = sInputBuff.pushline; if(sInputBuff.takeline != sInputBuff.pushline)
	{
		while(sInputBuff.takeline != pushline)
		{
			c = sInputBuff.buff[sInputBuff.takeline];
			
			sInputBuff.takeline = (sInputBuff.takeline + 1) % SYSSHELL_INPUT_BUFF_SIZE;
			
			// RETURN
			if(c == '\r')
			{
				printc('\r'), printc('\n');
				
				if(sSysShellLoggedin)
				{
					if(strlen(sInputBuff.line))
					{
						execCommand(sInputBuff.line);
						
						memset(sInputBuff.line, 0, sizeof(sInputBuff.line));
					}
					
					showPrompt();
				}
				else
				{
					// Login check
					if(sSysLoginChecker)
					{
						// Reject
						if(sSysLoginChecker(sInputBuff.line))
						{
							memset(sInputBuff.line, 0, sizeof(sInputBuff.line));
							
							showLogin();
						}
						// Accept
						else
						{
							memset(sInputBuff.line, 0, sizeof(sInputBuff.line));
							sSysShellLoggedin = true;
							
							printk("\n");
							printk("Press [help] for command list\n");
							
							showPrompt();
						}
					}
					// Open login
					else
					{
						memset(sInputBuff.line, 0, sizeof(sInputBuff.line));
						sSysShellLoggedin = true;
						
						printk("\n");
						printk("Press [help] for command list\n");
						
						showPrompt();
					}
				}
			}
			// Backspace or DEL
			else if((c == '\010') || (c == '\177'))
			{
				if(strlen(sInputBuff.line))
				{
					if(sSysShellLoggedin) printc('\177');
					
					sInputBuff.line[strlen(sInputBuff.line) - 1] = '\0';
				}
			}
			// NORMAL
			else if((c < '\177') && (c > '\037'))
			{
				if(strlen(sInputBuff.line) + 1 < SYSSHELL_LINE_MAX_SIZE)
				{
					if(sSysShellLoggedin) printc(c);
					
					sInputBuff.line[strlen(sInputBuff.line)] = c;
				}
			}
		}
		
		sActiveTime = msClock();
	}
	else if(sSysShellLoggedin)
	{
		// Login timeout
		if(sSysLoginChecker)
		{
			// Logout
			if(msClock() - sActiveTime > SYSSHELL_ACTIVE_TIME_MS)
			{
				printk("\n");
				printk("User login timeout\n");
				
				memset(sInputBuff.line, 0, sizeof(sInputBuff.line));
				sSysShellLoggedin = false;
				
				sysShellLogin();
			}
		}
		// Input timeout
		else if(strlen(sInputBuff.line))
		{
			// Clear input
			if(msClock() - sActiveTime > SYSSHELL_ACTIVE_TIME_MS)
			{
				printk("\n");
				printk("Command input timeout\n");
				
				memset(sInputBuff.line, 0, sizeof(sInputBuff.line));
				
				showPrompt();
			}
		}
	}
	// Passwd timeout
	else if(strlen(sInputBuff.line))
	{
		// Clear passwd
		if(msClock() - sActiveTime > SYSSHELL_ACTIVE_TIME_MS)
		{
			memset(sInputBuff.line, 0, sizeof(sInputBuff.line));
			
			printk("\n");
			
			showLogin();
		}
	}
	
	pushline = sPrintBuff.pushline; if(sPrintBuff.takeline != pushline)
	{
		printc('\n');
		
		do {
			c = sPrintBuff.buff[sPrintBuff.takeline];
			
			sPrintBuff.takeline = (sPrintBuff.takeline + 1) % SYSSHELL_PRINT_BUFF_SIZE;
			
			if(c)
				printc(c);
			else
				break;
			
		} while(sPrintBuff.takeline != pushline);
		
		if(sPrintBuff.takeline == pushline)
		{
			if(c != '\n')
				printc('\n');
			
			if(sSysShellLoggedin)
				showPrompt();
			else
				showLogin();
		}
	}
	
	return 0;
}

int sysShellLogin(void)
{
	if(!sSysLoginChecker)
	{
		sSysShellLoggedin = true;
		
		printk("\n");
		printk("Press [help] for command list\n");
		
		showPrompt();
	}
	else
	{
		printk("\n");
		
		showLogin();
	}
	
	return 0;
}

int sysPushStdPrint(const char* string)
{
	unsigned nextline;
	unsigned freeSize;
	unsigned printSize;
	
	nextline = (sPrintBuff.pushline + 1) % SYSSHELL_PRINT_BUFF_SIZE;
	freeSize = (sPrintBuff.takeline + SYSSHELL_PRINT_BUFF_SIZE - nextline) % SYSSHELL_PRINT_BUFF_SIZE;
	
	printSize = strlen(string);
	
	if(printSize > freeSize)
		printSize = freeSize;
	
	if(SYSSHELL_PRINT_BUFF_SIZE - sPrintBuff.pushline >= printSize)
	{
		memcpy(&sPrintBuff.buff[sPrintBuff.pushline], string, printSize);
		
		sPrintBuff.pushline = (sPrintBuff.pushline + printSize) % SYSSHELL_PRINT_BUFF_SIZE;
	}
	else
	{
		memcpy(&sPrintBuff.buff[sPrintBuff.pushline], string, SYSSHELL_PRINT_BUFF_SIZE - sPrintBuff.pushline);
		memcpy(&sPrintBuff.buff[0], &string[SYSSHELL_PRINT_BUFF_SIZE - sPrintBuff.pushline], sPrintBuff.pushline + printSize - SYSSHELL_PRINT_BUFF_SIZE);
		
		sPrintBuff.pushline = (sPrintBuff.pushline + printSize) % SYSSHELL_PRINT_BUFF_SIZE;
	}
	
	return 0;
}

int registerSysCommand(const SysCommand* command)
{
	if(sSysCommandCount >= SYSSHELL_COMMAND_MAX_COUNT)
		return -1;
	
	sSysCommand[sSysCommandCount] = *command;
	
	sSysCommandCount += 1;
	
	return 0;
}

int registerLoginChecker(SysLoginChecker checker)
{
	sSysLoginChecker = checker;
	
	return 0;
}
