/* _exit.s — i386 exit syscall stub for 386BSD */
	.text
	.globl	_exit
_exit:
	movl	$1,%eax		# SYS_exit
	.byte	0x9a		# LCALL(7,0)
	.long	0
	.byte	7, 0		# .word 7 in little-endian
	jb	1f
	ret
1:
	jmp	cerror
