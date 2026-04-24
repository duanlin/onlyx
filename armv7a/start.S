.section .start, "ax"

.global _start
_start:
	// SVC state expected
	mrs	r0, CPSR
	and	r0, r0, #0b11111
	cmp	r0, #0b10011
	bne	.
	
	// CPSR mask exception
	cpsid	aif
	
	// Vector
	ldr	r0, =_vector
	// VBAR Vector Base Address Register, Security Extensions
	mcr	p15, 0, r0, c12, c0, 0
	
	// Stack
	ldr	fp, =_stack
	mov	sp, fp
	
	// CPACR Coprocessor Access Control Register, VMSA
	mrc	p15, 0, r0, c1, c0, 2
	// ASEDIS[31] 0b0 This bit does not cause any instructions to be UNDEFINED
	and	r0, r0, #~0x80000000
	// D32DIS[30] 0b0 This bit does not cause any instructions to be UNDEFINED
	and	r0, r0, #~0x40000000
	mcr	p15, 0, r0, c1, c0, 2
	
	// FPEXC Floating-point Exception Control register, VMSA
	vmrs	r0, FPEXC
	// EX[31] Exception bit. A status bit that specifies how much information must be saved to record the state of the Advanced SIMD and Floating-point system
	// 0b0 The only significant state is the contents of the registers: D0-D15, D16-D31 if implemented, FPSCR, FPEXC
	and	r0, r0, #~0x80000000
	// EN[30] Enable bit. A global enable for the Advanced SIMD and Floating-point Extensions
	// 0b1 The Advanced SIMD and Floating-point Extensions are enabled and operate normally
	orr	r0, r0, #0x40000000
	vmsr	FPEXC, r0
	
	// FPSCR Floating-point Status and Control Register, VMSA
	mov	r0, #0
	// AHP[26] Alternative half-precision control bit
	// 0b0 IEEE half-precision format selected
	and	r0, r0, #~0x4000000
	// DN[25] Default NaN mode control bit
	// 0b0 NaN operands propagate through to the output of a floating-point operation
	and	r0, r0, #~0x2000000
	// FZ[24] Flush-to-zero mode control bit
	// 0b0 Flush-to-zero mode disabled. Behavior of the floating-point system is fully compliant with the IEEE 754 standard
	and	r0, r0, #~0x1000000
	// RMode[23:22] Rounding Mode control field
	// 0b00 Round to Nearest mode
	and	r0, r0, #~0xC00000
	// IDE[15] Input Denormal exception trap enable
	// 0b0 Untrapped exception handling selected
	and	r0, r0, #~0x8000
	// IXE[12] Inexact exception trap enable
	// 0b0 Untrapped exception handling selected
	and	r0, r0, #~0x1000
	// UFE[11] Underflow exception trap enable
	// 0b0 Untrapped exception handling selected
	and	r0, r0, #~0x800
	// OFE[10] Overflow exception trap enable
	// 0b0 Untrapped exception handling selected
	and	r0, r0, #~0x400
	// DZE[9] Division by Zero exception trap enable
	// 0b0 Untrapped exception handling selected
	and	r0, r0, #~0x200
	// IOE[8] Invalid Operation exception trap enable
	// 0b0 Untrapped exception handling selected
	and	r0, r0, #~0x100
	vmsr	FPSCR, r0
	
	// SCTLR System Control Register, VMSA
	mrc	p15, 0, r0, c1, c0, 0
	// TE[30] Thumb Exception enable
	// 0b0 Exceptions, including reset, taken in ARM state
	and	r0, r0, #~0x40000000
	// AFE[29] Access flag enable
	// 0b0 In the translation table descriptors, AP[0] is an access permissions bit
	and	r0, r0, #~0x20000000
	// TRE[28] TEX remap enable
	// 0b0 TEX remap disabled. TEX[2:0] are used, with the C and B bits, to describe the memory region attributes
	and	r0, r0, #~0x10000000
	// EE[25] Exception Endianness. This bit defines the value of the CPSR.E bit on entry to an exception vector, including reset
	// 0b0 Little-endian
	and	r0, r0, #~0x2000000
	// VE[24] Interrupt Vectors Enable. This bit controls the vectors used for the FIQ and IRQ interrupts
	// 0b0 Use the FIQ and IRQ vectors from the vector table
	and	r0, r0, #~0x1000000
	// UWXN[20] Unprivileged write permission implies PL1 XN
	// 0b0 Regions with unprivileged write permission are not forced to XN
	and	r0, r0, #~0x100000
	// WXN[19] Write permission implies XN
	// 0b0 Regions with write permission are not forced to XN
	and	r0, r0, #~0x80000
	// V[13] Vectors bit. This bit selects the base address of the exception vectors
	// 0b0 Low exception vectors, base address 0x00000000. In an implementation that includes the Security Extensions, this base address can be re-mapped
	and	r0, r0, #~0x2000
	// I[12] Instruction cache enable. This is a global enable bit for instruction caches
	// 0b0 Instruction caches disabled
	and	r0, r0, #~0x1000
	// Z[11] Branch prediction enable
	// 0b1 Program flow prediction enabled
	orr	r0, r0, #0x800
	// SW[10] SWP and SWPB enable. This bit enables the use of SWP and SWPB instructions
	// 0b1 enable
	orr	r0, r0, #0x400
	// CP15BEN[5] CP15 barrier enable. If implemented, this is an enable bit for the CP15 DMB, DSB, and ISB barrier operations
	// 0b1 CP15 barrier operations enabled
	orr	r0, r0, #0x20
	// C[2] Cache enable bit. This is a global enable for data and unified caches
	// 0b0 Data and unified caches disabled
	and	r0, r0, #~0x4
	// A[1] Alignment check enable. This is the enable bit for Alignment fault checking
	// 0b0 Alignment fault checking disabled
	and	r0, r0, #~0x2
	// M[0] MMU enable. This is a global enable bit for the PL1&0 stage 1 MMU
	// 0b0 PL1&0 stage 1 MMU disabled
	and	r0, r0, #~0x1
	mcr	p15, 0, r0, c1, c0, 0
	
	// Initialize
	bl	init
	cmp	r0, #0
	bne	.
	
	// CPSR enable exception
	cpsie	aif
	
	// System
	bl	onlyx
	
	// Exit
	bl	exit

.global _exit
_exit:
	// CPSR mask exception
	cpsid	aif
	
	// Halt
	b	.
