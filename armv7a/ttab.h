#ifndef TTAB_H
#define TTAB_H


#include <stdint.h>


#ifdef __cplusplus
extern "C"
{
#endif


typedef union
{
	uint32_t entry;
	
	struct {
		uint32_t descType: 2; // [1:0]
		uint32_t PXN: 1; // [2]
		uint32_t NS: 1; // [3]
		uint32_t SBZ: 1; // [4]
		uint32_t Domain: 4; // [8:5]
		
		// IMPLEMENTATION DEFINED
		uint32_t: 1; // [9]
		
		// Page table base address, PA[31:10]
		uint32_t address: 22; // [31:10]
		
	} tableEntry;
	
	struct {
		uint32_t PXN: 1; // [0]
		uint32_t descType: 1; // [1]
		uint32_t B: 1; // [2]
		uint32_t C: 1; // [3]
		uint32_t XN: 1; // [4]
		uint32_t Domain: 4; // [8:5]
		
		// IMPLEMENTATION DEFINED
		uint32_t: 1; // [9]
		
		uint32_t AP10: 2; // [11:10]
		uint32_t TEX: 3; // [14:12]
		uint32_t AP2: 1; // [15]
		uint32_t S: 1; // [16]
		uint32_t nG: 1; // [17]
		
		uint32_t sectType: 1; // [18]
		uint32_t NS: 1; // [19]
		
		// Section base address, PA[31:20]
		uint32_t address: 12; // [31:20]
		
	} sectionEntry;
	
} TransTableEntry;


extern TransTableEntry gTopLevelTransEntries[4096];


#ifdef __cplusplus
}
#endif


#endif
