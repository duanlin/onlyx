.section .vector, "ax"

.global _vector
_vector:
	// Non-secure vector table
	b	. // Not used
	b	_undefinedInstructionHandler
	b	_supervisorCallHandler
	b	_prefetchAbortHandler
	b	_dataAbortHandler
	b	. // Not used
	b	_irqHandler

_fiqHandler:
	b	.


_undefinedInstructionHandler:
	b	.

_supervisorCallHandler:
	b	.

_prefetchAbortHandler:
	b	.

_dataAbortHandler:
	// DFSR
	mrc	p15, 0, r0, c5, c0, 0
	// DFAR
	mrc	p15, 0, r1, c6, c0, 0
bl error
	b	.

_irqHandler:
	b	.

_halt:
	b	.


.weak undefinedInstructionHandler
undefinedInstructionHandler:
	b	.

.weak supervisorCallHandler
supervisorCallHandler:
	b	.

.weak prefetchAbortHandler
prefetchAbortHandler:
	b	.

.weak dataAbortHandler
dataAbortHandler:
	b	.

.weak irqHandler
irqHandler:
	b	.

.weak fiqHandler
fiqHandler:
	b	.

.global sysCall
sysCall:
	svc	#0
	bx	lr
