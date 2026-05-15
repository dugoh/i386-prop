/* cerror.s — minimal error handler, no errno storage */
	.text
	.globl	cerror
cerror:
	negl	%eax
	movl	$-1,%eax
	ret
