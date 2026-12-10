#ifndef SYSHEAP_H
#define SYSHEAP_H


#include <stddef.h>


#define SYSHEAP_ALIGN_SIZE 16


#ifdef __cplusplus
extern "C"
{
#endif


typedef struct
{
	size_t total;
	size_t used;
	size_t peak;
	
	unsigned long failed;
	
} SysHeapInfo;


extern const SysHeapInfo* gSysHeapInfo;


int initSysHeap(void);

void* sysHeapAlloc(size_t size);
void sysHeapFree(void* ptr);


#ifdef __cplusplus
}
#endif


#endif
