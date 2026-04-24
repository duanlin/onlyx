#include <stdint.h>
#include <string.h>

#include "ttab.h"
#include "trap.h"

#include "RK3506.h"
#include "BitCodec.h"


int init(void)
{
	unsigned i;
	
	uintptr_t address;
	
	uint32_t ttbr0;
	uint32_t ttbcr;
	
	uint32_t sctlr;
	
	//
	// Translation tables initialization
	//
	for(i = 0; i < sizeof(gTopLevelTransEntries) / sizeof(TransTableEntry); i ++)
		gTopLevelTransEntries[i].entry = 0;
	
	extern uint8_t __stack_vmpos[], __stack_vmend[];
	extern uint8_t __text_vmpos[], __text_vmend[];
	extern uint8_t __exec_vmpos[], __exec_vmend[];
	extern uint8_t __ttab_vmpos[], __ttab_vmend[];
	extern uint8_t __rodata_vmpos[], __rodata_vmend[];
	extern uint8_t __rwdata_vmpos[], __rwdata_vmend[];
	extern uint8_t __bss_vmpos[], __bss_vmend[];
	extern uint8_t __nocache_vmpos[], __nocache_vmend[];
	extern uint8_t __heap_vmpos[], __heap_vmend[];
	extern uint8_t __shared_vmpos[], __shared_vmend[];
	extern uint8_t __device_vmpos[], __device_vmend[];
	for(i = 0; i < sizeof(gTopLevelTransEntries) / sizeof(TransTableEntry); i ++)
	{
		address = 0x100000 /* 1M */ * i;
		
		// [47:17] Output address
		gTopLevelTransEntries[i].sectionEntry.address = address >> 20;
		
		// Default attributes
		gTopLevelTransEntries[i].sectionEntry.NS = 0b1; // Non-secure
		gTopLevelTransEntries[i].sectionEntry.AP10 = 0b11; // Read-only or Read-write at any privilege level
		gTopLevelTransEntries[i].sectionEntry.AP2 = 0b1; // Read-only
		gTopLevelTransEntries[i].sectionEntry.TEX = 0b111; // Normal memory, Outer write-back no-write-allocate
		// Normal memory, Inner write-through no-write-allocate
		gTopLevelTransEntries[i].sectionEntry.C = 0b1;
		gTopLevelTransEntries[i].sectionEntry.B = 0b0;
		
		if((address >= (uintptr_t)__stack_vmpos) && (address < (uintptr_t)__stack_vmend))
		{
			gTopLevelTransEntries[i].sectionEntry.descType = 0b1;
			gTopLevelTransEntries[i].sectionEntry.AP2 = 0b0; // read/write
			// No executable
			gTopLevelTransEntries[i].sectionEntry.PXN = 0b1;
			gTopLevelTransEntries[i].sectionEntry.XN = 0b1;
		}
		else if((address >= (uintptr_t)__text_vmpos) && (address < (uintptr_t)__text_vmend))
			gTopLevelTransEntries[i].sectionEntry.descType = 0b1;
		else if((address >= (uintptr_t)__exec_vmpos) && (address < (uintptr_t)__exec_vmend))
		{
			gTopLevelTransEntries[i].sectionEntry.descType = 0b1;
			gTopLevelTransEntries[i].sectionEntry.AP2 = 0b0; // read/write
		}
		else if((address >= (uintptr_t)__ttab_vmpos) && (address < (uintptr_t)__ttab_vmend))
		{
			gTopLevelTransEntries[i].sectionEntry.descType = 0b1;
			gTopLevelTransEntries[i].sectionEntry.AP2 = 0b0; // read/write
			// No executable
			gTopLevelTransEntries[i].sectionEntry.PXN = 0b1;
			gTopLevelTransEntries[i].sectionEntry.XN = 0b1;
		}
		else if((address >= (uintptr_t)__rodata_vmpos) && (address < (uintptr_t)__rodata_vmend))
		{
			gTopLevelTransEntries[i].sectionEntry.descType = 0b1;
			// No executable
			gTopLevelTransEntries[i].sectionEntry.PXN = 0b1;
			gTopLevelTransEntries[i].sectionEntry.XN = 0b1;
		}
		else if((address >= (uintptr_t)__rwdata_vmpos) && (address < (uintptr_t)__rwdata_vmend))
		{
			gTopLevelTransEntries[i].sectionEntry.descType = 0b1;
			gTopLevelTransEntries[i].sectionEntry.AP2 = 0b0; // read/write
			// No executable
			gTopLevelTransEntries[i].sectionEntry.PXN = 0b1;
			gTopLevelTransEntries[i].sectionEntry.XN = 0b1;
		}
		else if((address >= (uintptr_t)__bss_vmpos) && (address < (uintptr_t)__bss_vmend))
		{
			gTopLevelTransEntries[i].sectionEntry.descType = 0b1;
			gTopLevelTransEntries[i].sectionEntry.AP2 = 0b0; // read/write
			// No executable
			gTopLevelTransEntries[i].sectionEntry.PXN = 0b1;
			gTopLevelTransEntries[i].sectionEntry.XN = 0b1;
		}
		else if((address >= (uintptr_t)__nocache_vmpos) && (address < (uintptr_t)__nocache_vmend))
		{
			gTopLevelTransEntries[i].sectionEntry.descType = 0b1;
			gTopLevelTransEntries[i].sectionEntry.AP2 = 0b0; // read/write
			// no cacheable
			gTopLevelTransEntries[i].sectionEntry.TEX = 0b001;
			gTopLevelTransEntries[i].sectionEntry.C = 0;
			gTopLevelTransEntries[i].sectionEntry.B = 0;
			// No executable
			gTopLevelTransEntries[i].sectionEntry.PXN = 0b1;
			gTopLevelTransEntries[i].sectionEntry.XN = 0b1;
		}
		else if((address >= (uintptr_t)__heap_vmpos) && (address < (uintptr_t)__heap_vmend))
		{
			gTopLevelTransEntries[i].sectionEntry.descType = 0b1;
			gTopLevelTransEntries[i].sectionEntry.AP2 = 0b0; // read/write
			// No executable
			gTopLevelTransEntries[i].sectionEntry.PXN = 0b1;
			gTopLevelTransEntries[i].sectionEntry.XN = 0b1;
		}
		else if((address >= (uintptr_t)__shared_vmpos) && (address < (uintptr_t)__shared_vmend))
		{
			gTopLevelTransEntries[i].sectionEntry.descType = 0b1;
			gTopLevelTransEntries[i].sectionEntry.AP2 = 0b0; // read/write
			gTopLevelTransEntries[i].sectionEntry.S = 0b1; // Sharable
			// No executable
			gTopLevelTransEntries[i].sectionEntry.PXN = 0b1;
			gTopLevelTransEntries[i].sectionEntry.XN = 0b1;
		}
		else if((address >= (uintptr_t)__device_vmpos) && (address < (uintptr_t)__device_vmend))
		{
			gTopLevelTransEntries[i].sectionEntry.descType = 0b1;
			gTopLevelTransEntries[i].sectionEntry.AP2 = 0b0; // read/write
			// Strongly-ordered
			gTopLevelTransEntries[i].sectionEntry.TEX = 0b000;
			gTopLevelTransEntries[i].sectionEntry.C = 0b0;
			gTopLevelTransEntries[i].sectionEntry.B = 0b0;
			// No executable
			gTopLevelTransEntries[i].sectionEntry.PXN = 0b1;
			gTopLevelTransEntries[i].sectionEntry.XN = 0b1;
		}
	}
	
	//
	// TTBR0, Translation Table Base Register 0, VMSA
	//
	asm volatile("mrc	p15, 0, %0, c2, c0, 0\n": "=r"(ttbr0) : : );
	// Translation table base 0 address
	BIT_SET_RANGE(ttbr0, 31, 7, (uintptr_t)gTopLevelTransEntries >> 7);
	// RGN[4:3] Region bits, indicates the Outer cacheability attributes for the memory associated with the translation table walks
	// 0b11 Normal memory, Outer Write-Back no Write-Allocate Cacheable
	BIT_SET_RANGE(ttbr0, 4, 3, 0b11);
	// S[1] Shareable bit, indicates the Shareable attribute for the memory associated with the translation table walks
	// 0b0 Non-shareable
	BIT_SET(ttbr0, 1, 0b0);
	// IRGN[0,6] Inner region bits, indicates the Inner Cacheability attributes for the memory associated with the translation table walks
	// 0b11 Normal memory, Inner Write-Back no Write-Allocate Cacheable
	BIT_SET(ttbr0, 6, 0b1);
	BIT_SET(ttbr0, 0, 0b1);
	asm volatile("mcr	p15, 0, %0, c2, c0, 0\n": : "r"(ttbr0) : );
	
	//
	// TTBCR, Translation Table Base Control Register, VMSA
	//
	asm volatile("mrc	p15, 0, %0, c2, c0, 2\n": "=r"(ttbcr) : : );
	// EAE[31] Extended Address Enable
	// 0b0 Use the 32-bit translation system, with the Short-descriptor translation table format
	BIT_SET(ttbcr, 31, 0b0);
	// PD1[5] Translation table walk disable for translation using TTBR1
	// 0b1 A TLB miss on an address that is translated using TTBR1 generates a Translation fault
	BIT_SET(ttbcr, 5, 0b1);
	// PD0[4] Translation table walk disable for translation using TTBR0
	BIT_SET(ttbcr, 4, 0b0);
	// N[2:0] Indicate the width of the base address held in TTBR0, In TTBR0, the base address field is bits[31:14-N]
	// 0b000 TTBR1 not used
	BIT_SET_RANGE(ttbcr, 2, 0, 0b000);
	asm volatile("mcr	p15, 0, %0, c2, c0, 2\n": : "r"(ttbcr) : );
	
	//
	// SCTLR System Control Register, VMSA
	//
	asm volatile("mrc	p15, 0, %0, c1, c0, 0\n": "=r"(sctlr) : : );
	// I[12] Instruction cache enable. This is a global enable bit for instruction caches
	// 0b1 Instruction caches enabled
	BIT_SET(sctlr, 12, 0b1);
	// C[2] Cache enable bit. This is a global enable for data and unified caches
	// 0b1 Data and unified caches enabled
	BIT_SET(sctlr, 2, 0b1);
	// M[0] MMU enable. This is a global enable bit for the PL1&0 stage 1 MMU
	// 0b1 PL1&0 stage 1 MMU enabled
	BIT_SET(sctlr, 0, 0b1);
	
	// TLBIALL TLB invalidate all
	asm volatile("mcr	p15, 0, %0, c8, c7, 0\n": : "r"(0) : );
	
	asm volatile("mcr	p15, 0, %0, c1, c0, 0\n": : "r"(sctlr) : );
	asm volatile("isb\n");
	
	//
	// Interrupt initialization
	//
	for(i = 0; i < TRAP_MAX_INTID_COUNT; i ++)
		gInterruptInfo[i].handler = NULL;
	
	gSysCallHandler = NULL;
	
	
	
// TODO
// GICC...
	
	// Disable all INTIDs
	for(i = 0; i < TRAP_MAX_INTID_COUNT; i ++)
		disableInterrupt(i);
	
	// Clean pending
	while(true)
	{
		
	}
	
	//
	// bss zero initialization
	//
	memset(__bss_vmpos, 0, __bss_vmend - __bss_vmpos);
	
	return 0;
}
