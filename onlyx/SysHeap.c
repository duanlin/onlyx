#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "SysHeap.h"

#include "onlyx.cfg"


typedef union HeapBlock
{
	uint8_t header[SYSHEAP_ALIGN_SIZE];
	
	struct
	{
		bool assigned;
		
		size_t size;
		union HeapBlock* next;
	};
	
} HeapBlock;


const SysHeapInfo* gSysHeapInfo;

static SysHeapInfo sSysHeapInfo;

static HeapBlock* sHeadBlock;
static HeapBlock* sFreeBlock;


int initSysHeap(void)
{
	extern uint8_t __heap_vmpos[], __heap_vmend[];
	
	memset(&sSysHeapInfo, 0, sizeof(sSysHeapInfo));
	
	// Align check
	if((uintptr_t)__heap_vmpos % SYSHEAP_ALIGN_SIZE)
		return -1;
	
	// Head block
	sHeadBlock = (HeapBlock*)__heap_vmpos;
	if(__heap_vmend - __heap_vmpos < sizeof(HeapBlock))
		return -2;
	memset(sHeadBlock, 0, sizeof(HeapBlock));
	
	sHeadBlock->size = __heap_vmend - __heap_vmpos;
	sFreeBlock = sHeadBlock;
	
	sSysHeapInfo.total = sHeadBlock->size;
	gSysHeapInfo = &sSysHeapInfo;
	
	return 0;
}

void* sysHeapAlloc(size_t size)
{
	HeapBlock* next;
	HeapBlock* free;
	
	// Block header
	size += sizeof(HeapBlock);
	
	// Alignment
	if(size % SYSHEAP_ALIGN_SIZE)
		size += SYSHEAP_ALIGN_SIZE - size % SYSHEAP_ALIGN_SIZE;
	
	// Search free
	free = sFreeBlock; while(!free->assigned)
	{
		// Merge fragments
		next = free->next; while(next != NULL)
		{
			if(!next->assigned)
			{
				free->next = next->next;
				free->size += next->size;
				
				next = free->next;
			}
			else
				break;
		}
		
		// Enough
		if(free->size > size)
		{
			sFreeBlock = (HeapBlock*)((uint8_t*)free + size);
			memset(sFreeBlock, 0, sizeof(HeapBlock));
			
			sFreeBlock->size = free->size - size;
			sFreeBlock->next = free->next;
			
			free->size = size;
			free->assigned = true;
			free->next = sFreeBlock;
			
			// Update usage
			sSysHeapInfo.used += size;
			if(sSysHeapInfo.used > sSysHeapInfo.peak)
				sSysHeapInfo.peak = sSysHeapInfo.used;
			
			return (uint8_t*)free + sizeof(HeapBlock);
		}
		// Just fit
		else if(free->size == size)
		{
			if(free->next != NULL)
				sFreeBlock = free->next;
			else
				sFreeBlock = sHeadBlock;
			
			free->assigned = true;
			
			// Update usage
			sSysHeapInfo.used += size;
			if(sSysHeapInfo.used > sSysHeapInfo.peak)
				sSysHeapInfo.peak = sSysHeapInfo.used;
			
			return (uint8_t*)free + sizeof(HeapBlock);
		}
		
		// Search next
		if(free->next != NULL)
			free = free->next;
		else
			free = sHeadBlock;
		
		// Not found
		if(free == sFreeBlock)
			break;
	}
	
	sSysHeapInfo.failed += 1;
	
	return NULL;
}

void sysHeapFree(void* ptr)
{
	HeapBlock* free;
	HeapBlock* next;
	
	free = (HeapBlock*)((uint8_t*)ptr - sizeof(HeapBlock));
	
	free->assigned = false;
	
	// Update usage
	if(sSysHeapInfo.used >= free->size)
		sSysHeapInfo.used -= free->size;
	else
		sSysHeapInfo.failed += 1;
	
	// Merge fragments
	next = free->next; while(next != NULL)
	{
		if(!next->assigned)
		{
			free->next = next->next;
			free->size += next->size;
			
			next = free->next;
		}
		else
			break;
	}
}
