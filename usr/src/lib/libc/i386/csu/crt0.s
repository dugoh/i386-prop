	.text
	.byte	0x00, 0xc0, 0x00, 0xc0
	.globl	start
start:
	movl	(%esp),%eax
	pushl	%ebp
	movl	%esp,%ebp
	pushl	%eax
	call	_main
	addl	$4,%esp
	pushl	%eax
	call	_exit
	ret

	.data
	.long	0
